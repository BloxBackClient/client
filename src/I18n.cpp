#include "I18n.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

I18n &I18n::instance()
{
    static I18n i18n;
    return i18n;
}

I18n::I18n() = default;

QString I18n::language() const
{
    return m_language;
}

bool I18n::isEnglish() const
{
    return m_language == QStringLiteral("en");
}

void I18n::loadEnglish()
{
    if (m_loaded)
        return;
    m_loaded = true;

    QFile file(QStringLiteral(":/assets/i18n/en.json"));
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return;

    const QJsonObject object = doc.object();
    for (auto it = object.begin(); it != object.end(); ++it)
        m_english.insert(it.key(), it.value().toString());
}

void I18n::setLanguage(const QString &code)
{
    const QString normalized = code.startsWith(QStringLiteral("en")) ? QStringLiteral("en")
                                                                     : QStringLiteral("ru");
    if (normalized == m_language)
        return;
    m_language = normalized;
    if (m_language == QStringLiteral("en"))
        loadEnglish();
    emit languageChanged();
}

QString I18n::t(const QString &source) const
{
    if (m_language != QStringLiteral("en") || source.isEmpty())
        return source;
    const auto it = m_english.constFind(source);
    return it == m_english.constEnd() ? source : it.value();
}
