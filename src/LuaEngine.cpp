#include "LuaEngine.h"

#include "NetworkSession.h"

#include <QFile>
#include <QFont>
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QRegularExpression>
#include <QSettings>
#include <QStringList>
#include <QTimer>
#include <QtGlobal>

extern "C" {
#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"
}

namespace
{
const char *const kResourceRoot = ":/engine/";

QString luaString(lua_State *state, int index)
{
    size_t length = 0;
    const char *data = lua_tolstring(state, index, &length);
    if (!data)
        return QString();
    return QString::fromUtf8(data, static_cast<int>(length));
}

QString moduleToPath(const QString &module)
{
    QString path = module;
    path.replace(QLatin1Char('.'), QLatin1Char('/'));
    return path;
}

int engineSearcher(lua_State *state)
{
    const QString module = luaString(state, 1);
    const QString relative = moduleToPath(module);
    const QStringList candidates = {
        QString::fromLatin1(kResourceRoot) + relative + QStringLiteral(".lua"),
        QString::fromLatin1(kResourceRoot) + relative + QStringLiteral("/init.lua")
    };

    for (const QString &path : candidates) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QByteArray source = file.readAll();
        const QByteArray chunkName = (QStringLiteral("@") + path).toUtf8();
        if (luaL_loadbuffer(state, source.constData(), static_cast<size_t>(source.size()),
                            chunkName.constData()) != LUA_OK) {
            return lua_error(state);
        }
        lua_pushstring(state, path.toUtf8().constData());
        return 2;
    }

    lua_pushfstring(state, "\n\tno BloxBack engine module '%s'", module.toUtf8().constData());
    return 1;
}
} // namespace

LuaEngine *LuaEngine::self(lua_State *state)
{
    return static_cast<LuaEngine *>(lua_touserdata(state, lua_upvalueindex(HostUpvalue)));
}

LuaEngine::LuaEngine(QObject *parent)
    : QObject(parent)
{
    m_clock.start();
}

LuaEngine::~LuaEngine()
{
    if (m_state) {
        lua_close(m_state);
        m_state = nullptr;
    }
}

void LuaEngine::setError(const QString &error)
{
    if (m_error != error)
        qWarning("BloxBack engine: %s", qUtf8Printable(error));
    m_error = error;
}

void LuaEngine::reportError(const char *method)
{
    QString message;
    if (lua_gettop(m_state) > 0 && lua_isstring(m_state, -1))
        message = luaString(m_state, -1);
    if (message.isEmpty())
        message = QStringLiteral("Lua error in %1").arg(QString::fromLatin1(method));
    else
        message = QStringLiteral("%1: %2").arg(QString::fromLatin1(method), message);
    lua_pop(m_state, 1);
    setError(message);
}

void LuaEngine::setNetwork(NetworkSession *session)
{
    m_net = session;
    if (!session)
        return;
    connect(session, &NetworkSession::peerJoined, this, [this](int id, const QString &name) {
        dispatch(QStringLiteral("netSystem"), {QStringLiteral("peer_joined"), id, name});
    });
    connect(session, &NetworkSession::peerLeft, this, [this](int id) {
        dispatch(QStringLiteral("netSystem"), {QStringLiteral("peer_left"), id, QString()});
    });
    connect(session, &NetworkSession::peerLine, this, [this](int id, const QString &line) {
        dispatch(QStringLiteral("netPeer"), {id, line});
    });
    connect(session, &NetworkSession::serverLine, this, [this](const QString &line) {
        dispatch(QStringLiteral("netServerLine"), {line});
    });
    connect(session, &NetworkSession::closed, this, [this](const QString &code, const QString &reason) {
        dispatch(QStringLiteral("netClosed"), {code, reason});
    });
}

void LuaEngine::dispatch(const QString &method, const QVariantList &arguments)
{
    if (!m_state || m_engineRef == -1) {
        m_pending.append(qMakePair(method, arguments));
        return;
    }
    const int base = lua_gettop(m_state);
    for (const QVariant &value : arguments) {
        switch (value.typeId()) {
        case QMetaType::Int:
            lua_pushinteger(m_state, value.toInt());
            break;
        case QMetaType::Double:
            lua_pushnumber(m_state, value.toDouble());
            break;
        case QMetaType::Bool:
            lua_pushboolean(m_state, value.toBool());
            break;
        default:
            lua_pushstring(m_state, value.toString().toUtf8().constData());
            break;
        }
    }
    const QByteArray name = method.toUtf8();
    call(name.constData(), static_cast<int>(arguments.size()));
    lua_settop(m_state, base);
}

bool LuaEngine::load()
{
    if (m_state)
        return true;

    m_state = luaL_newstate();
    if (!m_state) {
        setError(QStringLiteral("Cannot create Lua state"));
        return false;
    }
    luaL_openlibs(m_state);

    // Deterministic, sandboxed environment: the engine has no filesystem or
    // process access, only the host API and bundled resources.
    const char *removed[] = { "io", "os", "debug", "dofile", "loadfile", nullptr };
    for (int index = 0; removed[index]; ++index) {
        lua_pushnil(m_state);
        lua_setglobal(m_state, removed[index]);
    }

    lua_getglobal(m_state, "package");
    lua_pushliteral(m_state, "");
    lua_setfield(m_state, -2, "path");
    lua_pushliteral(m_state, "");
    lua_setfield(m_state, -2, "cpath");
    lua_getfield(m_state, -1, "searchers");
    if (lua_istable(m_state, -1)) {
        const lua_Integer count = static_cast<lua_Integer>(luaL_len(m_state, -1));
        lua_pushcfunction(m_state, engineSearcher);
        lua_rawseti(m_state, -2, count + 1);
    }
    lua_pop(m_state, 2);

    installBindings();

    lua_getglobal(m_state, "require");
    lua_pushliteral(m_state, "engine");
    if (lua_pcall(m_state, 1, 1, 0) != LUA_OK) {
        reportError("require('engine')");
        return false;
    }
    if (!lua_istable(m_state, -1)) {
        lua_pop(m_state, 1);
        setError(QStringLiteral("Engine module did not return a table"));
        return false;
    }
    lua_pushvalue(m_state, -1);
    m_engineRef = luaL_ref(m_state, LUA_REGISTRYINDEX);

    lua_getfield(m_state, -1, "new");
    if (!lua_isfunction(m_state, -1)) {
        lua_pop(m_state, 2);
        setError(QStringLiteral("Engine.new is missing"));
        return false;
    }
    m_constructorRef = luaL_ref(m_state, LUA_REGISTRYINDEX);
    lua_pop(m_state, 1);
    return true;
}

void LuaEngine::installBindings()
{
    lua_newtable(m_state);

    // Each host method is a closure with the engine as upvalue.
    auto add = [this](const char *name, lua_CFunction function) {
        lua_pushlightuserdata(m_state, this);
        lua_pushcclosure(m_state, function, 1);
        lua_setfield(m_state, -2, name);
    };

    add("clear", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        const int r = qBound(0, static_cast<int>(luaL_optinteger(state, 1, 0)), 255);
        const int g = qBound(0, static_cast<int>(luaL_optinteger(state, 2, 0)), 255);
        const int b = qBound(0, static_cast<int>(luaL_optinteger(state, 3, 0)), 255);
        if (engine->m_painter) {
            engine->m_painter->fillRect(QRectF(0, 0, engine->m_paintWidth, engine->m_paintHeight),
                                        QColor(r, g, b));
        }
        return 0;
    });
    add("rect", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        engine->hostRect(luaL_checknumber(state, 1), luaL_checknumber(state, 2),
                         luaL_checknumber(state, 3), luaL_checknumber(state, 4),
                         static_cast<int>(luaL_optinteger(state, 5, 0)),
                         static_cast<int>(luaL_optinteger(state, 6, 0)),
                         static_cast<int>(luaL_optinteger(state, 7, 0)),
                         static_cast<int>(luaL_optinteger(state, 8, 255)),
                         luaL_optnumber(state, 9, 0));
        return 0;
    });
    add("poly", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        double points[8];
        for (int index = 0; index < 8; ++index)
            points[index] = luaL_checknumber(state, index + 1);
        engine->hostPoly(points,
                         static_cast<int>(luaL_optinteger(state, 9, 0)),
                         static_cast<int>(luaL_optinteger(state, 10, 0)),
                         static_cast<int>(luaL_optinteger(state, 11, 0)),
                         static_cast<int>(luaL_optinteger(state, 12, 255)));
        return 0;
    });
    add("circle", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        engine->hostCircle(luaL_checknumber(state, 1), luaL_checknumber(state, 2),
                           luaL_checknumber(state, 3),
                           static_cast<int>(luaL_optinteger(state, 4, 0)),
                           static_cast<int>(luaL_optinteger(state, 5, 0)),
                           static_cast<int>(luaL_optinteger(state, 6, 0)),
                           static_cast<int>(luaL_optinteger(state, 7, 255)));
        return 0;
    });
    add("line", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        engine->hostLine(luaL_checknumber(state, 1), luaL_checknumber(state, 2),
                         luaL_checknumber(state, 3), luaL_checknumber(state, 4),
                         luaL_optnumber(state, 5, 1),
                         static_cast<int>(luaL_optinteger(state, 6, 0)),
                         static_cast<int>(luaL_optinteger(state, 7, 0)),
                         static_cast<int>(luaL_optinteger(state, 8, 0)),
                         static_cast<int>(luaL_optinteger(state, 9, 255)));
        return 0;
    });
    add("text", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        engine->hostText(luaL_checknumber(state, 1), luaL_checknumber(state, 2),
                         luaString(state, 3), luaL_checknumber(state, 4),
                         static_cast<int>(luaL_optinteger(state, 5, 0)),
                         static_cast<int>(luaL_optinteger(state, 6, 0)),
                         static_cast<int>(luaL_optinteger(state, 7, 0)),
                         static_cast<int>(luaL_optinteger(state, 8, 255)),
                         lua_toboolean(state, 9) != 0);
        return 0;
    });
    add("gradient", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        engine->hostGradient(luaL_checknumber(state, 1), luaL_checknumber(state, 2),
                             luaL_checknumber(state, 3), luaL_checknumber(state, 4),
                             static_cast<int>(luaL_optinteger(state, 5, 0)),
                             static_cast<int>(luaL_optinteger(state, 6, 0)),
                             static_cast<int>(luaL_optinteger(state, 7, 0)),
                             static_cast<int>(luaL_optinteger(state, 8, 0)),
                             static_cast<int>(luaL_optinteger(state, 9, 0)),
                             static_cast<int>(luaL_optinteger(state, 10, 0)));
        return 0;
    });
    add("clip", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        if (!engine->m_painter)
            return 0;
        engine->m_painter->save();
        engine->m_painter->setClipRect(QRectF(luaL_checknumber(state, 1),
                                              luaL_checknumber(state, 2),
                                              luaL_checknumber(state, 3),
                                              luaL_checknumber(state, 4)));
        engine->m_clipStack.append(true);
        return 0;
    });
    add("clipOff", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        if (engine->m_painter && !engine->m_clipStack.isEmpty()) {
            engine->m_clipStack.removeLast();
            engine->m_painter->restore();
        }
        return 0;
    });
    add("measure", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        const double width = engine->measureText(luaString(state, 1), luaL_checknumber(state, 2),
                                                 lua_toboolean(state, 3) != 0);
        lua_pushnumber(state, width);
        return 1;
    });
    add("now", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        lua_pushnumber(state, static_cast<lua_Number>(engine->m_clock.elapsed() / 1000.0));
        return 1;
    });
    add("log", [](lua_State *state) -> int {
        qInfo("BloxBack engine: %s", qUtf8Printable(luaString(state, 1)));
        return 0;
    });
    add("quit", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        QTimer::singleShot(0, engine, [engine] { emit engine->quitRequested(); });
        return 0;
    });
    add("setTitle", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        const QString title = luaString(state, 1);
        if (title != engine->m_titleCache) {
            engine->m_titleCache = title;
            emit engine->titleChanged(title);
        }
        return 0;
    });
    add("setting_get", [](lua_State *state) -> int {
        const QString key = luaString(state, 1);
        const QString fallback = luaString(state, 2);
        QSettings settings;
        const QString value = settings.value(QStringLiteral("engine/") + key, fallback).toString();
        lua_pushstring(state, value.toUtf8().constData());
        return 1;
    });
    add("setting_set", [](lua_State *state) -> int {
        const QString key = luaString(state, 1);
        const QString value = luaString(state, 2);
        QSettings settings;
        settings.setValue(QStringLiteral("engine/") + key, value);
        return 0;
    });
    add("readplace", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        QString error;
        const QString source = engine->readPlace(luaString(state, 1), &error);
        if (source.isEmpty()) {
            lua_pushnil(state);
            lua_pushstring(state, error.toUtf8().constData());
            return 2;
        }
        lua_pushstring(state, source.toUtf8().constData());
        return 1;
    });

    add("net_broadcast", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        if (engine->m_net)
            engine->m_net->broadcast(luaString(state, 1));
        return 0;
    });
    add("net_broadcast_except", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        if (engine->m_net)
            engine->m_net->broadcast(luaString(state, 2),
                                     static_cast<int>(luaL_optinteger(state, 1, -1)));
        return 0;
    });
    add("net_send_to", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        if (engine->m_net)
            engine->m_net->sendToPeer(static_cast<int>(luaL_checkinteger(state, 1)),
                                      luaString(state, 2));
        return 0;
    });
    add("net_send", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        if (engine->m_net)
            engine->m_net->sendToServer(luaString(state, 1));
        return 0;
    });
    add("net_kick", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        if (engine->m_net)
            engine->m_net->kickPeer(static_cast<int>(luaL_checkinteger(state, 1)),
                                    luaString(state, 2), luaString(state, 3));
        return 0;
    });
    add("net_ban", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        if (engine->m_net)
            engine->m_net->banPeer(static_cast<int>(luaL_checkinteger(state, 1)),
                                   luaString(state, 2), luaString(state, 3),
                                   static_cast<int>(luaL_optinteger(state, 4, 60)));
        return 0;
    });
    add("net_shutdown", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        NetworkSession *session = engine->m_net;
        if (session)
            QTimer::singleShot(0, session, [session] { session->shutdown(); });
        return 0;
    });
    add("net_peers", [](lua_State *state) -> int {
        LuaEngine *engine = LuaEngine::self(state);
        lua_pushinteger(state, engine->m_net ? engine->m_net->peerCount() : 0);
        return 1;
    });

    // Table is already the host table on the stack.
    lua_setglobal(m_state, "host");
}

QString LuaEngine::readPlace(const QString &id, QString *error) const
{
    static const QRegularExpression valid(QStringLiteral("^[A-Za-z0-9_-]{1,64}$"));
    if (!valid.match(id).hasMatch()) {
        if (error)
            *error = QStringLiteral("Invalid place id");
        return QString();
    }
    const QString path = QStringLiteral(":/engine/places/%1.lua").arg(id);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("Place '%1' was not found").arg(id);
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

void LuaEngine::start(const QString &placeId, const QString &username, const QString &clientVersion,
                      const QString &mode, int width, int height)
{
    if (!m_state && !load())
        return;
    m_size = QSize(qMax(320, width), qMax(240, height));
    m_paintWidth = m_size.width();
    m_paintHeight = m_size.height();

    lua_getglobal(m_state, "host");
    const int hostIndex = lua_gettop(m_state);
    lua_rawgeti(m_state, LUA_REGISTRYINDEX, m_constructorRef);
    lua_pushvalue(m_state, hostIndex);
    lua_newtable(m_state);
    lua_pushstring(m_state, placeId.toUtf8().constData());
    lua_setfield(m_state, -2, "place");
    lua_pushstring(m_state, username.toUtf8().constData());
    lua_setfield(m_state, -2, "username");
    lua_pushstring(m_state, clientVersion.toUtf8().constData());
    lua_setfield(m_state, -2, "clientVersion");
    lua_pushstring(m_state, mode.toUtf8().constData());
    lua_setfield(m_state, -2, "mode");

    if (lua_pcall(m_state, 2, 1, 0) != LUA_OK) {
        reportError("Engine.new");
        lua_settop(m_state, hostIndex - 1);
        return;
    }
    if (m_engineRef != -1)
        luaL_unref(m_state, LUA_REGISTRYINDEX, m_engineRef);
    m_engineRef = luaL_ref(m_state, LUA_REGISTRYINDEX);
    lua_settop(m_state, hostIndex - 1);

    lua_pushinteger(m_state, m_size.width());
    lua_pushinteger(m_state, m_size.height());
    if (!call("start", 2)) {
        lua_settop(m_state, 0);
        return;
    }
    lua_settop(m_state, 0);
    m_stateCache = QStringLiteral("loading");

    const auto pending = m_pending;
    m_pending.clear();
    for (const auto &entry : pending)
        dispatch(entry.first, entry.second);
}

void LuaEngine::resize(int width, int height)
{
    m_size = QSize(qMax(320, width), qMax(240, height));
    if (!m_state || m_engineRef == -1)
        return;
    const int base = lua_gettop(m_state);
    lua_pushinteger(m_state, m_size.width());
    lua_pushinteger(m_state, m_size.height());
    call("resize", 2);
    lua_settop(m_state, base);
}

void LuaEngine::tick(double dt)
{
    if (!m_state || m_engineRef == -1)
        return;
    const int base = lua_gettop(m_state);
    lua_pushnumber(m_state, dt);
    call("tick", 1);
    lua_settop(m_state, base);
}

void LuaEngine::draw(QPainter *painter, const QSize &size)
{
    if (!m_state || m_engineRef == -1 || !painter)
        return;
    m_painter = painter;
    m_paintWidth = size.width();
    m_paintHeight = size.height();
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::TextAntialiasing, true);
    painter->setPen(Qt::NoPen);
    m_clipStack.clear();

    const int base = lua_gettop(m_state);
    call("draw", 0);
    lua_settop(m_state, base);

    while (!m_clipStack.isEmpty()) {
        m_clipStack.removeLast();
        painter->restore();
    }
    painter->restore();
    m_painter = nullptr;
}

void LuaEngine::applyFont(double size, bool bold)
{
    if (!m_painter)
        return;
    QFont font(QStringLiteral("Source Sans 3"));
    font.setPixelSize(qMax(1, qRound(size)));
    font.setWeight(bold ? QFont::DemiBold : QFont::Normal);
    m_painter->setFont(font);
}

double LuaEngine::measureText(const QString &text, double size, bool bold) const
{
    QFont font(QStringLiteral("Source Sans 3"));
    font.setPixelSize(qMax(1, qRound(size)));
    font.setWeight(bold ? QFont::DemiBold : QFont::Normal);
    return QFontMetricsF(font).horizontalAdvance(text);
}

void LuaEngine::hostRect(double x, double y, double width, double height, int r, int g, int b,
                         int a, double radius)
{
    if (!m_painter || width <= 0 || height <= 0)
        return;
    m_painter->setPen(Qt::NoPen);
    m_painter->setBrush(QColor(qBound(0, r, 255), qBound(0, g, 255), qBound(0, b, 255),
                               qBound(0, a, 255)));
    const QRectF rect(x, y, width, height);
    if (radius > 0.5)
        m_painter->drawRoundedRect(rect, radius, radius);
    else
        m_painter->drawRect(rect);
}

void LuaEngine::hostPoly(const double *points, int r, int g, int b, int a)
{
    if (!m_painter)
        return;
    QPolygonF polygon;
    polygon.reserve(4);
    for (int index = 0; index < 4; ++index)
        polygon << QPointF(points[index * 2], points[index * 2 + 1]);
    m_painter->setPen(Qt::NoPen);
    m_painter->setBrush(QColor(qBound(0, r, 255), qBound(0, g, 255), qBound(0, b, 255),
                               qBound(0, a, 255)));
    m_painter->drawPolygon(polygon);
}

void LuaEngine::hostText(double x, double y, const QString &text, double size, int r, int g, int b,
                         int a, bool bold)
{
    if (!m_painter || text.isEmpty())
        return;
    applyFont(size, bold);
    m_painter->setPen(QColor(qBound(0, r, 255), qBound(0, g, 255), qBound(0, b, 255),
                             qBound(0, a, 255)));
    const QFontMetricsF metrics(m_painter->font());
    m_painter->drawText(QPointF(x, y + metrics.ascent()), text);
}

void LuaEngine::hostGradient(double x, double y, double width, double height, int r1, int g1,
                             int b1, int r2, int g2, int b2)
{
    if (!m_painter || width <= 0 || height <= 0)
        return;
    QLinearGradient gradient(x, y, x, y + height);
    gradient.setColorAt(0.0, QColor(qBound(0, r1, 255), qBound(0, g1, 255), qBound(0, b1, 255)));
    gradient.setColorAt(1.0, QColor(qBound(0, r2, 255), qBound(0, g2, 255), qBound(0, b2, 255)));
    m_painter->fillRect(QRectF(x, y, width, height), gradient);
}

void LuaEngine::hostCircle(double cx, double cy, double radius, int r, int g, int b, int a)
{
    if (!m_painter || radius <= 0)
        return;
    m_painter->setPen(Qt::NoPen);
    m_painter->setBrush(QColor(qBound(0, r, 255), qBound(0, g, 255), qBound(0, b, 255),
                               qBound(0, a, 255)));
    m_painter->drawEllipse(QPointF(cx, cy), radius, radius);
}

void LuaEngine::hostLine(double x1, double y1, double x2, double y2, double width, int r, int g,
                         int b, int a)
{
    if (!m_painter)
        return;
    QPen pen(QColor(qBound(0, r, 255), qBound(0, g, 255), qBound(0, b, 255), qBound(0, a, 255)),
             qMax(0.5, width), Qt::SolidLine, Qt::RoundCap);
    m_painter->setPen(pen);
    m_painter->setBrush(Qt::NoBrush);
    m_painter->drawLine(QPointF(x1, y1), QPointF(x2, y2));
}

bool LuaEngine::call(const char *method, int argumentCount, int resultCount)
{
    if (!m_state || m_engineRef == -1) {
        setError(QStringLiteral("Engine is not loaded"));
        return false;
    }
    const int base = lua_gettop(m_state) - argumentCount;
    lua_rawgeti(m_state, LUA_REGISTRYINDEX, m_engineRef);
    lua_getfield(m_state, -1, method);
    if (!lua_isfunction(m_state, -1)) {
        lua_pop(m_state, 2);
        setError(QStringLiteral("Engine method '%1' is missing").arg(QString::fromLatin1(method)));
        return false;
    }
    lua_remove(m_state, -2);
    lua_insert(m_state, base + 1);
    lua_rawgeti(m_state, LUA_REGISTRYINDEX, m_engineRef);
    lua_insert(m_state, base + 2);

    if (lua_pcall(m_state, argumentCount + 1, resultCount, 0) != LUA_OK) {
        reportError(method);
        return false;
    }
    return true;
}

bool LuaEngine::keyDown(const QString &key)
{
    if (!m_state || m_engineRef == -1)
        return false;
    const int base = lua_gettop(m_state);
    lua_pushstring(m_state, key.toUtf8().constData());
    if (!call("keyDown", 1, 1)) {
        lua_settop(m_state, base);
        return false;
    }
    const bool handled = lua_toboolean(m_state, -1) != 0;
    lua_settop(m_state, base);
    return handled;
}

bool LuaEngine::keyUp(const QString &key)
{
    if (!m_state || m_engineRef == -1)
        return false;
    const int base = lua_gettop(m_state);
    lua_pushstring(m_state, key.toUtf8().constData());
    const bool ok = call("keyUp", 1, 0);
    lua_settop(m_state, base);
    return ok;
}

bool LuaEngine::textInput(const QString &text)
{
    if (!m_state || m_engineRef == -1)
        return false;
    const int base = lua_gettop(m_state);
    lua_pushstring(m_state, text.toUtf8().constData());
    if (!call("text", 1, 1)) {
        lua_settop(m_state, base);
        return false;
    }
    const bool handled = lua_toboolean(m_state, -1) != 0;
    lua_settop(m_state, base);
    return handled;
}

bool LuaEngine::mouseMove(const QPointF &position)
{
    if (!m_state || m_engineRef == -1)
        return false;
    const int base = lua_gettop(m_state);
    lua_pushnumber(m_state, position.x());
    lua_pushnumber(m_state, position.y());
    const bool ok = call("mouseMoved", 2, 0);
    lua_settop(m_state, base);
    return ok;
}

bool LuaEngine::mouseDown(const QPointF &position, int button)
{
    if (!m_state || m_engineRef == -1)
        return false;
    const int base = lua_gettop(m_state);
    lua_pushnumber(m_state, position.x());
    lua_pushnumber(m_state, position.y());
    lua_pushinteger(m_state, button);
    const bool ok = call("mouseDown", 3, 0);
    lua_settop(m_state, base);
    return ok;
}

bool LuaEngine::mouseUp()
{
    if (!m_state || m_engineRef == -1)
        return false;
    const int base = lua_gettop(m_state);
    const bool ok = call("mouseUp", 0, 0);
    lua_settop(m_state, base);
    return ok;
}

bool LuaEngine::wheel(double delta)
{
    if (!m_state || m_engineRef == -1)
        return false;
    const int base = lua_gettop(m_state);
    lua_pushnumber(m_state, delta);
    if (!call("wheel", 1, 1)) {
        lua_settop(m_state, base);
        return false;
    }
    const bool handled = lua_toboolean(m_state, -1) != 0;
    lua_settop(m_state, base);
    return handled;
}

QString LuaEngine::stateName()
{
    if (!m_state || m_engineRef == -1)
        return QStringLiteral("idle");
    const int base = lua_gettop(m_state);
    if (!call("stateName", 0, 1)) {
        lua_settop(m_state, base);
        return QStringLiteral("error");
    }
    m_stateCache = luaString(m_state, -1);
    lua_settop(m_state, base);
    return m_stateCache;
}

QString LuaEngine::title()
{
    if (!m_state || m_engineRef == -1)
        return m_titleCache;
    const int base = lua_gettop(m_state);
    if (!call("title", 0, 1)) {
        lua_settop(m_state, base);
        return m_titleCache;
    }
    m_titleCache = luaString(m_state, -1);
    lua_settop(m_state, base);
    return m_titleCache;
}

bool LuaEngine::isTextInputActive()
{
    if (!m_state || m_engineRef == -1)
        return false;
    const int base = lua_gettop(m_state);
    if (!call("isTextInputActive", 0, 1)) {
        lua_settop(m_state, base);
        return false;
    }
    m_textActive = lua_toboolean(m_state, -1) != 0;
    lua_settop(m_state, base);
    return m_textActive;
}

Qt::CursorShape LuaEngine::cursorShape()
{
    if (!m_state || m_engineRef == -1)
        return Qt::ArrowCursor;
    const int base = lua_gettop(m_state);
    if (!call("cursor", 0, 1)) {
        lua_settop(m_state, base);
        return Qt::ArrowCursor;
    }
    m_cursor = luaString(m_state, -1);
    lua_settop(m_state, base);

    if (m_cursor == QLatin1String("hand"))
        return Qt::PointingHandCursor;
    if (m_cursor == QLatin1String("text"))
        return Qt::IBeamCursor;
    if (m_cursor == QLatin1String("cross"))
        return Qt::CrossCursor;
    return Qt::ArrowCursor;
}




