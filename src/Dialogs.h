#pragma once

#include <QString>
#include <QWidget>

struct Person;
struct Place;

namespace Dialogs
{
void message(QWidget *parent, const QString &title, const QString &text, const QString &okText = QStringLiteral("Понятно"));
bool confirm(QWidget *parent, const QString &title, const QString &text, const QString &okText,
             const QString &cancelText = QStringLiteral("Отмена"));
void robux(QWidget *parent);
bool demoIntro(QWidget *parent);
void demoGame(QWidget *parent, const Place &place);
void about(QWidget *parent);
void platforms(QWidget *parent);
void person(QWidget *parent, const Person &person);
} // namespace Dialogs
