#include "MainWindow.h"
#include "Dialogs.h"
#include "Pages.h"
#include "Store.h"
#include "Theme.h"
#include "Widgets.h"

#include <QAction>
#include <QApplication>
#include <QCursor>
#include <QLabel>
#include <QMenu>
#include <QPalette>
#include <QResizeEvent>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("BloxBack — %1").arg(Store::versionLabel()));
    setWindowIcon(QIcon(QStringLiteral(":/assets/images/logo.png")));
    setMinimumSize(1120, 720);
    resize(1280, 840);
    m_lastTheme = Theme::currentId();

    buildUi();
    connectPages();
    updateUserChrome();
    navigate(QStringLiteral("home"));

    connect(&Store::instance(), &Store::profileChanged, this, &MainWindow::updateUserChrome);
    connect(&Store::instance(), &Store::settingsChanged, this, &MainWindow::applyTheme);

    m_toastTimer = new QTimer(this);
    m_toastTimer->setSingleShot(true);
    m_toastTimer->setInterval(2600);
    connect(m_toastTimer, &QTimer::timeout, this, [this] {
        if (m_toast)
            m_toast->hide();
    });

    m_toast = new QLabel(this);
    m_toast->setObjectName(QStringLiteral("Toast"));
    m_toast->setAlignment(Qt::AlignCenter);
    m_toast->setStyleSheet(QStringLiteral("background: #1F2C39; color: #FFFFFF; border-radius: 4px; padding: 9px 16px; font-size: 13px;"));
    m_toast->hide();

    QTimer::singleShot(700, this, &MainWindow::showDemoOnFirstRun);
}

void MainWindow::buildUi()
{
    auto *root = new QWidget(this);
    root->setObjectName(QStringLiteral("AppRoot"));
    auto *layout = new QVBoxLayout(root);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_nav = new NavBar(root);
    layout->addWidget(m_nav);

    m_stack = new QStackedWidget(root);
    m_home = new HomePage(m_stack);
    m_games = new GamesPage(m_stack);
    m_search = new SearchPage(m_stack);
    m_place = new PlacePage(m_stack);
    m_catalog = new CatalogPage(m_stack);
    m_develop = new DevelopPage(m_stack);
    m_robux = new RobuxPage(m_stack);
    m_friends = new FriendsPage(m_stack);
    m_profile = new ProfilePage(m_stack);
    m_settings = new SettingsPage(m_stack);

    m_stack->addWidget(m_home);
    m_stack->addWidget(m_games);
    m_stack->addWidget(m_search);
    m_stack->addWidget(m_place);
    m_stack->addWidget(m_catalog);
    m_stack->addWidget(m_develop);
    m_stack->addWidget(m_robux);
    m_stack->addWidget(m_friends);
    m_stack->addWidget(m_profile);
    m_stack->addWidget(m_settings);
    layout->addWidget(m_stack, 1);

    setCentralWidget(root);
}

void MainWindow::connectPages()
{
    connect(m_nav, &NavBar::homeClicked, this, [this] {
        navigate(QStringLiteral("home"));
    });
    connect(m_nav, &NavBar::sectionClicked, this, [this](const QString &route) {
        navigate(route);
    });
    connect(m_nav, &NavBar::searchChanged, this, &MainWindow::performSearch);
    connect(m_nav, &NavBar::profileClicked, this, [this] {
        navigate(QStringLiteral("profile"));
    });
    connect(m_nav, &NavBar::settingsClicked, this, [this] {
        navigate(QStringLiteral("settings"));
    });
    connect(m_nav, &NavBar::friendsClicked, this, [this] {
        navigate(QStringLiteral("friends"));
    });
    connect(m_nav, &NavBar::robuxClicked, this, [this] {
        navigate(QStringLiteral("robux"));
    });
    connect(m_nav, &NavBar::notificationsClicked, this, &MainWindow::showNotifications);

    connect(m_home, &HomePage::openPlace, this, [this](const QString &id) {
        navigate(QStringLiteral("place"), id);
    });
    connect(m_home, &HomePage::openGames, this, [this] {
        navigate(QStringLiteral("games"));
    });
    connect(m_home, &HomePage::openFriends, this, [this] {
        navigate(QStringLiteral("friends"));
    });
    connect(m_home, &HomePage::openProfile, this, [this] {
        navigate(QStringLiteral("profile"));
    });
    connect(m_home, &HomePage::demoInfo, this, &MainWindow::showDemoIntro);

    connect(m_games, &GamesPage::openPlace, this, [this](const QString &id) {
        navigate(QStringLiteral("place"), id);
    });
    connect(m_search, &SearchPage::openPlace, this, [this](const QString &id) {
        navigate(QStringLiteral("place"), id);
    });

    connect(m_place, &PlacePage::backRequested, this, [this] {
        navigate(m_placeReturn.isEmpty() ? QStringLiteral("home") : m_placeReturn);
    });
    connect(m_place, &PlacePage::playRequested, this, &MainWindow::playPlace);
    connect(m_place, &PlacePage::openPlace, this, [this](const QString &id) {
        navigate(QStringLiteral("place"), id);
    });
    connect(m_place, &PlacePage::notify, this, &MainWindow::showToast);

    connect(m_develop, &DevelopPage::openPlace, this, [this](const QString &id) {
        navigate(QStringLiteral("place"), id);
    });
    connect(m_robux, &RobuxPage::goHome, this, [this] {
        navigate(QStringLiteral("home"));
    });
    connect(m_friends, &FriendsPage::notify, this, &MainWindow::showToast);
    connect(m_profile, &ProfilePage::openSettings, this, [this] {
        navigate(QStringLiteral("settings"));
    });
    connect(m_profile, &ProfilePage::openPlace, this, [this](const QString &id) {
        navigate(QStringLiteral("place"), id);
    });
    connect(m_profile, &ProfilePage::createAccount, this, [this] {
        Store::instance().logout();
        emit loggedOut();
    });
    connect(m_settings, &SettingsPage::loggedOut, this, [this] {
        emit loggedOut();
    });
    connect(m_settings, &SettingsPage::dataErased, this, [this] {
        Store::instance().logout();
        emit loggedOut();
    });
    connect(m_settings, &SettingsPage::notify, this, &MainWindow::showToast);
    connect(m_settings, &SettingsPage::openProfile, this, [this] {
        navigate(QStringLiteral("profile"));
    });
}

void MainWindow::navigate(const QString &route, const QString &argument)
{
    if (route == QStringLiteral("place")) {
        if (argument.isEmpty()) {
            navigate(QStringLiteral("home"));
            return;
        }
        if (m_route != QStringLiteral("place") && !m_route.isEmpty())
            m_placeReturn = m_route;
        m_nav->setActive(QString());
        m_place->setPlaceId(argument);
        m_stack->setCurrentWidget(m_place);
        m_route = QStringLiteral("place");
        return;
    }

    if (route == QStringLiteral("home")) {
        m_nav->setActive(QString());
        m_home->refreshPage();
        m_stack->setCurrentWidget(m_home);
        m_route = QStringLiteral("home");
    } else if (route == QStringLiteral("games")) {
        m_nav->setActive(QStringLiteral("games"));
        m_stack->setCurrentWidget(m_games);
        m_route = QStringLiteral("games");
    } else if (route == QStringLiteral("catalog")) {
        m_nav->setActive(QStringLiteral("catalog"));
        m_stack->setCurrentWidget(m_catalog);
        m_route = QStringLiteral("catalog");
    } else if (route == QStringLiteral("develop")) {
        m_nav->setActive(QStringLiteral("develop"));
        m_stack->setCurrentWidget(m_develop);
        m_route = QStringLiteral("develop");
    } else if (route == QStringLiteral("robux")) {
        m_nav->setActive(QStringLiteral("robux"));
        m_stack->setCurrentWidget(m_robux);
        m_route = QStringLiteral("robux");
    } else if (route == QStringLiteral("friends")) {
        m_nav->setActive(QString());
        m_friends->refreshPage();
        m_stack->setCurrentWidget(m_friends);
        m_route = QStringLiteral("friends");
    } else if (route == QStringLiteral("profile")) {
        m_nav->setActive(QString());
        m_profile->refreshPage();
        m_stack->setCurrentWidget(m_profile);
        m_route = QStringLiteral("profile");
    } else if (route == QStringLiteral("settings")) {
        m_nav->setActive(QString());
        m_settings->refreshPage();
        m_stack->setCurrentWidget(m_settings);
        m_route = QStringLiteral("settings");
    } else if (route == QStringLiteral("search")) {
        m_nav->setActive(QString());
        m_search->search(argument);
        m_stack->setCurrentWidget(m_search);
        m_route = QStringLiteral("search");
    } else {
        navigate(QStringLiteral("home"));
    }
}

void MainWindow::performSearch(const QString &text)
{
    if (text.trimmed().isEmpty()) {
        if (m_route == QStringLiteral("search"))
            navigate(QStringLiteral("home"));
        return;
    }
    m_nav->setActive(QString());
    m_search->search(text);
    m_stack->setCurrentWidget(m_search);
    m_route = QStringLiteral("search");
}

void MainWindow::applyTheme()
{
    const QString themeId = Theme::currentId();
    if (themeId != m_lastTheme) {
        qApp->setStyleSheet(Theme::styleSheet());
        QPalette palette = qApp->palette();
        palette.setColor(QPalette::PlaceholderText, Theme::palette().muted);
        qApp->setPalette(palette);
        m_lastTheme = themeId;
        if (m_toast) {
            m_toast->setStyleSheet(QStringLiteral("background: #1F2C39; color: #FFFFFF; border-radius: 4px; padding: 9px 16px; font-size: 13px;"));
        }
        update();
    }
    updateUserChrome();
}

void MainWindow::updateUserChrome()
{
    if (!m_nav)
        return;
    const UserProfile &profile = Store::instance().profile();
    const QString name = profile.displayName.isEmpty() ? profile.username : profile.displayName;
    m_nav->setProfile(name, profile.avatarColor, profile.face);
}

void MainWindow::showNotifications()
{
    QMenu menu(this);
    for (const auto &notification : Store::instance().notifications()) {
        QAction *action = menu.addAction(notification.title);
        connect(action, &QAction::triggered, this, [this, notification] {
            navigate(notification.route, notification.arg);
        });
    }
    menu.addSeparator();
    QAction *settings = menu.addAction(QStringLiteral("Настройки уведомлений"));
    connect(settings, &QAction::triggered, this, [this] {
        navigate(QStringLiteral("settings"));
    });
    m_nav->setUnread(false);
    menu.exec(QCursor::pos());
}

void MainWindow::showDemoOnFirstRun()
{
    if (m_demoShown)
        return;
    m_demoShown = true;
    if (Store::instance().demoSeen())
        return;
    Store::instance().markDemoSeen();
    if (Dialogs::demoIntro(this))
        navigate(QStringLiteral("place"), QStringLiteral("demo"));
}

void MainWindow::showDemoIntro()
{
    m_demoShown = true;
    Store::instance().markDemoSeen();
    if (Dialogs::demoIntro(this))
        navigate(QStringLiteral("place"), QStringLiteral("demo"));
}

void MainWindow::playPlace(const QString &placeId)
{
    const Place place = Store::instance().place(placeId);
    if (place.id.isEmpty())
        return;
    if (place.demo) {
        Dialogs::demoGame(this, place);
    } else {
        Dialogs::message(this, QStringLiteral("Запуск плейса"),
                         QStringLiteral("В %1 доступен только демо-плейс: игровой движок ещё не подключён.\n\nОткройте BloxBack Demo Island, чтобы посмотреть демонстрационную сцену.").arg(Store::versionLabel()));
    }
}

void MainWindow::showToast(const QString &message)
{
    if (!m_toast)
        return;
    m_toast->setText(message);
    m_toast->setStyleSheet(QStringLiteral("background: #1F2C39; color: #FFFFFF; border-radius: 4px; padding: 9px 16px; font-size: 13px;"));
    m_toast->setMaximumWidth(qMax(200, width() - 80));
    m_toast->adjustSize();
    updateToastPosition();
    m_toast->show();
    m_toast->raise();
    m_toastTimer->start();
}

void MainWindow::updateToastPosition()
{
    if (!m_toast || !m_toast->isVisible())
        return;
    const int x = (width() - m_toast->width()) / 2;
    const int y = height() - m_toast->height() - 26;
    m_toast->move(qMax(10, x), qMax(10, y));
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    updateToastPosition();
}
