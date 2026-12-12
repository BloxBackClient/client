#include "Store.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

Store &Store::instance()
{
    static Store store;
    return store;
}

Store::Store() = default;

QString Store::versionLabel()
{
    return QStringLiteral("BUILD v1.0.3");
}

QString Store::version()
{
    return QStringLiteral("1.0.3");
}

QString Store::dataFilePath() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return dir + QStringLiteral("/profile.json");
}

QJsonObject Store::defaults() const
{
    QJsonObject object;
    object.insert(QStringLiteral("lastNick"), QString());
    return object;
}

void Store::init()
{
    if (m_initialized)
        return;
    m_initialized = true;
    load();
    const QString nick = m_settings.value(QStringLiteral("lastNick")).toString();
    if (!nick.isEmpty()) {
        m_profile.username = nick;
        m_profile.displayName = nick;
        m_loggedIn = true;
    }
}

void Store::load()
{
    m_settings = defaults();
    QFile file(dataFilePath());
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (!document.isObject())
        return;
    const QJsonObject root = document.object();
    m_language = root.value(QStringLiteral("language")).toString(QStringLiteral("ru"));
    const QJsonObject settings = root.value(QStringLiteral("settings")).toObject();
    for (auto it = settings.begin(); it != settings.end(); ++it)
        m_settings.insert(it.key(), it.value());
}

void Store::save()
{
    QJsonObject root;
    root.insert(QStringLiteral("language"), m_language);
    root.insert(QStringLiteral("settings"), m_settings);
    QDir().mkpath(QFileInfo(dataFilePath()).absolutePath());
    QSaveFile file(dataFilePath());
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    file.commit();
}

bool Store::isLoggedIn() const
{
    return m_loggedIn;
}

const UserProfile &Store::profile() const
{
    return m_profile;
}

bool Store::loginByNickname(const QString &nickname, QString *error)
{
    static const QRegularExpression pattern(QStringLiteral("^[A-Za-z0-9_-]{3,20}$"));
    const QString nick = nickname.trimmed();
    if (!pattern.match(nick).hasMatch()) {
        if (error)
            *error = QStringLiteral("Ник: 3–20 символов, латиница, цифры, дефис и подчёркивание.");
        return false;
    }
    m_profile.username = nick;
    m_profile.displayName = nick;
    m_loggedIn = true;
    m_settings.insert(QStringLiteral("lastNick"), nick);
    save();
    emit authChanged();
    return true;
}

void Store::logout()
{
    m_loggedIn = false;
    m_profile = UserProfile();
    m_settings.insert(QStringLiteral("lastNick"), QString());
    save();
    emit authChanged();
}

QString Store::language() const
{
    return m_language;
}

void Store::setLanguage(const QString &code)
{
    if (m_language == code)
        return;
    m_language = code;
    save();
    emit languageChanged();
}

QVariant Store::setting(const QString &key, const QVariant &fallback) const
{
    if (!m_settings.contains(key))
        return fallback;
    return m_settings.value(key).toVariant();
}

void Store::setSetting(const QString &key, const QVariant &value)
{
    m_settings.insert(key, QJsonValue::fromVariant(value));
    save();
    emit settingsChanged();
}
