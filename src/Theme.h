#pragma once

#include <QColor>
#include <QString>
#include <QVector>

struct Palette
{
    QString id;
    QString name;
    QColor bg;
    QColor surface;
    QColor surfaceAlt;
    QColor border;
    QColor borderStrong;
    QColor text;
    QColor muted;
    QColor nav;
    QColor navAlt;
    QColor navText;
    QColor primary;
    QColor primaryHover;
    QColor primaryPressed;
    QColor success;
    QColor successHover;
    QColor danger;
    QColor dangerHover;
    QColor accent;
    QColor input;
    QColor inputBorder;
    QColor chipBg;
    QColor chipText;
    QColor banner;
};

namespace Theme
{
const QVector<Palette> &palettes();
const Palette &palette();
const Palette &palette(const QString &id);
QString currentId();
void setCurrentId(const QString &id);
QString styleSheet();
QString authStyleSheet();
QColor blend(const QColor &a, const QColor &b, qreal t);
QColor readableOn(const QColor &background);
QString hex(const QColor &color);
} // namespace Theme
