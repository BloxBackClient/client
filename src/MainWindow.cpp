#include "MainWindow.h"
#include "Dialogs.h"
#include "GameWindow.h"
#include "I18n.h"
#include "Pages.h"
#include "Store.h"
#include "Theme.h"
#include "Widgets.h"

#include <QAction>
#include <QApplication>
#include <QCursor>
#include <QIcon>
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
    updateNavBadges();

    connect(&Store::instance(), &Store::profileChanged, this, &MainWindow::updateUserChrome);
    connect(&Store::instance(), &Store::settingsChanged, this, &MainWindow::applyTheme);
    connect(&Store::instance(), &Store::equipmentChanged, this, &MainWindow::updateUserChrome);
    connect(&Store::instance(), &Store::messagesChanged, this, &MainWindow::updateNavBadges);
    connect(&Store::instance(), &Store::notificationsChanged, this, &MainWindow::updateNavBadges);
    connect(&I18n::instance(), &I18n::languageChanged, this, [this] {
        QTimer::singleShot(50, this, &MainWindow::rebuildUi);
    });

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
    m_messages = new MessagesPage(m_stack);
    m_avatar = new AvatarPage(m_stack);
    m_groups = new GroupsPage(m_stack);
    m_notifications = new NotificationsPage(m_stack);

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
    m_stack->addWidget(m_messages);
    m_stack->addWidget(m_avatar);
    m_stack->addWidget(m_groups);
    m_stack->addWidget(m_notifications);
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
    connect(m_nav, &NavBar::profileClicked, this, &MainWindow::showUserMenu);
    connect(m_nav, &NavBar::settingsClicked, this, [this] {
        navigate(QStringLiteral("settings"));
    });
    connect(m_nav, &NavBar::friendsClicked, this, [this] {
        navigate(QStringLiteral("friends"));
    });
    connect(m_nav, &NavBar::robuxClicked, this, [this] {
        navigate(QStringLiteral("robux"));
    });
    connect(m_nav, &NavBar::notificationsClicked, this, [this] {
        navigate(QStringLiteral("notifications"));
    });
    connect(m_nav, &NavBar::messagesClicked, this, [this] {
        navigate(QStringLiteral("messages"));
    });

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
    connect(m_settings, &SettingsPage::openAvatar, this, [this] {
        navigate(QStringLiteral("avatar"));
    });

    connect(m_catalog, &CatalogPage::notify, this, &MainWindow::showToast);
    connect(m_avatar, &AvatarPage::notify, this, &MainWindow::showToast);
    connect(m_groups, &GroupsPage::notify, this, &MainWindow::showToast);
    connect(m_notifications, &NotificationsPage::navigateTo, this, [this](const QString &route, const QString &argument) {
        navigate(route, argument);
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
    } else if (route == QStringLiteral("messages")) {
        m_nav->setActive(QString());
        if (!argument.isEmpty())
            m_messages->openThreadFor(argument);
        else
            m_messages->refreshPage();
        m_stack->setCurrentWidget(m_messages);
        m_route = QStringLiteral("messages");
    } else if (route == QStringLiteral("avatar")) {
        m_nav->setActive(QString());
        m_avatar->refreshPage();
        m_stack->setCurrentWidget(m_avatar);
        m_route = QStringLiteral("avatar");
    } else if (route == QStringLiteral("groups")) {
        m_nav->setActive(QString());
        m_groups->refreshPage();
        m_stack->setCurrentWidget(m_groups);
        m_route = QStringLiteral("groups");
    } else if (route == QStringLiteral("notifications")) {
        m_nav->setActive(QString());
        m_notifications->refreshPage();
        m_stack->setCurrentWidget(m_notifications);
        m_route = QStringLiteral("notifications");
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
    m_searchQuery = text;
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
    m_nav->setProfile(name, profile.avatarColor, profile.face, Store::instance().equippedItems());
}

void MainWindow::updateNavBadges()
{
    if (!m_nav)
        return;
    m_nav->setMessageCount(Store::instance().unreadMessages());
    m_nav->setNotificationCount(Store::instance().unreadNotifications());
}

void MainWindow::showUserMenu()
{
    QMenu menu(this);
    QAction *profile = menu.addAction(L(QStringLiteral("Мой профиль")));
    connect(profile, &QAction::triggered, this, [this] { navigate(QStringLiteral("profile")); });

    QAction *avatar = menu.addAction(L(QStringLiteral("Avatar")));
    connect(avatar, &QAction::triggered, this, [this] { navigate(QStringLiteral("avatar")); });

    QAction *messages = menu.addAction(L(QStringLiteral("Сообщения")));
    connect(messages, &QAction::triggered, this, [this] { navigate(QStringLiteral("messages")); });

    QAction *groups = menu.addAction(L(QStringLiteral("Группы")));
    connect(groups, &QAction::triggered, this, [this] { navigate(QStringLiteral("groups")); });

    menu.addSeparator();
    QMenu *language = menu.addMenu(L(QStringLiteral("Язык")));
    QAction *russian = language->addAction(L(QStringLiteral("Русский")));
    QAction *english = language->addAction(QStringLiteral("English"));
    russian->setCheckable(true);
    english->setCheckable(true);
    russian->setChecked(!I18n::instance().isEnglish());
    english->setChecked(I18n::instance().isEnglish());
    connect(russian, &QAction::triggered, this, [] { Store::instance().setLanguage(QStringLiteral("ru")); });
    connect(english, &QAction::triggered, this, [] { Store::instance().setLanguage(QStringLiteral("en")); });

    menu.addSeparator();
    QAction *settings = menu.addAction(L(QStringLiteral("Настройки")));
    connect(settings, &QAction::triggered, this, [this] { navigate(QStringLiteral("settings")); });

    QAction *logout = menu.addAction(L(QStringLiteral("Выйти из аккаунта")));
    connect(logout, &QAction::triggered, this, [this] {
        if (Dialogs::confirm(this, L(QStringLiteral("Выйти из аккаунта?")),
                             L(QStringLiteral("Вы вернётесь на экран входа. Локальные данные профиля сохранятся.")),
                             L(QStringLiteral("Выйти")))) {
            Store::instance().logout();
            emit loggedOut();
        }
    });
    menu.exec(QCursor::pos());
}

void MainWindow::rebuildUi()
{
    if (m_rebuilding)
        return;
    m_rebuilding = true;

    const QString route = m_route;
    QString argument;
    if (route == QStringLiteral("place") && m_place)
        argument = m_place->placeId();
    else if (route == QStringLiteral("search"))
        argument = m_searchQuery;

    if (m_toast)
        m_toast->hide();
    if (QWidget *old = takeCentralWidget())
        old->deleteLater();

    m_nav = nullptr;
    m_stack = nullptr;
    m_home = nullptr;
    m_games = nullptr;
    m_search = nullptr;
    m_place = nullptr;
    m_catalog = nullptr;
    m_develop = nullptr;
    m_robux = nullptr;
    m_friends = nullptr;
    m_profile = nullptr;
    m_settings = nullptr;
    m_messages = nullptr;
    m_avatar = nullptr;
    m_groups = nullptr;
    m_notifications = nullptr;

    buildUi();
    connectPages();
    updateUserChrome();
    updateNavBadges();
    navigate(route.isEmpty() ? QStringLiteral("home") : route, argument);
    if (m_toast)
        m_toast->raise();
    m_rebuilding = false;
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

    if (!place.engine.isEmpty()) {
        auto *game = new GameWindow(place.title, place.engine,
                                    Store::instance().profile().username, this);
        game->show();
        game->raise();
        game->activateWindow();
        return;
    }

    Dialogs::message(this, L(QStringLiteral("Серверов пока нет")),
                     L(QStringLiteral("Этот плейс откроется, когда появятся серверы BloxBack.\n\nСейчас локально работают BloxBack Test Place и BloxBack Demo Island — они запускаются на встроенном движке BloxBack Engine 1.0.0.")));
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
