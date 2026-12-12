#pragma once

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QVariant>

struct UserProfile
{
    QString username;
    QString displayName;
};

class Store : public QObject
{
    Q_OBJECT
public:
    static Store &instance();

    void init();

    bool isLoggedIn() const;
    const UserProfile &profile() const;

    bool loginByNickname(const QString &nickname, QString *error);
    void logout();

    QString language() const;
    void setLanguage(const QString &code);

    QVariant setting(const QString &key, const QVariant &fallback = QVariant()) const;
    void setSetting(const QString &key, const QVariant &value);

    static QString versionLabel();
    static QString version();
    QString dataFilePath() const;

signals:
    void authChanged();
    void languageChanged();
    void settingsChanged();

private:
    Store();
    void load();
    void save();
    QJsonObject defaults() const;

    QJsonObject m_settings;
    UserProfile m_profile;
    QString m_language = QStringLiteral("ru");
    bool m_loggedIn = false;
    bool m_initialized = false;
};
