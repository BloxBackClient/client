#include "Widgets.h"
#include "Theme.h"

#include <QDesktopServices>
#include <QFont>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QLinearGradient>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmapCache>
#include <QResizeEvent>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

namespace
{
QColor paletteText() { return Theme::palette().text; }
QColor paletteMuted() { return Theme::palette().muted; }
QColor paletteSurface() { return Theme::palette().surface; }
QColor paletteSurfaceAlt() { return Theme::palette().surfaceAlt; }
QColor paletteBorder() { return Theme::palette().border; }
QColor palettePrimary() { return Theme::palette().primary; }

void drawGlyph(QPainter &p, Glyph glyph, const QColor &color)
{
    p.setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    switch (glyph) {
    case Glyph::Search:
        p.drawEllipse(QPointF(10.5, 10.5), 5.8, 5.8);
        p.drawLine(QPointF(15.0, 15.0), QPointF(20.0, 20.0));
        break;
    case Glyph::Gear: {
        p.drawEllipse(QPointF(12, 12), 3.2, 3.2);
        p.drawEllipse(QPointF(12, 12), 6.6, 6.6);
        for (int i = 0; i < 8; ++i) {
            p.save();
            p.translate(12, 12);
            p.rotate(i * 45.0);
            p.drawLine(QPointF(0, -6.6), QPointF(0, -8.6));
            p.restore();
        }
        break;
    }
    case Glyph::Bell: {
        QPainterPath path;
        path.moveTo(6.0, 17.0);
        path.lineTo(18.0, 17.0);
        path.lineTo(17.0, 14.8);
        path.lineTo(17.0, 10.5);
        path.cubicTo(17.0, 6.0, 14.0, 4.0, 12.0, 4.0);
        path.cubicTo(10.0, 4.0, 7.0, 6.0, 7.0, 10.5);
        path.lineTo(7.0, 14.8);
        path.closeSubpath();
        p.drawPath(path);
        p.drawLine(QPointF(12.0, 17.0), QPointF(12.0, 19.2));
        break;
    }
    case Glyph::Friends:
        p.drawEllipse(QPointF(8.6, 9.0), 3.2, 3.2);
        p.drawArc(QRectF(4.0, 13.0, 9.2, 7.0), 0, 180 * 16);
        p.drawEllipse(QPointF(16.8, 10.0), 2.5, 2.5);
        p.drawArc(QRectF(13.4, 14.0, 6.8, 6.0), 0, 180 * 16);
        break;
    case Glyph::Play: {
        QPainterPath path;
        path.moveTo(8.5, 5.0);
        path.lineTo(19.0, 12.0);
        path.lineTo(8.5, 19.0);
        path.closeSubpath();
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawPath(path);
        break;
    }
    case Glyph::ThumbUp:
    case Glyph::ThumbDown: {
        p.save();
        if (glyph == Glyph::ThumbDown) {
            p.translate(0, 24);
            p.scale(1, -1);
        }
        QPainterPath path;
        path.moveTo(8.0, 11.0);
        path.lineTo(11.0, 11.0);
        path.lineTo(11.0, 5.6);
        path.cubicTo(11.0, 4.2, 12.2, 3.5, 13.2, 4.5);
        path.lineTo(15.8, 8.0);
        path.lineTo(18.0, 8.0);
        path.cubicTo(19.5, 8.0, 20.3, 9.2, 19.9, 10.5);
        path.lineTo(18.3, 18.0);
        path.cubicTo(18.0, 19.2, 17.0, 20.0, 15.8, 20.0);
        path.lineTo(8.0, 20.0);
        path.closeSubpath();
        path.addRect(QRectF(4.3, 11.0, 3.7, 9.0));
        p.drawPath(path);
        p.restore();
        break;
    }
    case Glyph::Plus:
        p.drawLine(QPointF(12, 5), QPointF(12, 19));
        p.drawLine(QPointF(5, 12), QPointF(19, 12));
        break;
    case Glyph::Close:
        p.drawLine(QPointF(6, 6), QPointF(18, 18));
        p.drawLine(QPointF(18, 6), QPointF(6, 18));
        break;
    case Glyph::ChevronLeft:
        p.drawLine(QPointF(15, 5), QPointF(8, 12));
        p.drawLine(QPointF(8, 12), QPointF(15, 19));
        break;
    case Glyph::Coin:
        p.drawEllipse(QPointF(12, 12), 8.4, 8.4);
        p.drawEllipse(QPointF(12, 12), 6.6, 6.6);
        {
            QFont font(QStringLiteral("Source Sans 3"));
            font.setPixelSize(7);
            font.setBold(true);
            p.setFont(font);
            p.drawText(QRectF(4, 5, 16, 14), Qt::AlignCenter, QStringLiteral("R$"));
        }
        break;
    case Glyph::User:
        p.drawEllipse(QPointF(12, 8.2), 3.9, 3.9);
        p.drawArc(QRectF(5.0, 13.0, 14.0, 9.0), 0, 180 * 16);
        break;
    case Glyph::Check:
        p.drawLine(QPointF(5, 12), QPointF(10, 17));
        p.drawLine(QPointF(10, 17), QPointF(19, 7));
        break;
    case Glyph::Trash:
        p.drawLine(QPointF(5, 7), QPointF(19, 7));
        p.drawLine(QPointF(9, 7), QPointF(9, 4.5));
        p.drawLine(QPointF(9, 4.5), QPointF(15, 4.5));
        p.drawLine(QPointF(15, 4.5), QPointF(15, 7));
        p.drawRoundedRect(QRectF(7, 7, 10, 12), 1.5, 1.5);
        p.drawLine(QPointF(10.5, 10), QPointF(10.5, 16));
        p.drawLine(QPointF(13.5, 10), QPointF(13.5, 16));
        break;
    case Glyph::External:
        p.drawRoundedRect(QRectF(5, 9, 10, 10), 1.5, 1.5);
        p.drawLine(QPointF(12, 12), QPointF(19.5, 4.5));
        p.drawLine(QPointF(14.5, 4.5), QPointF(19.5, 4.5));
        p.drawLine(QPointF(19.5, 4.5), QPointF(19.5, 9.5));
        break;
    case Glyph::Palette: {
        p.drawEllipse(QPointF(12, 12), 8.2, 8.2);
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(9, 9), 1.1, 1.1);
        p.drawEllipse(QPointF(15, 8.5), 1.1, 1.1);
        p.drawEllipse(QPointF(8, 14), 1.1, 1.1);
        p.drawEllipse(QPointF(14.5, 15), 1.1, 1.1);
        break;
    }
    case Glyph::Shield: {
        QPainterPath path;
        path.moveTo(12, 3.5);
        path.lineTo(19, 6.5);
        path.lineTo(19, 12.0);
        path.cubicTo(19, 16.2, 15.6, 19.2, 12, 20.5);
        path.cubicTo(8.4, 19.2, 5, 16.2, 5, 12.0);
        path.lineTo(5, 6.5);
        path.closeSubpath();
        p.drawPath(path);
        p.drawLine(QPointF(9, 12), QPointF(11.3, 14.3));
        p.drawLine(QPointF(11.3, 14.3), QPointF(15.5, 9.8));
        break;
    }
    case Glyph::Info:
        p.drawEllipse(QPointF(12, 12), 8.4, 8.4);
        p.drawLine(QPointF(12, 11), QPointF(12, 16.5));
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(12, 7.8), 1.1, 1.1);
        break;
    case Glyph::Grid:
        p.drawRoundedRect(QRectF(4.5, 4.5, 6, 6), 1, 1);
        p.drawRoundedRect(QRectF(13.5, 4.5, 6, 6), 1, 1);
        p.drawRoundedRect(QRectF(4.5, 13.5, 6, 6), 1, 1);
        p.drawRoundedRect(QRectF(13.5, 13.5, 6, 6), 1, 1);
        break;
    case Glyph::Code:
        p.drawLine(QPointF(9, 8), QPointF(5, 12));
        p.drawLine(QPointF(5, 12), QPointF(9, 16));
        p.drawLine(QPointF(15, 8), QPointF(19, 12));
        p.drawLine(QPointF(19, 12), QPointF(15, 16));
        break;
    case Glyph::Heart: {
        QPainterPath path;
        path.moveTo(12, 20);
        path.cubicTo(4, 14, 4, 8.5, 7.5, 6.5);
        path.cubicTo(10, 5.0, 12, 7.5, 12, 9.0);
        path.cubicTo(12, 7.5, 14, 5.0, 16.5, 6.5);
        path.cubicTo(20, 8.5, 20, 14, 12, 20);
        p.drawPath(path);
        break;
    }
    case Glyph::Star: {
        QPainterPath path;
        path.moveTo(12, 3.5);
        path.lineTo(14.6, 9.2);
        path.lineTo(20.5, 9.8);
        path.lineTo(16.0, 13.8);
        path.lineTo(17.4, 19.8);
        path.lineTo(12, 16.6);
        path.lineTo(6.6, 19.8);
        path.lineTo(8.0, 13.8);
        path.lineTo(3.5, 9.8);
        path.lineTo(9.4, 9.2);
        path.closeSubpath();
        p.drawPath(path);
        break;
    }
    case Glyph::Logout:
        p.drawLine(QPointF(10, 5.5), QPointF(5.5, 5.5));
        p.drawLine(QPointF(5.5, 5.5), QPointF(5.5, 18.5));
        p.drawLine(QPointF(5.5, 18.5), QPointF(10, 18.5));
        p.drawLine(QPointF(10, 12), QPointF(19.5, 12));
        p.drawLine(QPointF(16, 8.5), QPointF(19.5, 12));
        p.drawLine(QPointF(19.5, 12), QPointF(16, 15.5));
        break;
    case Glyph::Camera:
        p.drawRoundedRect(QRectF(3.5, 7.5, 17, 12), 2, 2);
        p.drawEllipse(QPointF(12, 13.5), 3.8, 3.8);
        p.drawLine(QPointF(8.5, 7.5), QPointF(10, 5));
        p.drawLine(QPointF(10, 5), QPointF(14, 5));
        p.drawLine(QPointF(14, 5), QPointF(15.5, 7.5));
        break;
    case Glyph::Moon: {
        QPainterPath path;
        path.setFillRule(Qt::OddEvenFill);
        path.addEllipse(QRectF(4, 3, 15, 18));
        path.addEllipse(QRectF(9, 1, 15, 18));
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawPath(path);
        break;
    }
    }
}

QPixmap logoMark(int size)
{
    QPixmap source(QStringLiteral(":/assets/images/logo.png"));
    QPixmap canvas(size * 2, size * 2);
    canvas.setDevicePixelRatio(2);
    canvas.fill(Qt::transparent);
    QPainter p(&canvas);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setBrush(QColor("#FFFFFF"));
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(QRectF(0, 0, size, size), size * 0.18, size * 0.18);
    if (!source.isNull()) {
        const QPixmap scaled = source.scaled(size - 4, size - 4, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        p.drawPixmap(QRectF((size - scaled.width() / 2.0) / 2.0, (size - scaled.height() / 2.0) / 2.0,
                            scaled.width() / 2.0, scaled.height() / 2.0),
                     scaled, QRectF(0, 0, scaled.width(), scaled.height()));
    }
    return canvas;
}
} // namespace

QPixmap glyphPixmap(Glyph glyph, const QColor &color, int size)
{
    if (size < 6)
        size = 6;
    QPixmap canvas(size * 2, size * 2);
    canvas.setDevicePixelRatio(2);
    canvas.fill(Qt::transparent);
    QPainter p(&canvas);
    p.scale((size * 2) / 24.0, (size * 2) / 24.0);
    drawGlyph(p, glyph, color);
    return canvas;
}

QIcon glyphIcon(Glyph glyph, const QColor &color, int size)
{
    return QIcon(glyphPixmap(glyph, color, size));
}

void paintAvatar(QPainter &p, const QRectF &rect, const QColor &color, const QString &face, bool online)
{
    if (rect.width() <= 1)
        return;
    const Palette &pal = Theme::palette();
    const qreal w = qMin(rect.width(), rect.height());
    const QRectF circle(rect.left() + (rect.width() - w) / 2.0, rect.top() + (rect.height() - w) / 2.0, w, w);
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);

    QColor background = Theme::blend(color, QColor("#FFFFFF"), 0.78);
    QColor edge = Theme::blend(color, QColor("#FFFFFF"), 0.55);
    p.setPen(QPen(edge, qMax(1.0, w * 0.018)));
    p.setBrush(background);
    p.drawEllipse(circle);

    const QRectF head(circle.left() + w * 0.31, circle.top() + w * 0.15, w * 0.38, w * 0.36);
    const QRectF body(circle.left() + w * 0.25, circle.top() + w * 0.51, w * 0.50, w * 0.29);
    const QRectF armLeft(circle.left() + w * 0.17, circle.top() + w * 0.53, w * 0.085, w * 0.23);
    const QRectF armRight(circle.left() + w * 0.745, circle.top() + w * 0.53, w * 0.085, w * 0.23);

    QColor skin = Theme::blend(color, QColor("#FFFFFF"), 0.48);
    QColor dark = Theme::blend(color, QColor("#101820"), 0.62);
    p.setPen(QPen(Theme::blend(color, QColor("#101820"), 0.25), qMax(1.0, w * 0.014)));
    p.setBrush(skin);
    p.drawRoundedRect(head, w * 0.07, w * 0.07);
    p.setBrush(color);
    p.drawRoundedRect(body, w * 0.06, w * 0.06);
    p.drawRoundedRect(armLeft, w * 0.03, w * 0.03);
    p.drawRoundedRect(armRight, w * 0.03, w * 0.03);

    const qreal eyeY = head.top() + head.height() * 0.42;
    const qreal eyeR = qMax(0.8, w * 0.026);
    p.setPen(Qt::NoPen);
    p.setBrush(dark);
    if (face == QStringLiteral("cool")) {
        p.drawRoundedRect(QRectF(head.left() + head.width() * 0.16, eyeY - eyeR * 1.4,
                                 head.width() * 0.68, eyeR * 2.6),
                          eyeR, eyeR);
    } else if (face == QStringLiteral("happy")) {
        QPen pen(dark, qMax(1.0, w * 0.018), Qt::SolidLine, Qt::RoundCap);
        p.setPen(pen);
        p.drawArc(QRectF(head.left() + head.width() * 0.22, eyeY - eyeR * 1.6, eyeR * 2.2, eyeR * 2.4), 0, 180 * 16);
        p.drawArc(QRectF(head.left() + head.width() * 0.58, eyeY - eyeR * 1.6, eyeR * 2.2, eyeR * 2.4), 0, 180 * 16);
    } else if (face == QStringLiteral("sleepy")) {
        QPen pen(dark, qMax(1.0, w * 0.018), Qt::SolidLine, Qt::RoundCap);
        p.setPen(pen);
        p.drawLine(QPointF(head.left() + head.width() * 0.24, eyeY), QPointF(head.left() + head.width() * 0.40, eyeY));
        p.drawLine(QPointF(head.left() + head.width() * 0.60, eyeY), QPointF(head.left() + head.width() * 0.76, eyeY));
    } else {
        p.drawEllipse(QPointF(head.left() + head.width() * 0.32, eyeY), eyeR, eyeR);
        p.drawEllipse(QPointF(head.left() + head.width() * 0.68, eyeY), eyeR, eyeR);
    }

    if (face != QStringLiteral("cool")) {
        QPen pen(dark, qMax(1.0, w * 0.018), Qt::SolidLine, Qt::RoundCap);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        const QRectF smile(head.left() + head.width() * 0.34, head.top() + head.height() * 0.52,
                           head.width() * 0.32, head.height() * 0.24);
        p.drawArc(smile, 200 * 16, 140 * 16);
    } else {
        QPen pen(dark, qMax(1.0, w * 0.018), Qt::SolidLine, Qt::RoundCap);
        p.setPen(pen);
        p.drawLine(QPointF(head.left() + head.width() * 0.40, head.top() + head.height() * 0.68),
                   QPointF(head.left() + head.width() * 0.62, head.top() + head.height() * 0.68));
    }

    if (online) {
        const qreal dot = w * 0.20;
        const QRectF dotRect(circle.right() - dot - w * 0.02, circle.bottom() - dot - w * 0.02, dot, dot);
        p.setPen(QPen(pal.surface, qMax(1.0, w * 0.03)));
        p.setBrush(pal.success);
        p.drawEllipse(dotRect);
    }
    p.restore();
}

QPixmap avatarPixmap(const QColor &color, const QString &face, int size)
{
    QPixmap pm(size * 2, size * 2);
    pm.setDevicePixelRatio(2);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    paintAvatar(p, QRectF(0, 0, size, size), color, face, false);
    return pm;
}

QString formatCount(int value)
{
    if (value >= 1000000) {
        QString text = QString::number(value / 1000000.0, 'f', value >= 10000000 ? 0 : 1);
        text.replace('.', ',');
        return text + QStringLiteral(" млн");
    }
    if (value >= 1000) {
        QString text = QString::number(value / 1000.0, 'f', 1);
        text.replace('.', ',');
        return text + QStringLiteral(" тыс.");
    }
    return QLocale(QLocale::Russian).toString(value);
}

QString formatPrice(int value)
{
    return QStringLiteral("R$ ") + QLocale(QLocale::Russian).toString(value);
}

Thumbnail::Thumbnail(const QString &imagePath, QWidget *parent)
    : QWidget(parent)
    , m_path(imagePath)
{
    setMinimumHeight(80);
    setImage(imagePath);
}

void Thumbnail::setImage(const QString &imagePath)
{
    m_path = imagePath;
    m_source = QPixmap();
    if (m_path.isEmpty())
        return;
    if (!QPixmapCache::find(m_path, &m_source)) {
        if (m_source.load(m_path))
            QPixmapCache::insert(m_path, m_source);
    }
    update();
}

void Thumbnail::setCornerRadius(int radius)
{
    m_radius = radius;
    update();
}

void Thumbnail::setBadge(const QString &badge, const QColor &color)
{
    m_badge = badge;
    Q_UNUSED(color);
    update();
}

void Thumbnail::setOverlayText(const QString &text)
{
    m_overlay = text;
    update();
}

QSize Thumbnail::sizeHint() const
{
    return QSize(208, 112);
}

void Thumbnail::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = rect().adjusted(0.5, 0.5, -0.5, -0.5);
    QPainterPath clip;
    clip.addRoundedRect(r, m_radius, m_radius);
    p.setClipPath(clip);
    p.fillRect(r, paletteSurfaceAlt());

    if (!m_source.isNull()) {
        const QSize target = size();
        const QString cacheKey = QStringLiteral("%1@%2x%3").arg(m_path).arg(target.width()).arg(target.height());
        QPixmap scaled;
        if (!QPixmapCache::find(cacheKey, &scaled)) {
            scaled = m_source.scaled(target, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            QPixmapCache::insert(cacheKey, scaled);
        }
        const QRect src(0, 0, scaled.width(), scaled.height());
        const QRect dst((width() - scaled.width()) / 2, (height() - scaled.height()) / 2, scaled.width(), scaled.height());
        p.drawPixmap(dst, scaled, src);
    } else {
        QLinearGradient gradient(r.topLeft(), r.bottomRight());
        gradient.setColorAt(0.0, Theme::blend(palettePrimary(), QColor("#FFFFFF"), 0.20));
        gradient.setColorAt(1.0, Theme::blend(palettePrimary(), QColor("#101820"), 0.25));
        p.fillRect(r, gradient);
        p.setPen(QPen(QColor(255, 255, 255, 90), 2));
        p.setBrush(QColor(255, 255, 255, 32));
        p.drawRoundedRect(QRectF(width() * 0.30, height() * 0.28, width() * 0.40, height() * 0.34), 6, 6);
        p.drawRoundedRect(QRectF(width() * 0.18, height() * 0.68, width() * 0.64, height() * 0.12), 4, 4);
    }

    if (!m_overlay.isEmpty()) {
        QLinearGradient shade(0, height() * 0.55, 0, height());
        shade.setColorAt(0.0, QColor(8, 14, 20, 0));
        shade.setColorAt(1.0, QColor(8, 14, 20, 190));
        p.fillRect(QRectF(0, height() * 0.55, width(), height() * 0.45), shade);
        QFont font(QStringLiteral("Source Sans 3"));
        font.setPixelSize(12);
        font.setBold(true);
        p.setFont(font);
        p.setPen(QColor("#FFFFFF"));
        p.drawText(QRectF(8, height() - 24, width() - 16, 18), Qt::AlignLeft | Qt::AlignVCenter, m_overlay);
    }

    if (!m_badge.isEmpty()) {
        QFont font(QStringLiteral("Source Sans 3"));
        font.setPixelSize(9);
        font.setBold(true);
        p.setFont(font);
        const QFontMetrics metrics(font);
        const int textWidth = metrics.horizontalAdvance(m_badge);
        const QRectF badgeRect(8, 8, textWidth + 14, 19);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#DA291C"));
        p.drawRoundedRect(badgeRect, 3, 3);
        p.setPen(QColor("#FFFFFF"));
        p.drawText(badgeRect, Qt::AlignCenter, m_badge);
    }
    p.setClipping(false);
    p.setPen(QPen(paletteBorder(), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(r, m_radius, m_radius);
}

AvatarWidget::AvatarWidget(const QColor &color, const QString &face, int diameter, QWidget *parent)
    : QWidget(parent)
    , m_color(color)
    , m_face(face)
    , m_diameter(diameter)
{
    setFixedSize(diameter, diameter);
}

void AvatarWidget::setIdentity(const QColor &color, const QString &face)
{
    m_color = color;
    m_face = face;
    update();
}

void AvatarWidget::setOnline(bool online)
{
    m_online = online;
    update();
}

void AvatarWidget::setDiameter(int diameter)
{
    m_diameter = diameter;
    setFixedSize(diameter, diameter);
}

QSize AvatarWidget::sizeHint() const
{
    return QSize(m_diameter, m_diameter);
}

void AvatarWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(this);
    paintAvatar(p, QRectF(rect()), m_color, m_face, m_online);
}

PlaceCard::PlaceCard(const Place &place, bool compact, QWidget *parent)
    : QFrame(parent)
    , m_place(place)
{
    setObjectName(QStringLiteral("PlaceCard"));
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);
    setFixedWidth(compact ? 178 : 208);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *thumb = new Thumbnail(place.image, this);
    thumb->setFixedHeight(compact ? 98 : 112);
    thumb->setToolTip(place.title);
    if (place.demo)
        thumb->setBadge(QStringLiteral("DEMO"));
    layout->addWidget(thumb);

    auto *content = new QWidget(this);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(10, 8, 10, 9);
    contentLayout->setSpacing(2);

    auto *title = new QLabel(place.title, content);
    title->setObjectName(QStringLiteral("PlaceTitle"));
    title->setToolTip(place.title);
    title->setMinimumWidth(10);
    contentLayout->addWidget(title);

    auto *creator = new QLabel(QStringLiteral("от %1").arg(place.creator), content);
    creator->setObjectName(QStringLiteral("PlaceMeta"));
    creator->setToolTip(place.creator);
    contentLayout->addWidget(creator);

    auto *stats = new QWidget(content);
    auto *statsLayout = new QHBoxLayout(stats);
    statsLayout->setContentsMargins(0, 3, 0, 0);
    statsLayout->setSpacing(3);

    auto *playIcon = new QLabel(stats);
    playIcon->setPixmap(glyphPixmap(Glyph::Play, paletteMuted(), 10));
    playIcon->setFixedSize(10, 10);
    statsLayout->addWidget(playIcon);

    auto *players = new QLabel(formatCount(place.playing), stats);
    players->setObjectName(QStringLiteral("VoteCount"));
    statsLayout->addWidget(players);
    statsLayout->addStretch(1);

    m_likeButton = new QPushButton(stats);
    m_likeButton->setProperty("variant", QStringLiteral("vote"));
    m_likeButton->setCheckable(true);
    m_likeButton->setCursor(Qt::PointingHandCursor);
    m_likeButton->setIcon(glyphIcon(Glyph::ThumbUp, paletteMuted(), 12));
    m_likeButton->setIconSize(QSize(12, 12));
    m_likeButton->setToolTip(QStringLiteral("Нравится"));
    QFont voteFont(QStringLiteral("Source Sans 3"));
    voteFont.setPixelSize(11);
    m_likeButton->setFont(voteFont);
    statsLayout->addWidget(m_likeButton);

    m_dislikeButton = new QPushButton(stats);
    m_dislikeButton->setProperty("variant", QStringLiteral("vote"));
    m_dislikeButton->setCheckable(true);
    m_dislikeButton->setCursor(Qt::PointingHandCursor);
    m_dislikeButton->setIcon(glyphIcon(Glyph::ThumbDown, paletteMuted(), 12));
    m_dislikeButton->setIconSize(QSize(12, 12));
    m_dislikeButton->setToolTip(QStringLiteral("Не нравится"));
    m_dislikeButton->setFont(voteFont);
    statsLayout->addWidget(m_dislikeButton);

    contentLayout->addWidget(stats);
    layout->addWidget(content);

    connect(m_likeButton, &QPushButton::clicked, this, [this] {
        Store::instance().vote(m_place.id, 1);
    });
    connect(m_dislikeButton, &QPushButton::clicked, this, [this] {
        Store::instance().vote(m_place.id, -1);
    });
    connect(&Store::instance(), &Store::votesChanged, this, [this](const QString &placeId) {
        if (placeId == m_place.id)
            refreshVotes();
    });

    refreshVotes();
}

QString PlaceCard::placeId() const
{
    return m_place.id;
}

void PlaceCard::refreshVotes()
{
    if (!m_likeButton || !m_dislikeButton)
        return;
    Store &store = Store::instance();
    m_likeButton->setText(formatCount(store.likes(m_place.id)));
    m_dislikeButton->setText(formatCount(store.dislikes(m_place.id)));
    m_likeButton->setChecked(store.myVote(m_place.id) > 0);
    m_dislikeButton->setChecked(store.myVote(m_place.id) < 0);
    m_likeButton->setToolTip(QStringLiteral("Нравится · %1").arg(QLocale(QLocale::Russian).toString(store.likes(m_place.id))));
    m_dislikeButton->setToolTip(QStringLiteral("Не нравится · %1").arg(QLocale(QLocale::Russian).toString(store.dislikes(m_place.id))));
}

void PlaceCard::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && rect().contains(event->pos()))
        emit opened(m_place.id);
    QFrame::mouseReleaseEvent(event);
}

CatalogCard::CatalogCard(const CatalogItem &item, QWidget *parent)
    : QFrame(parent)
    , m_item(item)
{
    setObjectName(QStringLiteral("PlaceCard"));
    setFixedWidth(208);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *thumb = new Thumbnail(item.image, this);
    thumb->setFixedHeight(150);
    layout->addWidget(thumb);

    auto *content = new QWidget(this);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(10, 8, 10, 10);
    contentLayout->setSpacing(3);

    auto *name = new QLabel(item.name, content);
    name->setObjectName(QStringLiteral("PlaceTitle"));
    name->setToolTip(item.name);
    contentLayout->addWidget(name);

    auto *creator = new QLabel(QStringLiteral("от %1").arg(item.creator), content);
    creator->setObjectName(QStringLiteral("PlaceMeta"));
    contentLayout->addWidget(creator);

    auto *row = new QWidget(content);
    auto *rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(0, 4, 0, 0);
    rowLayout->setSpacing(6);

    auto *price = new QLabel(formatPrice(item.price), row);
    price->setObjectName(QStringLiteral("Price"));
    rowLayout->addWidget(price);
    rowLayout->addStretch(1);

    auto *buy = new QPushButton(QStringLiteral("Купить"), row);
    buy->setProperty("variant", QStringLiteral("green"));
    buy->setProperty("size", QStringLiteral("small"));
    buy->setCursor(Qt::PointingHandCursor);
    buy->setToolTip(QStringLiteral("Robux пока не поддерживаются"));
    rowLayout->addWidget(buy);
    contentLayout->addWidget(row);

    layout->addWidget(content);

    connect(buy, &QPushButton::clicked, this, [this] {
        emit buyRequested(m_item.id);
    });
}

FriendTile::FriendTile(const Person &person, QWidget *parent)
    : QFrame(parent)
    , m_person(person)
{
    setObjectName(QStringLiteral("FriendTile"));
    setFixedWidth(150);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 12, 10, 10);
    layout->setSpacing(5);
    layout->setAlignment(Qt::AlignHCenter);

    auto *avatar = new AvatarWidget(person.color, person.face, 54, this);
    avatar->setOnline(person.online);
    layout->addWidget(avatar, 0, Qt::AlignHCenter);

    QFontMetrics metrics(font());
    auto *name = new QLabel(this);
    name->setAlignment(Qt::AlignCenter);
    name->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 12px;"));
    name->setText(metrics.elidedText(person.name, Qt::ElideRight, 122));
    name->setToolTip(person.name);
    layout->addWidget(name);

    auto *status = new QLabel(this);
    status->setObjectName(QStringLiteral("Tiny"));
    status->setAlignment(Qt::AlignCenter);
    status->setText(metrics.elidedText(person.status, Qt::ElideRight, 122));
    status->setToolTip(person.status);
    layout->addWidget(status);
}

void FriendTile::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        emit clicked(m_person.id);
    QFrame::mouseReleaseEvent(event);
}

FlowLayout::FlowLayout(QWidget *parent, int margin, int horizontalSpacing, int verticalSpacing)
    : QLayout(parent)
    , m_hSpacing(horizontalSpacing)
    , m_vSpacing(verticalSpacing)
{
    setContentsMargins(margin, margin, margin, margin);
    if (parent) {
        QSizePolicy policy = parent->sizePolicy();
        policy.setHeightForWidth(true);
        parent->setSizePolicy(policy);
    }
}

FlowLayout::~FlowLayout()
{
    while (QLayoutItem *item = takeAt(0))
        delete item;
}

void FlowLayout::addItem(QLayoutItem *item)
{
    m_items.append(item);
}

int FlowLayout::count() const
{
    return m_items.size();
}

QLayoutItem *FlowLayout::itemAt(int index) const
{
    return m_items.value(index);
}

QLayoutItem *FlowLayout::takeAt(int index)
{
    if (index >= 0 && index < m_items.size())
        return m_items.takeAt(index);
    return nullptr;
}

Qt::Orientations FlowLayout::expandingDirections() const
{
    return {};
}

bool FlowLayout::hasHeightForWidth() const
{
    return true;
}

int FlowLayout::heightForWidth(int width) const
{
    return doLayout(QRect(0, 0, width, 0), true);
}

void FlowLayout::setGeometry(const QRect &rect)
{
    QLayout::setGeometry(rect);
    doLayout(rect, false);
}

QSize FlowLayout::sizeHint() const
{
    return minimumSize();
}

QSize FlowLayout::minimumSize() const
{
    QSize size;
    for (const QLayoutItem *item : m_items)
        size = size.expandedTo(item->minimumSize());
    const QMargins margins = contentsMargins();
    size += QSize(margins.left() + margins.right(), margins.top() + margins.bottom());
    return size;
}

int FlowLayout::doLayout(const QRect &rect, bool testOnly) const
{
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
    getContentsMargins(&left, &top, &right, &bottom);
    const QRect effectiveRect = rect.adjusted(left, top, -right, -bottom);
    int x = effectiveRect.x();
    int y = effectiveRect.y();
    int lineHeight = 0;

    for (QLayoutItem *item : m_items) {
        const QWidget *widget = item->widget();
        int spaceX = horizontalSpacing();
        if (spaceX == -1 && widget)
            spaceX = widget->style()->layoutSpacing(QSizePolicy::PushButton, QSizePolicy::PushButton, Qt::Horizontal);
        int spaceY = verticalSpacing();
        if (spaceY == -1 && widget)
            spaceY = widget->style()->layoutSpacing(QSizePolicy::PushButton, QSizePolicy::PushButton, Qt::Vertical);

        int nextX = x + item->sizeHint().width() + spaceX;
        if (nextX - spaceX > effectiveRect.right() && lineHeight > 0) {
            x = effectiveRect.x();
            y = y + lineHeight + spaceY;
            nextX = x + item->sizeHint().width() + spaceX;
            lineHeight = 0;
        }

        if (!testOnly)
            item->setGeometry(QRect(QPoint(x, y), item->sizeHint()));

        x = nextX;
        lineHeight = qMax(lineHeight, item->sizeHint().height());
    }
    return y + lineHeight - rect.y() + bottom;
}

int FlowLayout::horizontalSpacing() const
{
    if (m_hSpacing >= 0)
        return m_hSpacing;
    return smartSpacing(QStyle::PM_LayoutHorizontalSpacing);
}

int FlowLayout::verticalSpacing() const
{
    if (m_vSpacing >= 0)
        return m_vSpacing;
    return smartSpacing(QStyle::PM_LayoutVerticalSpacing);
}

int FlowLayout::smartSpacing(QStyle::PixelMetric metric) const
{
    QObject *parentObject = parent();
    if (!parentObject)
        return -1;
    if (parentObject->isWidgetType()) {
        auto *widget = static_cast<QWidget *>(parentObject);
        return widget->style()->pixelMetric(metric, nullptr, widget);
    }
    return static_cast<QLayout *>(parentObject)->spacing();
}

PageBase::PageBase(QWidget *parent)
    : QScrollArea(parent)
{
    setWidgetResizable(true);
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    auto *canvas = new QWidget;
    canvas->setObjectName(QStringLiteral("PageCanvas"));
    auto *outer = new QHBoxLayout(canvas);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    outer->addStretch(1);
    m_center = new QWidget(canvas);
    m_center->setMaximumWidth(1180);
    m_center->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_body = new QVBoxLayout(m_center);
    m_body->setContentsMargins(26, 24, 26, 24);
    m_body->setSpacing(16);
    outer->addWidget(m_center, 1);
    outer->addStretch(1);

    setWidget(canvas);
}

void PageBase::refreshPage()
{
    rebuild();
}

void PageBase::scheduleRefresh()
{
    QTimer::singleShot(0, this, [this] {
        refreshPage();
    });
}

void PageBase::setMaxContentWidth(int width)
{
    m_center->setMaximumWidth(width);
}

QVBoxLayout *PageBase::body() const
{
    return m_body;
}

QWidget *PageBase::bodyWidget() const
{
    return m_center;
}

void PageBase::rebuild()
{
}

NavBar::NavBar(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("NavBar"));
    setFixedHeight(54);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(14, 0, 14, 0);
    layout->setSpacing(6);

    auto *home = new QPushButton(this);
    home->setObjectName(QStringLiteral("IconButton"));
    home->setProperty("nav", true);
    home->setCursor(Qt::PointingHandCursor);
    home->setToolTip(QStringLiteral("На главную"));
    home->setFixedSize(36, 36);
    home->setIcon(QIcon(logoMark(28)));
    home->setIconSize(QSize(28, 28));
    layout->addWidget(home);
    connect(home, &QPushButton::clicked, this, &NavBar::homeClicked);

    auto *brand = new QLabel(QStringLiteral("BLOXBACK"), this);
    brand->setObjectName(QStringLiteral("Brand"));
    layout->addWidget(brand);

    m_versionLabel = new QLabel(Store::versionLabel(), this);
    m_versionLabel->setObjectName(QStringLiteral("VersionBadge"));
    m_versionLabel->setToolTip(QStringLiteral("Ранняя сборка клиента"));
    layout->addWidget(m_versionLabel);
    layout->addSpacing(6);

    const QVector<QPair<QString, QString>> links = {
        {QStringLiteral("games"), QStringLiteral("Games")},
        {QStringLiteral("catalog"), QStringLiteral("Catalog")},
        {QStringLiteral("develop"), QStringLiteral("Develop")},
        {QStringLiteral("robux"), QStringLiteral("ROBUX")}
    };
    for (const auto &entry : links) {
        auto *button = new QPushButton(entry.second, this);
        button->setObjectName(QStringLiteral("NavLink"));
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        if (entry.first == QStringLiteral("robux"))
            button->setStyleSheet(QStringLiteral("color: #FFB3AC;"));
        layout->addWidget(button);
        m_links.insert(entry.first, button);
        connect(button, &QPushButton::clicked, this, [this, route = entry.first] {
            emit sectionClicked(route);
        });
    }

    layout->addStretch(1);

    m_search = new QLineEdit(this);
    m_search->setObjectName(QStringLiteral("Search"));
    m_search->setPlaceholderText(QStringLiteral("Поиск плейсов и друзей"));
    m_search->setClearButtonEnabled(true);
    m_search->setFixedWidth(210);
    m_search->setMinimumHeight(30);
    m_search->addAction(glyphIcon(Glyph::Search, paletteMuted(), 16), QLineEdit::LeadingPosition);
    layout->addWidget(m_search);

    m_searchTimer = new QTimer(this);
    m_searchTimer->setSingleShot(true);
    m_searchTimer->setInterval(280);
    connect(m_searchTimer, &QTimer::timeout, this, [this] {
        emit searchChanged(m_search->text());
    });
    connect(m_search, &QLineEdit::textChanged, this, [this] {
        m_searchTimer->start();
    });
    connect(m_search, &QLineEdit::returnPressed, this, [this] {
        m_searchTimer->stop();
        emit searchChanged(m_search->text());
    });
    layout->addSpacing(4);

    auto *friends = new QPushButton(this);
    friends->setObjectName(QStringLiteral("IconButton"));
    friends->setProperty("nav", true);
    friends->setCursor(Qt::PointingHandCursor);
    friends->setToolTip(QStringLiteral("Друзья"));
    friends->setIcon(glyphIcon(Glyph::Friends, Theme::palette().navText, 20));
    friends->setIconSize(QSize(20, 20));
    friends->setFixedSize(32, 32);
    layout->addWidget(friends);
    connect(friends, &QPushButton::clicked, this, &NavBar::friendsClicked);

    m_bellButton = new QPushButton(this);
    m_bellButton->setObjectName(QStringLiteral("IconButton"));
    m_bellButton->setProperty("nav", true);
    m_bellButton->setCursor(Qt::PointingHandCursor);
    m_bellButton->setToolTip(QStringLiteral("Уведомления"));
    m_bellButton->setIcon(glyphIcon(Glyph::Bell, Theme::palette().navText, 20));
    m_bellButton->setIconSize(QSize(20, 20));
    m_bellButton->setFixedSize(32, 32);
    layout->addWidget(m_bellButton);
    connect(m_bellButton, &QPushButton::clicked, this, &NavBar::notificationsClicked);

    m_userButton = new QPushButton(this);
    m_userButton->setObjectName(QStringLiteral("NavUser"));
    m_userButton->setCursor(Qt::PointingHandCursor);
    m_userButton->setIconSize(QSize(26, 26));
    m_userButton->setMinimumHeight(38);
    layout->addWidget(m_userButton);
    connect(m_userButton, &QPushButton::clicked, this, &NavBar::profileClicked);

    auto *robux = new QPushButton(QStringLiteral("R$ 0"), this);
    robux->setObjectName(QStringLiteral("NavRobux"));
    robux->setCursor(Qt::PointingHandCursor);
    robux->setToolTip(QStringLiteral("Robux пока не поддерживаются"));
    layout->addWidget(robux);
    connect(robux, &QPushButton::clicked, this, &NavBar::robuxClicked);

    auto *settings = new QPushButton(this);
    settings->setObjectName(QStringLiteral("IconButton"));
    settings->setProperty("nav", true);
    settings->setCursor(Qt::PointingHandCursor);
    settings->setToolTip(QStringLiteral("Настройки"));
    settings->setIcon(glyphIcon(Glyph::Gear, Theme::palette().navText, 20));
    settings->setIconSize(QSize(20, 20));
    settings->setFixedSize(32, 32);
    layout->addWidget(settings);
    connect(settings, &QPushButton::clicked, this, &NavBar::settingsClicked);
}

void NavBar::setProfile(const QString &name, const QColor &color, const QString &face)
{
    if (!m_userButton)
        return;
    m_userButton->setIcon(QIcon(avatarPixmap(color, face, 26)));
    QString shortName = name;
    if (shortName.size() > 16)
        shortName = shortName.left(14) + QStringLiteral("…");
    m_userButton->setText(QStringLiteral(" %1").arg(shortName));
    m_userButton->setToolTip(QStringLiteral("Профиль: %1").arg(name));
}

void NavBar::setActive(const QString &route)
{
    for (auto it = m_links.constBegin(); it != m_links.constEnd(); ++it)
        it.value()->setChecked(it.key() == route);
}

void NavBar::setUnread(bool unread)
{
    if (!m_bellButton)
        return;
    QLabel *dot = m_bellButton->findChild<QLabel *>(QStringLiteral("UnreadDot"));
    if (unread) {
        if (!dot) {
            dot = new QLabel(m_bellButton);
            dot->setObjectName(QStringLiteral("UnreadDot"));
            dot->setFixedSize(8, 8);
            dot->setStyleSheet(QStringLiteral("background: #D9534F; border-radius: 4px;"));
            dot->move(20, 4);
            dot->show();
            dot->raise();
        }
    } else if (dot) {
        dot->hide();
    }
}

void NavBar::focusSearch()
{
    if (m_search) {
        m_search->setFocus();
        m_search->selectAll();
    }
}

void NavBar::resizeEvent(QResizeEvent *event)
{
    QFrame::resizeEvent(event);
    if (m_versionLabel)
        m_versionLabel->setVisible(width() >= 1240);
}

QFrame *makeCard(QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName(QStringLiteral("Card"));
    return card;
}

QWidget *makeSectionHeader(const QString &title, const QString &actionText, QWidget *parent,
                           const std::function<void()> &onClick)
{
    auto *widget = new QWidget(parent);
    auto *layout = new QHBoxLayout(widget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto *label = new QLabel(title, widget);
    label->setObjectName(QStringLiteral("SectionTitle"));
    layout->addWidget(label);
    layout->addStretch(1);

    if (!actionText.isEmpty()) {
        auto *action = makeLink(actionText, widget);
        layout->addWidget(action);
        if (onClick)
            QObject::connect(action, &QPushButton::clicked, widget, onClick);
    }
    return widget;
}

QWidget *makePageHeader(const QString &title, const QString &subtitle, QWidget *parent)
{
    auto *widget = new QWidget(parent);
    auto *layout = new QVBoxLayout(widget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(3);

    auto *heading = new QLabel(title, widget);
    heading->setObjectName(QStringLiteral("H1"));
    layout->addWidget(heading);

    if (!subtitle.isEmpty()) {
        auto *sub = new QLabel(subtitle, widget);
        sub->setObjectName(QStringLiteral("Muted"));
        sub->setWordWrap(true);
        layout->addWidget(sub);
    }
    return widget;
}

QWidget *makeFooter(QWidget *parent)
{
    auto *footer = new QFrame(parent);
    footer->setObjectName(QStringLiteral("Footer"));
    auto *layout = new QHBoxLayout(footer);
    layout->setContentsMargins(0, 12, 0, 0);
    layout->setSpacing(10);

    auto *version = new QLabel(QStringLiteral("BloxBack · %1 · v1.0.0").arg(Store::versionLabel()), footer);
    version->setObjectName(QStringLiteral("Small"));
    layout->addWidget(version);
    layout->addStretch(1);

    auto *github = makeLink(QStringLiteral("GitHub"), footer);
    github->setIcon(glyphIcon(Glyph::External, paletteMuted(), 13));
    github->setIconSize(QSize(13, 13));
    github->setToolTip(QStringLiteral("https://github.com/BloxBackClient"));
    QObject::connect(github, &QPushButton::clicked, footer, [] {
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://github.com/BloxBackClient")));
    });
    layout->addWidget(github);

    auto *discord = makeLink(QStringLiteral("Discord"), footer);
    discord->setIcon(glyphIcon(Glyph::External, paletteMuted(), 13));
    discord->setIconSize(QSize(13, 13));
    discord->setToolTip(QStringLiteral("https://discord.gg/v8KVnBwMy"));
    QObject::connect(discord, &QPushButton::clicked, footer, [] {
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://discord.gg/v8KVnBwMy")));
    });
    layout->addWidget(discord);

    return footer;
}

QWidget *makeDivider(QWidget *parent)
{
    auto *line = new QFrame(parent);
    line->setFrameShape(QFrame::NoFrame);
    line->setFixedHeight(1);
    line->setStyleSheet(QStringLiteral("background: %1;").arg(paletteBorder().name()));
    return line;
}

QPushButton *makeButton(const QString &text, const QString &variant, QWidget *parent)
{
    auto *button = new QPushButton(text, parent);
    if (!variant.isEmpty())
        button->setProperty("variant", variant);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QPushButton *makeLink(const QString &text, QWidget *parent)
{
    auto *button = new QPushButton(text, parent);
    button->setProperty("variant", QStringLiteral("link"));
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QLabel *makeLabel(const QString &text, const QString &objectName, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    if (!objectName.isEmpty())
        label->setObjectName(objectName);
    return label;
}

void clearLayout(QLayout *layout)
{
    if (!layout)
        return;
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *widget = item->widget()) {
            widget->hide();
            widget->deleteLater();
        }
        if (QLayout *child = item->layout())
            clearLayout(child);
        delete item;
    }
}
