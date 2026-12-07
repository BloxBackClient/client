#pragma once

#include <QHash>
#include <QObject>
#include <QString>

class I18n : public QObject
{
    Q_OBJECT
public:
    static I18n &instance();

    QString language() const;
    bool isEnglish() const;

    void setLanguage(const QString &code);
    QString t(const QString &source) const;

signals:
    void languageChanged();

private:
    I18n();
    void loadEnglish();

    QString m_language = QStringLiteral("ru");
    QHash<QString, QString> m_english;
    bool m_loaded = false;
};

inline QString L(const QString &source)
{
    return I18n::instance().t(source);
}
