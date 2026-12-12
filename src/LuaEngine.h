#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QPointF>
#include <QSize>
#include <QString>

#include <QList>
#include <QVariantList>

class NetworkSession;

class QPainter;
struct lua_State;

class LuaEngine : public QObject
{
    Q_OBJECT
public:
    explicit LuaEngine(QObject *parent = nullptr);
    ~LuaEngine() override;

    bool load();
    QString lastError() const { return m_error; }

    void setNetwork(NetworkSession *session);

    void start(const QString &placeId, const QString &username, const QString &clientVersion,
               const QString &mode, int width, int height);
    void resize(int width, int height);
    void tick(double dt);
    void draw(QPainter *painter, const QSize &size);

    bool keyDown(const QString &key);
    bool keyUp(const QString &key);
    bool textInput(const QString &text);
    bool mouseMove(const QPointF &position);
    bool mouseDown(const QPointF &position, int button);
    bool mouseUp();
    bool wheel(double delta);

    QString stateName();
    QString title();
    bool isTextInputActive();
    Qt::CursorShape cursorShape();

signals:
    void titleChanged(const QString &title);
    void quitRequested();

private:
    bool call(const char *method, int argumentCount, int resultCount = 0);
    void reportError(const char *method);
    void dispatch(const QString &method, const QVariantList &arguments);
    void installBindings();
    void setError(const QString &error);
    static LuaEngine *self(lua_State *state);

    void applyFont(double size, bool bold);
    void hostRect(double x, double y, double width, double height, int r, int g, int b, int a,
                  double radius);
    void hostPoly(const double *points, int r, int g, int b, int a);
    void hostText(double x, double y, const QString &text, double size, int r, int g, int b,
                  int a, bool bold);
    void hostGradient(double x, double y, double width, double height, int r1, int g1, int b1,
                      int r2, int g2, int b2);
    void hostCircle(double cx, double cy, double radius, int r, int g, int b, int a);
    void hostLine(double x1, double y1, double x2, double y2, double width, int r, int g, int b,
                  int a);
    double measureText(const QString &text, double size, bool bold) const;
    QString readPlace(const QString &id, QString *error) const;

    lua_State *m_state = nullptr;
    int m_engineRef = -1;
    int m_constructorRef = -1;
    QString m_error;
    QElapsedTimer m_clock;

    QPainter *m_painter = nullptr;
    int m_paintWidth = 0;
    int m_paintHeight = 0;
    QList<bool> m_clipStack;
    QSize m_size = QSize(1280, 720);
    NetworkSession *m_net = nullptr;
    QList<QPair<QString, QVariantList>> m_pending;

    QString m_stateCache;
    QString m_titleCache;
    bool m_textActive = false;
    QString m_cursor = QStringLiteral("arrow");

    static constexpr int HostUpvalue = 1;
};
