#pragma once

#include <QColor>
#include <QDate>
#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVector>

struct Place
{
    QString id;
    QString title;
    QString creator;
    QString description;
    QString image;
    QString genre;
    QString updated;
    int playing = 0;
    int visits = 0;
    int favorites = 0;
    int baseLikes = 0;
    int baseDislikes = 0;
    bool demo = false;
    int freshness = 0;
    QString engine; // engine place id when the place is playable offline
};

struct Person
{
    QString id;
    QString name;
    QString status;
    QString face;
    QColor color;
    bool online = false;
    QString kind; // friend | request | suggested | none
};

struct CatalogItem
{
    QString id;
    QString name;
    QString creator;
    QString image;
    QString category;
    int price = 0;
    QString slot;
};

struct MessageEntry
{
    QString text;
    bool fromMe = false;
    QString time;
};

struct ThreadInfo
{
    QString id;
    QString personId;
    QString name;
    QString status;
    QString face;
    QColor color;
    QVector<MessageEntry> messages;
    int unread = 0;
};

struct GroupInfo
{
    QString id;
    QString name;
    QString description;
    QString category;
    QColor color;
    int members = 0;
    bool joined = false;
};

struct EventInfo
{
    QString id;
    QString title;
    QString description;
    QString date;
    QString time;
    bool attending = false;
};

struct ActivityEntry
{
    QString friendName;
    QString action;
    QString placeId;
    QString time;
    QColor color;
    QString face;
};

struct NotificationEntry
{
    QString id;
    QString title;
    QString text;
    QString route;
    QString arg;
    QString time;
    bool unread = true;
};

struct UserProfile
{
    QString username;
    QString displayName;
    QString bio;
    QString face = QStringLiteral("smile");
    QColor avatarColor = QColor("#2F6FA8");
    QDate joined = QDate::currentDate();
    bool guest = false;
};

class Store : public QObject
{
    Q_OBJECT
public:
    static Store &instance();

    void init();

    bool isLoggedIn() const;
    bool isGuest() const;
    const UserProfile &profile() const;

    bool registerAccount(const QString &username, const QString &password, const QDate &birthday,
                         const QString &gender, QString *error);
    bool login(const QString &username, const QString &password, QString *error);
    void loginGuest();
    void logout();

    const QVector<Place> &places() const;
    Place place(const QString &id) const;
    const QVector<CatalogItem> &catalog() const;

    QVector<Person> friends() const;
    QVector<Person> requests() const;
    QVector<Person> suggestions() const;
    QVector<Person> allPeople() const;
    QVector<Person> searchPeople(const QString &query) const;
    QVector<Place> searchPlaces(const QString &query) const;
    QVector<Place> sortedPlaces(const QString &filter) const;

    const QVector<ActivityEntry> &activity() const;
    const QVector<NotificationEntry> &notifications() const;
    int unreadNotifications() const;
    void markNotificationRead(const QString &notificationId);
    void markAllNotificationsRead();

    const QVector<ThreadInfo> &threads() const;
    ThreadInfo thread(const QString &threadId) const;
    int unreadMessages() const;
    void sendMessage(const QString &threadId, const QString &text);
    void markThreadRead(const QString &threadId);

    const QVector<GroupInfo> &groups() const;
    void toggleGroup(const QString &groupId);

    const QVector<EventInfo> &events() const;
    void toggleEvent(const QString &eventId);

    bool isEquipped(const QString &itemId) const;
    QStringList equippedItems() const;
    void toggleEquip(const QString &itemId);

    int myVote(const QString &placeId) const;
    int likes(const QString &placeId) const;
    int dislikes(const QString &placeId) const;
    void vote(const QString &placeId, int direction);

    bool isFavorite(const QString &placeId) const;
    int favoritesCount() const;
    void toggleFavorite(const QString &placeId);

    void acceptRequest(const QString &personId);
    void declineRequest(const QString &personId);
    void removeFriend(const QString &personId);
    void addFriend(const QString &personId);

    void markDemoSeen();
    bool demoSeen() const;

    QString theme() const;
    void setTheme(const QString &themeId);

    QString language() const;
    void setLanguage(const QString &code);

    QVariant setting(const QString &key, const QVariant &fallback = QVariant()) const;
    void setSetting(const QString &key, const QVariant &value);
    void resetSettings();

    void updateProfile(const QString &displayName, const QString &bio, const QColor &color, const QString &face);
    bool changePassword(const QString &oldPassword, const QString &newPassword, QString *error);

    void eraseAllData();

    static QString versionLabel();
    static QString version();
    QString dataFilePath() const;

signals:
    void authChanged();
    void profileChanged();
    void votesChanged(const QString &placeId);
    void favoritesChanged(const QString &placeId);
    void friendsChanged();
    void settingsChanged();
    void messagesChanged();
    void groupsChanged();
    void eventsChanged();
    void notificationsChanged();
    void equipmentChanged();
    void dataErased();

private:
    Store();
    void seed();
    void load();
    void save();
    QJsonObject defaults() const;
    QJsonObject buildState() const;
    void applyPeopleState(const QJsonObject &root);
    Person *findPerson(const QString &id);
    const Place *findPlace(const QString &id) const;

    QVector<Place> m_places;
    QVector<CatalogItem> m_catalog;
    QVector<Person> m_people;
    QVector<ActivityEntry> m_activity;
    QVector<NotificationEntry> m_notifications;
    QVector<ThreadInfo> m_threads;
    QVector<GroupInfo> m_groups;
    QVector<EventInfo> m_events;

    QHash<QString, int> m_votes;
    QSet<QString> m_favorites;
    QSet<QString> m_equipped;
    QJsonObject m_settings;
    QJsonObject m_accounts;

    UserProfile m_profile;
    bool m_loggedIn = false;
    bool m_guest = false;
    bool m_initialized = false;
};
