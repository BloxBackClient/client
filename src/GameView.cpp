#include "GameView.h"

#include "LuaEngine.h"
#include "NetworkSession.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <QWheelEvent>

namespace
{
constexpr int kFrameIntervalMs = 16;
}

GameView::GameView(const QString &placeId, const QString &username, const QString &clientVersion,
                   const QString &mode, NetworkSession *session, QWidget *parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    setMinimumSize(640, 420);

    m_engine = new LuaEngine(this);
    m_engine->setNetwork(session);
    connect(m_engine, &LuaEngine::quitRequested, this, &GameView::leaveRequested);
    m_ready = m_engine->load();
    if (m_ready)
        m_engine->start(placeId, username, clientVersion, mode, qMax(640, width()),
                        qMax(420, height()));

    m_timer = new QTimer(this);
    m_timer->setInterval(kFrameIntervalMs);
    connect(m_timer, &QTimer::timeout, this, &GameView::onTick);
    m_clock.start();
    m_lastTick = 0;
    m_timer->start();
    setFocus();
}

GameView::~GameView()
{
    if (m_timer)
        m_timer->stop();
}

QString GameView::engineError() const
{
    return m_engine ? m_engine->lastError() : QString();
}

void GameView::onTick()
{
    const qint64 now = m_clock.elapsed();
    double delta = static_cast<double>(now - m_lastTick) / 1000.0;
    m_lastTick = now;
    if (delta <= 0.0)
        delta = 0.016;
    m_engine->tick(delta);
    update();
}

void GameView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    if (!m_ready) {
        painter.fillRect(rect(), QColor(16, 24, 32));
        painter.setPen(Qt::white);
        painter.drawText(rect().adjusted(40, 40, -40, -40), Qt::AlignCenter,
                         QStringLiteral("BloxBack Engine failed to start\n")
                             + m_engine->lastError());
        return;
    }
    painter.fillRect(rect(), Qt::black);
    m_engine->draw(&painter, size());
}

void GameView::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    m_engine->resize(event->size().width(), event->size().height());
}

QString GameView::keyName(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Space:
        return QStringLiteral("space");
    case Qt::Key_Return:
    case Qt::Key_Enter:
        return QStringLiteral("enter");
    case Qt::Key_Escape:
        return QStringLiteral("escape");
    case Qt::Key_Backspace:
        return QStringLiteral("backspace");
    case Qt::Key_Tab:
        return QStringLiteral("tab");
    case Qt::Key_Shift:
        return QStringLiteral("shift");
    case Qt::Key_Left:
        return QStringLiteral("left");
    case Qt::Key_Right:
        return QStringLiteral("right");
    case Qt::Key_Up:
        return QStringLiteral("up");
    case Qt::Key_Down:
        return QStringLiteral("down");
    case Qt::Key_Slash:
        return QStringLiteral("/");
    default:
        break;
    }
    if (event->key() >= Qt::Key_A && event->key() <= Qt::Key_Z)
        return QString(QChar(QLatin1Char('a' + (event->key() - Qt::Key_A))));
    if (event->key() >= Qt::Key_0 && event->key() <= Qt::Key_9)
        return QString(QChar(QLatin1Char('0' + (event->key() - Qt::Key_0))));
    return QString();
}

void GameView::keyPressEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat()) {
        event->accept();
        return;
    }

    const QString name = keyName(event);
    if (m_engine->isTextInputActive()) {
        if (name == QLatin1String("escape") || name == QLatin1String("enter")
            || name == QLatin1String("backspace")) {
            m_engine->keyDown(name);
        } else if (!event->text().isEmpty() && event->text().at(0).isPrint()) {
            m_engine->textInput(event->text());
        }
    } else if (!name.isEmpty()) {
        m_engine->keyDown(name);
    } else if (!event->text().isEmpty()) {
        m_engine->keyDown(event->text());
    }

    updateCursor();
    update();
    event->accept();
}

void GameView::keyReleaseEvent(QKeyEvent *event)
{
    if (!event->isAutoRepeat()) {
        const QString name = keyName(event);
        if (!name.isEmpty())
            m_engine->keyUp(name);
    }
    event->accept();
}

void GameView::mousePressEvent(QMouseEvent *event)
{
    int button = 1;
    if (event->button() == Qt::RightButton)
        button = 2;
    else if (event->button() == Qt::MiddleButton)
        button = 3;
    m_engine->mouseDown(event->position(), button);
    updateCursor();
    setFocus();
    event->accept();
}

void GameView::mouseReleaseEvent(QMouseEvent *event)
{
    m_engine->mouseUp();
    updateCursor();
    event->accept();
}

void GameView::mouseMoveEvent(QMouseEvent *event)
{
    m_engine->mouseMove(event->position());
    updateCursor();
    event->accept();
}

void GameView::wheelEvent(QWheelEvent *event)
{
    m_engine->wheel(event->angleDelta().y());
    event->accept();
}

void GameView::updateCursor()
{
    setCursor(m_engine->cursorShape());
}
