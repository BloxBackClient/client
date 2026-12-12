#include "GameWindow.h"

#include "GameView.h"
#include "I18n.h"
#include "Store.h"

#include <QCloseEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

GameWindow::GameWindow(const QString &placeTitle, const QString &placeId, const QString &username,
                       NetworkSession::Mode mode, const QString &host, quint16 port,
                       const QString &serverName, QWidget *parent)
    : QWidget(parent, Qt::Window)
    , m_mode(mode)
{
    setAttribute(Qt::WA_DeleteOnClose, true);
    setWindowTitle(placeTitle + QStringLiteral(" — BloxBack"));
    setWindowIcon(QIcon(QStringLiteral(":/assets/images/logo.png")));
    setMinimumSize(800, 560);
    resize(1160, 720);

    m_session = new NetworkSession(this);
    bool started = false;
    if (mode == NetworkSession::Mode::Host)
        started = m_session->startHost(serverName, placeId, username);
    else if (mode == NetworkSession::Mode::Client)
        started = m_session->startClient(host, port, username);

    if (!started) {
        QMessageBox::warning(this, QStringLiteral("BloxBack"),
                             QStringLiteral("Не удалось запустить локальный сервер."));
        QTimer::singleShot(0, this, &QWidget::close);
    }

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *bar = new QFrame(this);
    bar->setObjectName(QStringLiteral("GameBar"));
    bar->setFixedHeight(46);
    bar->setStyleSheet(QStringLiteral(
        "QFrame#GameBar { background: #1B2A38; border: none; }"
        "QLabel { color: #FFFFFF; }"
        "QLabel#GamePlace { font-size: 14px; font-weight: bold; }"
        "QLabel#GameHint { color: #9FB0C0; font-size: 11px; }"
        "QLabel#GameEngine { color: #7FD3FF; font-size: 10px; font-weight: bold; "
        "background: #24384A; border-radius: 3px; padding: 2px 6px; }"
        "QLabel#GameStatus { color: #7EDB8B; font-size: 11px; }"));
    auto *barLayout = new QHBoxLayout(bar);
    barLayout->setContentsMargins(12, 0, 10, 0);
    barLayout->setSpacing(10);

    auto *logo = new QLabel(bar);
    logo->setPixmap(QIcon(QStringLiteral(":/assets/images/logo.png")).pixmap(QSize(24, 24)));
    logo->setFixedSize(24, 24);
    barLayout->addWidget(logo);

    m_titleLabel = new QLabel(placeTitle, bar);
    m_titleLabel->setObjectName(QStringLiteral("GamePlace"));
    barLayout->addWidget(m_titleLabel);

    auto *engineBadge = new QLabel(QStringLiteral("ENGINE 1.0.0"), bar);
    engineBadge->setObjectName(QStringLiteral("GameEngine"));
    barLayout->addWidget(engineBadge);

    m_statusLabel = new QLabel(bar);
    m_statusLabel->setObjectName(QStringLiteral("GameStatus"));
    if (mode == NetworkSession::Mode::Host)
        m_statusLabel->setText(QStringLiteral("%1 · порт %2").arg(serverName).arg(m_session->port()));
    else if (mode == NetworkSession::Mode::Client)
        m_statusLabel->setText(QStringLiteral("Подключение к %1").arg(serverName));
    else
        m_statusLabel->setText(QStringLiteral("Локальная игра"));
    barLayout->addWidget(m_statusLabel);

    barLayout->addStretch(1);

    auto *hint = new QLabel(L(QStringLiteral("U — эмоции · / — чат · ЛКМ — выстрел · Esc — настройки")), bar);
    hint->setObjectName(QStringLiteral("GameHint"));
    barLayout->addWidget(hint);

    auto *leave = new QPushButton(L(QStringLiteral("Выйти")), bar);
    leave->setCursor(Qt::PointingHandCursor);
    leave->setFixedHeight(28);
    leave->setStyleSheet(QStringLiteral(
        "QPushButton { background: #DA291C; color: #FFFFFF; border: none; border-radius: 3px; "
        "padding: 4px 16px; font-weight: bold; }"
        "QPushButton:hover { background: #E84434; }"
        "QPushButton:pressed { background: #B72118; }"));
    barLayout->addWidget(leave);

    layout->addWidget(bar);

    const QString modeName = mode == NetworkSession::Mode::Host ? QStringLiteral("host")
        : mode == NetworkSession::Mode::Client ? QStringLiteral("client")
                                               : QStringLiteral("offline");
    m_view = new GameView(placeId, username, Store::version(), modeName, m_session, this);
    layout->addWidget(m_view, 1);

    connect(leave, &QPushButton::clicked, this, &QWidget::close);
    connect(m_view, &GameView::leaveRequested, this, &QWidget::close);
}

void GameWindow::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (m_view)
        m_view->setFocus();
}

void GameWindow::closeEvent(QCloseEvent *event)
{
    if (m_session)
        m_session->shutdown();
    emit closed();
    QWidget::closeEvent(event);
}
