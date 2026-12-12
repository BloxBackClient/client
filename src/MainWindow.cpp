#include "MainWindow.h"

#include "GameWindow.h"
#include "I18n.h"
#include "NetworkSession.h"
#include "ServerBrowser.h"
#include "Store.h"

#include <QComboBox>
#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QVBoxLayout>

namespace
{
QString serverNumberName(int number)
{
    return QStringLiteral("LOCALSERVER #%1").arg(number);
}
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("BloxBack — %1").arg(Store::versionLabel()));
    setWindowIcon(QIcon(QStringLiteral(":/assets/images/logo.png")));
    setMinimumSize(960, 640);
    resize(1120, 760);
    m_browser = new ServerBrowser(this);
    buildUi();
    connect(m_browser, &ServerBrowser::serversChanged, this, &MainWindow::refreshServers);
    refreshServers();
}

void MainWindow::buildUi()
{
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget#Body { background: #E4E7EA; }"
        "QFrame#Nav { background: #1B2A38; border: none; }"
        "QLabel { color: #1F2A36; }"
        "QLabel#Brand { color: #FFFFFF; font-size: 18px; font-weight: bold; }"
        "QLabel#Nick { color: #FFFFFF; font-size: 13px; font-weight: bold; }"
        "QLabel#Muted { color: #6B7A88; font-size: 12px; }"
        "QLabel#Title { color: #1F2A36; font-size: 24px; font-weight: bold; }"
        "QLabel#Section { color: #1F2A36; font-size: 15px; font-weight: bold; }"
        "QFrame#Card { background: #FFFFFF; border: 1px solid #C9D0D6; border-radius: 4px; }"
        "QFrame#ServerRow { background: #F7F9FA; border: 1px solid #D5DCE2; border-radius: 3px; }"
        "QPushButton#Play { background: #00A651; color: #FFFFFF; border: none; border-radius: 3px;"
        " padding: 12px 28px; font-size: 16px; font-weight: bold; }"
        "QPushButton#Play:hover { background: #0BB85C; }"
        "QPushButton#Create { background: #2F7EC4; color: #FFFFFF; border: none; border-radius: 3px;"
        " padding: 10px 18px; font-size: 13px; font-weight: bold; }"
        "QPushButton#Create:hover { background: #3C8FD8; }"
        "QPushButton#Join { background: #00A651; color: #FFFFFF; border: none; border-radius: 3px;"
        " padding: 7px 18px; font-weight: bold; }"
        "QPushButton#Join:hover { background: #0BB85C; }"
        "QPushButton#NavButton { background: transparent; color: #E8F2FB; border: none;"
        " padding: 6px 12px; font-size: 13px; font-weight: bold; }"
        "QPushButton#NavButton:hover { background: #2A3B4C; border-radius: 3px; }"));

    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *nav = new QFrame(central);
    nav->setObjectName(QStringLiteral("Nav"));
    nav->setFixedHeight(54);
    auto *navLayout = new QHBoxLayout(nav);
    navLayout->setContentsMargins(16, 0, 12, 0);
    navLayout->setSpacing(10);

    auto *logo = new QLabel(nav);
    logo->setPixmap(QIcon(QStringLiteral(":/assets/images/logo.png")).pixmap(QSize(26, 26)));
    logo->setFixedSize(26, 26);
    navLayout->addWidget(logo);

    auto *brand = new QLabel(QStringLiteral("BloxBack"), nav);
    brand->setObjectName(QStringLiteral("Brand"));
    navLayout->addWidget(brand);
    navLayout->addStretch(1);

    m_nickLabel = new QLabel(Store::instance().profile().username, nav);
    m_nickLabel->setObjectName(QStringLiteral("Nick"));
    navLayout->addWidget(m_nickLabel);

    auto *settings = new QPushButton(QStringLiteral("Настройки"), nav);
    settings->setObjectName(QStringLiteral("NavButton"));
    settings->setCursor(Qt::PointingHandCursor);
    navLayout->addWidget(settings);

    auto *logout = new QPushButton(QStringLiteral("Выйти"), nav);
    logout->setObjectName(QStringLiteral("NavButton"));
    logout->setCursor(Qt::PointingHandCursor);
    navLayout->addWidget(logout);
    root->addWidget(nav);

    auto *body = new QWidget(central);
    body->setObjectName(QStringLiteral("Body"));
    auto *bodyOuter = new QHBoxLayout(body);
    bodyOuter->setContentsMargins(28, 22, 28, 16);
    auto *column = new QVBoxLayout;
    column->setSpacing(16);
    bodyOuter->addStretch(1);
    bodyOuter->addLayout(column, 6);
    bodyOuter->addStretch(1);
    root->addWidget(body, 1);

    auto *card = new QFrame(body);
    card->setObjectName(QStringLiteral("Card"));
    auto *cardLayout = new QHBoxLayout(card);
    cardLayout->setContentsMargins(16, 16, 18, 16);
    cardLayout->setSpacing(18);

    auto *cover = new QLabel(card);
    cover->setFixedSize(300, 180);
    cover->setPixmap(QIcon(QStringLiteral(":/assets/images/place-test.jpg"))
                         .pixmap(QSize(300, 180))
                         .scaled(300, 180, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
    cover->setStyleSheet(QStringLiteral("border-radius: 4px; background: #D5DCE2;"));
    cardLayout->addWidget(cover);

    auto *info = new QVBoxLayout;
    info->setSpacing(6);
    auto *title = new QLabel(QStringLiteral("BloxBack Arena"), card);
    title->setObjectName(QStringLiteral("Title"));
    info->addWidget(title);

    auto *creator = new QLabel(QStringLiteral("от BloxBack Team · ровная арена"), card);
    creator->setObjectName(QStringLiteral("Muted"));
    info->addWidget(creator);

    auto *description = new QLabel(QStringLiteral(
        "Один ровный плейс и один пистолет у каждого. Стреляйте, умирайте, "
        "возрождайтесь и играйте с другом в локальной сети через Radmin VPN. "
        "Сервер появится в списке сам — без IP и кодов."), card);
    description->setWordWrap(true);
    description->setStyleSheet(QStringLiteral("color: #3B5266; font-size: 13px;"));
    info->addWidget(description);
    info->addStretch(1);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(10);
    auto *play = new QPushButton(QStringLiteral("Играть"), card);
    play->setObjectName(QStringLiteral("Play"));
    play->setCursor(Qt::PointingHandCursor);
    buttons->addWidget(play);

    auto *create = new QPushButton(QStringLiteral("Создать новый сервер"), card);
    create->setObjectName(QStringLiteral("Create"));
    create->setCursor(Qt::PointingHandCursor);
    buttons->addWidget(create);
    buttons->addStretch(1);
    info->addLayout(buttons);

    cardLayout->addLayout(info, 1);
    column->addWidget(card);

    auto *serversCard = new QFrame(body);
    serversCard->setObjectName(QStringLiteral("Card"));
    auto *serversLayout = new QVBoxLayout(serversCard);
    serversLayout->setContentsMargins(16, 14, 16, 14);
    serversLayout->setSpacing(8);

    auto *serversTitle = new QLabel(QStringLiteral("Локальные серверы"), serversCard);
    serversTitle->setObjectName(QStringLiteral("Section"));
    serversLayout->addWidget(serversTitle);

    auto *serversHint = new QLabel(QStringLiteral(
        "Серверы видны всем в одной сети (Radmin VPN). Нажмите JOIN рядом с сервером друга."),
        serversCard);
    serversHint->setObjectName(QStringLiteral("Muted"));
    serversHint->setWordWrap(true);
    serversLayout->addWidget(serversHint);

    m_serverLayout = new QVBoxLayout;
    m_serverLayout->setSpacing(6);
    serversLayout->addLayout(m_serverLayout);
    column->addWidget(serversCard);
    column->addStretch(1);

    auto *footer = new QLabel(QStringLiteral("BloxBack %1 · Engine 1.0.0 · без серверов, только локальная сеть")
                                  .arg(Store::versionLabel()), central);
    footer->setObjectName(QStringLiteral("Muted"));
    footer->setAlignment(Qt::AlignCenter);
    root->addWidget(footer);
    root->addSpacing(8);

    setCentralWidget(central);

    connect(play, &QPushButton::clicked, this, &MainWindow::play);
    connect(create, &QPushButton::clicked, this, &MainWindow::createServer);
    connect(settings, &QPushButton::clicked, this, &MainWindow::openSettings);
    connect(logout, &QPushButton::clicked, this, [this] {
        Store::instance().logout();
        emit loggedOut();
    });
    connect(&Store::instance(), &Store::authChanged, this, &MainWindow::updateProfile);
}

void MainWindow::updateProfile()
{
    if (m_nickLabel)
        m_nickLabel->setText(Store::instance().profile().username);
}

void MainWindow::refreshServers()
{
    if (!m_serverLayout)
        return;
    while (QLayoutItem *item = m_serverLayout->takeAt(0)) {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }

    const auto servers = m_browser->servers();
    if (servers.isEmpty()) {
        auto *empty = new QLabel(QStringLiteral(
            "Серверов пока нет. Нажмите «Создать новый сервер» — друг увидит его в этом списке."));
        empty->setObjectName(QStringLiteral("Muted"));
        empty->setWordWrap(true);
        m_serverLayout->addWidget(empty);
        return;
    }

    for (const ServerInfo &server : servers) {
        auto *row = new QFrame;
        row->setObjectName(QStringLiteral("ServerRow"));
        auto *layout = new QHBoxLayout(row);
        layout->setContentsMargins(12, 8, 10, 8);
        layout->setSpacing(12);

        auto *name = new QLabel(server.name);
        name->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 14px; color: #1F2A36;"));
        layout->addWidget(name);

        auto *state = new QLabel(QStringLiteral("%1 / %2 игроков").arg(server.players).arg(server.maxPlayers));
        state->setObjectName(QStringLiteral("Muted"));
        layout->addWidget(state);

        auto *place = new QLabel(server.place);
        place->setObjectName(QStringLiteral("Muted"));
        layout->addWidget(place);
        layout->addStretch(1);

        auto *address = new QLabel(server.address + QStringLiteral(":") + QString::number(server.port));
        address->setObjectName(QStringLiteral("Muted"));
        layout->addWidget(address);

        auto *join = new QPushButton(QStringLiteral("JOIN"), row);
        join->setObjectName(QStringLiteral("Join"));
        join->setCursor(Qt::PointingHandCursor);
        layout->addWidget(join);

        ServerInfo copy = server;
        connect(join, &QPushButton::clicked, this, [this, copy] { joinServer(copy); });
        m_serverLayout->addWidget(row);
    }
}

void MainWindow::play()
{
    const auto servers = m_browser->servers();
    if (servers.isEmpty())
        createServer();
    else
        joinServer(servers.first());
}

void MainWindow::createServer()
{
    QSettings settings;
    const int number = settings.value(QStringLiteral("serverIndex"), 0).toInt() + 1;
    settings.setValue(QStringLiteral("serverIndex"), number);

    auto *window = new GameWindow(QStringLiteral("BloxBack Arena"), QStringLiteral("arena"),
                                  Store::instance().profile().username,
                                  NetworkSession::Mode::Host, QString(), 0,
                                  serverNumberName(number), this);
    window->show();
    window->raise();
    window->activateWindow();
}

void MainWindow::joinServer(const ServerInfo &server)
{
    auto *window = new GameWindow(server.name, QStringLiteral("arena"),
                                  Store::instance().profile().username,
                                  NetworkSession::Mode::Client, server.address, server.port,
                                  server.name, this);
    window->show();
    window->raise();
    window->activateWindow();
}

void MainWindow::openSettings()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Настройки"));
    dialog.setMinimumWidth(380);
    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(18, 18, 18, 14);
    layout->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("Настройки"), &dialog);
    title->setObjectName(QStringLiteral("Title"));
    layout->addWidget(title);

    auto *languageLabel = new QLabel(QStringLiteral("Язык"), &dialog);
    layout->addWidget(languageLabel);
    auto *language = new QComboBox(&dialog);
    language->addItem(QStringLiteral("Русский"), QStringLiteral("ru"));
    language->addItem(QStringLiteral("English"), QStringLiteral("en"));
    language->setCurrentIndex(Store::instance().language() == QLatin1String("en") ? 1 : 0);
    layout->addWidget(language);

    auto *about = new QLabel(QStringLiteral(
        "BloxBack %1\nBloxBack Engine 1.0.0 (Lua 5.4)\nЛокальная игра без интернета и серверов.")
        .arg(Store::versionLabel()), &dialog);
    about->setObjectName(QStringLiteral("Muted"));
    about->setWordWrap(true);
    layout->addWidget(about);

    auto *buttons = new QHBoxLayout;
    auto *logout = new QPushButton(QStringLiteral("Выйти из аккаунта"), &dialog);
    auto *close = new QPushButton(QStringLiteral("Закрыть"), &dialog);
    buttons->addWidget(logout);
    buttons->addStretch(1);
    buttons->addWidget(close);
    layout->addLayout(buttons);

    connect(language, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [language](int) {
        Store::instance().setLanguage(language->currentData().toString());
    });
    connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
    bool doLogout = false;
    connect(logout, &QPushButton::clicked, &dialog, [&doLogout, &dialog] {
        doLogout = true;
        dialog.accept();
    });

    dialog.exec();
    if (doLogout) {
        Store::instance().logout();
        emit loggedOut();
    }
}
