#pragma once

#include <QColor>
#include <QPair>
#include <QString>
#include <QVector>

#include "Widgets.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTextEdit;

class HomePage : public PageBase
{
    Q_OBJECT
public:
    explicit HomePage(QWidget *parent = nullptr);

signals:
    void openPlace(const QString &placeId);
    void openGames();
    void openFriends();
    void openProfile();
    void demoInfo();

protected:
    void rebuild() override;
};

class GamesPage : public PageBase
{
    Q_OBJECT
public:
    explicit GamesPage(QWidget *parent = nullptr);

    void setFilter(const QString &filter);

signals:
    void openPlace(const QString &placeId);

protected:
    void rebuild() override;

private:
    QString m_filter = QStringLiteral("popular");
    QString m_query;
    QString m_genre;
};

class SearchPage : public PageBase
{
    Q_OBJECT
public:
    explicit SearchPage(QWidget *parent = nullptr);

    void search(const QString &query);

signals:
    void openPlace(const QString &placeId);

protected:
    void rebuild() override;

private:
    QString m_query;
};

class PlacePage : public PageBase
{
    Q_OBJECT
public:
    explicit PlacePage(QWidget *parent = nullptr);

    void setPlaceId(const QString &placeId);
    QString placeId() const;

signals:
    void backRequested();
    void playRequested(const QString &placeId);
    void openPlace(const QString &placeId);
    void notify(const QString &message);

protected:
    void rebuild() override;

private:
    void refreshVotes();

    QString m_placeId;
    QPushButton *m_likeButton = nullptr;
    QPushButton *m_dislikeButton = nullptr;
    QPushButton *m_favoriteButton = nullptr;
};

class CatalogPage : public PageBase
{
    Q_OBJECT
public:
    explicit CatalogPage(QWidget *parent = nullptr);

signals:
    void notify(const QString &message);

protected:
    void rebuild() override;

private:
    QString m_filter = QStringLiteral("all");
    QString m_query;
};

class MessagesPage : public PageBase
{
    Q_OBJECT
public:
    explicit MessagesPage(QWidget *parent = nullptr);

    void openThreadFor(const QString &personId);

protected:
    void rebuild() override;

private:
    QString m_threadId;
};

class AvatarPage : public PageBase
{
    Q_OBJECT
public:
    explicit AvatarPage(QWidget *parent = nullptr);

signals:
    void notify(const QString &message);

protected:
    void rebuild() override;
};

class GroupsPage : public PageBase
{
    Q_OBJECT
public:
    explicit GroupsPage(QWidget *parent = nullptr);

signals:
    void notify(const QString &message);

protected:
    void rebuild() override;

private:
    QString m_query;
};

class NotificationsPage : public PageBase
{
    Q_OBJECT
public:
    explicit NotificationsPage(QWidget *parent = nullptr);

signals:
    void navigateTo(const QString &route, const QString &argument);

protected:
    void rebuild() override;
};

class DevelopPage : public PageBase
{
    Q_OBJECT
public:
    explicit DevelopPage(QWidget *parent = nullptr);

signals:
    void openPlace(const QString &placeId);

protected:
    void rebuild() override;
};

class RobuxPage : public PageBase
{
    Q_OBJECT
public:
    explicit RobuxPage(QWidget *parent = nullptr);

signals:
    void goHome();

protected:
    void rebuild() override;
};

class FriendsPage : public PageBase
{
    Q_OBJECT
public:
    explicit FriendsPage(QWidget *parent = nullptr);

signals:
    void notify(const QString &message);

protected:
    void rebuild() override;

private:
    int m_tab = 0;
    QString m_query;
};

class ProfilePage : public PageBase
{
    Q_OBJECT
public:
    explicit ProfilePage(QWidget *parent = nullptr);

signals:
    void openSettings();
    void openPlace(const QString &placeId);
    void createAccount();

protected:
    void rebuild() override;
};

class SettingsPage : public PageBase
{
    Q_OBJECT
public:
    explicit SettingsPage(QWidget *parent = nullptr);

signals:
    void loggedOut();
    void dataErased();
    void notify(const QString &message);
    void openProfile();
    void openAvatar();

protected:
    void rebuild() override;

private:
    void updateColorButtons();
    void saveProfile();
    void changePassword();
    void resetAllSettings();
    void eraseData();
    void refreshThemeChecks();

    AvatarWidget *m_avatar = nullptr;
    QLineEdit *m_display = nullptr;
    QTextEdit *m_bio = nullptr;
    QLabel *m_bioCount = nullptr;
    QComboBox *m_face = nullptr;
    QLabel *m_profileNote = nullptr;
    QColor m_color;
    QVector<QPushButton *> m_colorButtons;
    QVector<QColor> m_colors;

    QVector<QPair<QString, QPushButton *>> m_themeButtons;
    QCheckBox *m_compact = nullptr;
    QCheckBox *m_animations = nullptr;

    QLineEdit *m_oldPassword = nullptr;
    QLineEdit *m_newPassword = nullptr;
    QLineEdit *m_newConfirm = nullptr;
    QLabel *m_passwordNote = nullptr;

    QComboBox *m_profilePrivacy = nullptr;
    QComboBox *m_requestPrivacy = nullptr;
    QComboBox *m_messagePrivacy = nullptr;
    QCheckBox *m_showOnline = nullptr;
    QCheckBox *m_searchable = nullptr;

    QCheckBox *m_notifyFriends = nullptr;
    QCheckBox *m_notifyActivity = nullptr;
    QCheckBox *m_notifyNew = nullptr;
    QCheckBox *m_sounds = nullptr;

    QLabel *m_statusNote = nullptr;
    int m_section = 0;
};
