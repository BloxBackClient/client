#pragma once

#include <QMainWindow>
#include <QString>

class QLabel;
class QResizeEvent;
class QStackedWidget;
class QTimer;

class NavBar;
class HomePage;
class GamesPage;
class SearchPage;
class PlacePage;
class CatalogPage;
class DevelopPage;
class RobuxPage;
class FriendsPage;
class ProfilePage;
class SettingsPage;
class MessagesPage;
class AvatarPage;
class GroupsPage;
class NotificationsPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

signals:
    void loggedOut();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void buildUi();
    void connectPages();
    void navigate(const QString &route, const QString &argument = QString());
    void performSearch(const QString &text);
    void applyTheme();
    void updateUserChrome();
    void showUserMenu();
    void showDemoOnFirstRun();
    void showDemoIntro();
    void showToast(const QString &message);
    void playPlace(const QString &placeId);
    void updateToastPosition();
    void updateNavBadges();
    void rebuildUi();

    NavBar *m_nav = nullptr;
    QStackedWidget *m_stack = nullptr;

    HomePage *m_home = nullptr;
    GamesPage *m_games = nullptr;
    SearchPage *m_search = nullptr;
    PlacePage *m_place = nullptr;
    CatalogPage *m_catalog = nullptr;
    DevelopPage *m_develop = nullptr;
    RobuxPage *m_robux = nullptr;
    FriendsPage *m_friends = nullptr;
    ProfilePage *m_profile = nullptr;
    SettingsPage *m_settings = nullptr;
    MessagesPage *m_messages = nullptr;
    AvatarPage *m_avatar = nullptr;
    GroupsPage *m_groups = nullptr;
    NotificationsPage *m_notifications = nullptr;

    QLabel *m_toast = nullptr;
    QTimer *m_toastTimer = nullptr;

    QString m_route;
    QString m_placeReturn = QStringLiteral("home");
    QString m_searchQuery;
    QString m_lastTheme;
    bool m_demoShown = false;
    bool m_rebuilding = false;
};
