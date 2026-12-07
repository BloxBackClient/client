#include "Dialogs.h"
#include "I18n.h"
#include "Store.h"
#include "Theme.h"
#include "Widgets.h"

#include <QDialog>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QPushButton>
#include <QRadialGradient>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>

namespace
{
QPushButton *dialogButton(const QString &text, const QString &variant, QWidget *parent)
{
    auto *button = new QPushButton(text, parent);
    if (!variant.isEmpty())
        button->setProperty("variant", variant);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QDialog *makeDialog(QWidget *parent, const QString &title, const QSize &size)
{
    auto *dialog = new QDialog(parent);
    dialog->setWindowTitle(title);
    dialog->setWindowIcon(QIcon(QStringLiteral(":/assets/images/logo.png")));
    dialog->setModal(true);
    dialog->setMinimumWidth(size.width());
    if (size.height() > 0)
        dialog->resize(size);
    return dialog;
}

QLabel *iconLabel(QWidget *parent, Glyph glyph, const QColor &color, int size)
{
    auto *label = new QLabel(parent);
    label->setPixmap(glyphPixmap(glyph, color, size));
    label->setFixedSize(size, size);
    return label;
}

class DemoScene : public QWidget
{
public:
    explicit DemoScene(const Place &place, QWidget *parent = nullptr)
        : QWidget(parent)
        , m_place(place)
    {
        setMinimumHeight(360);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

    void advance()
    {
        ++m_tick;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const QRectF r = rect();

        QLinearGradient sky(r.topLeft(), r.bottomLeft());
        sky.setColorAt(0.0, QColor("#6FC3EF"));
        sky.setColorAt(0.65, QColor("#BDE8FA"));
        sky.setColorAt(1.0, QColor("#E9F7FD"));
        p.fillRect(r, sky);

        QRadialGradient glow(QPointF(r.width() * 0.82, r.height() * 0.18), 90);
        glow.setColorAt(0.0, QColor(255, 250, 210, 220));
        glow.setColorAt(1.0, QColor(255, 250, 210, 0));
        p.fillRect(r, glow);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#FFF6C8"));
        p.drawEllipse(QPointF(r.width() * 0.82, r.height() * 0.18), 30, 30);

        p.setBrush(QColor(255, 255, 255, 215));
        for (int i = 0; i < 4; ++i) {
            const qreal baseX = std::fmod(m_tick * 0.35 + i * 260.0, r.width() + 220.0) - 110.0;
            const qreal baseY = r.height() * (0.10 + 0.06 * i);
            const qreal scale = 0.7 + i * 0.18;
            p.drawEllipse(QPointF(baseX, baseY), 34 * scale, 15 * scale);
            p.drawEllipse(QPointF(baseX + 24 * scale, baseY - 9 * scale), 24 * scale, 16 * scale);
            p.drawEllipse(QPointF(baseX - 26 * scale, baseY + 2 * scale), 22 * scale, 12 * scale);
        }

        QPainterPath hills;
        hills.moveTo(0, r.height() * 0.66);
        hills.cubicTo(r.width() * 0.18, r.height() * 0.50, r.width() * 0.34, r.height() * 0.70,
                      r.width() * 0.52, r.height() * 0.62);
        hills.cubicTo(r.width() * 0.70, r.height() * 0.53, r.width() * 0.85, r.height() * 0.68,
                      r.width(), r.height() * 0.58);
        hills.lineTo(r.width(), r.height());
        hills.lineTo(0, r.height());
        hills.closeSubpath();
        p.fillPath(hills, QColor("#78B96A"));

        p.fillRect(QRectF(0, r.height() * 0.70, r.width(), r.height() * 0.30), QColor("#67B65A"));
        p.fillRect(QRectF(0, r.height() * 0.70, r.width(), 8), QColor("#8ED07B"));

        QPainterPath path;
        path.moveTo(r.width() * 0.47, r.height());
        path.lineTo(r.width() * 0.54, r.height());
        path.lineTo(r.width() * 0.53, r.height() * 0.70);
        path.lineTo(r.width() * 0.49, r.height() * 0.70);
        path.closeSubpath();
        p.fillPath(path, QColor("#D8C79A"));

        auto drawCube = [&p](qreal x, qreal y, qreal w, qreal h, const QColor &front) {
            const qreal d = w * 0.28;
            p.setPen(Qt::NoPen);
            p.setBrush(front.darker(112));
            QPolygonF top;
            top << QPointF(x, y) << QPointF(x + d, y - d * 0.55) << QPointF(x + w + d, y - d * 0.55)
                << QPointF(x + w, y);
            p.drawPolygon(top);
            p.setBrush(front.darker(124));
            QPolygonF side;
            side << QPointF(x + w, y) << QPointF(x + w + d, y - d * 0.55)
                 << QPointF(x + w + d, y + h - d * 0.55) << QPointF(x + w, y + h);
            p.drawPolygon(side);
            p.setBrush(front);
            p.drawRect(QRectF(x, y, w, h));
            p.setBrush(front.lighter(112));
            p.drawRect(QRectF(x + w * 0.12, y + h * 0.12, w * 0.28, h * 0.24));
        };

        drawCube(r.width() * 0.10, r.height() * 0.62, 72, 54, QColor("#D96C4F"));
        drawCube(r.width() * 0.20, r.height() * 0.72, 54, 40, QColor("#E2A03F"));
        drawCube(r.width() * 0.78, r.height() * 0.63, 86, 62, QColor("#4C9A8E"));
        drawCube(r.width() * 0.70, r.height() * 0.75, 44, 34, QColor("#5B87B8"));
        drawCube(r.width() * 0.36, r.height() * 0.67, 40, 30, QColor("#B5763C"));

        const qreal bob = std::sin(m_tick * 0.10) * 2.0;
        const qreal cx = r.width() * 0.52;
        const qreal cy = r.height() * 0.78 + bob;
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#2B3F52"));
        p.drawRoundedRect(QRectF(cx - 13, cy - 28, 26, 32), 5, 5);
        p.setBrush(QColor("#E8B48E"));
        p.drawRoundedRect(QRectF(cx - 12, cy - 48, 24, 24), 5, 5);
        p.setBrush(QColor("#1F2C39"));
        p.drawEllipse(QPointF(cx - 4, cy - 39), 1.7, 1.7);
        p.drawEllipse(QPointF(cx + 4, cy - 39), 1.7, 1.7);
        p.setPen(QPen(QColor("#1F2C39"), 1.4));
        p.drawArc(QRectF(cx - 5, cy - 37, 10, 7), 200 * 16, 140 * 16);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#2B3F52"));
        p.drawRoundedRect(QRectF(cx - 11, cy + 4, 9, 14), 2, 2);
        p.drawRoundedRect(QRectF(cx + 2, cy + 4, 9, 14), 2, 2);
        p.setBrush(QColor("#DA291C"));
        p.drawRect(QRectF(cx - 13, cy - 30, 26, 5));

        const qreal fx = r.width() * 0.66;
        const qreal fy = r.height() * 0.60;
        p.setPen(QPen(QColor("#6B4F35"), 4, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(fx, fy), QPointF(fx, fy + 92));
        QPainterPath flag;
        flag.moveTo(fx + 1, fy + 2);
        flag.lineTo(fx + 62, fy + 16);
        flag.lineTo(fx + 1, fy + 34);
        flag.closeSubpath();
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#DA291C"));
        p.drawPath(flag);
        QFont flagFont(QStringLiteral("Source Sans 3"));
        flagFont.setBold(true);
        flagFont.setPixelSize(16);
        p.setFont(flagFont);
        p.setPen(QColor("#FFFFFF"));
        p.drawText(QRectF(fx + 17, fy + 10, 24, 18), Qt::AlignCenter, QStringLiteral("B"));

        p.setPen(Qt::NoPen);
        p.setBrush(QColor(15, 26, 36, 120));
        p.drawRoundedRect(QRectF(16, r.height() - 72, 330, 52), 5, 5);
        QFont small(QStringLiteral("Source Sans 3"));
        small.setBold(true);
        small.setPixelSize(12);
        p.setFont(small);
        p.setPen(QColor("#FFB3AC"));
        p.drawText(QRectF(28, r.height() - 66, 300, 18), Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("DEMO SCENE · PRERELEASE"));
        small.setBold(false);
        small.setPixelSize(15);
        p.setFont(small);
        p.setPen(QColor("#FFFFFF"));
        p.drawText(QRectF(28, r.height() - 48, 300, 22), Qt::AlignLeft | Qt::AlignVCenter, m_place.title);
    }

private:
    Place m_place;
    int m_tick = 0;
};
} // namespace

namespace Dialogs
{
void message(QWidget *parent, const QString &title, const QString &text, const QString &okText)
{
    QDialog *dialog = makeDialog(parent, QStringLiteral("BloxBack"), QSize(460, 0));
    auto *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(24, 22, 24, 20);
    layout->setSpacing(12);

    auto *icon = iconLabel(dialog, Glyph::Info, Theme::palette().primary, 36);
    layout->addWidget(icon);

    auto *heading = new QLabel(title, dialog);
    heading->setObjectName(QStringLiteral("H2"));
    heading->setWordWrap(true);
    layout->addWidget(heading);

    auto *body = new QLabel(text, dialog);
    body->setWordWrap(true);
    body->setTextFormat(Qt::PlainText);
    body->setTextInteractionFlags(Qt::TextSelectableByMouse);
    body->setObjectName(QStringLiteral("Muted"));
    layout->addWidget(body);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch(1);
    auto *ok = dialogButton(okText, QStringLiteral("primary"), dialog);
    buttons->addWidget(ok);
    layout->addLayout(buttons);
    QObject::connect(ok, &QPushButton::clicked, dialog, &QDialog::accept);

    dialog->exec();
    delete dialog;
}

bool confirm(QWidget *parent, const QString &title, const QString &text, const QString &okText,
             const QString &cancelText)
{
    QDialog *dialog = makeDialog(parent, QStringLiteral("BloxBack"), QSize(480, 0));
    auto *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(24, 22, 24, 20);
    layout->setSpacing(12);

    auto *heading = new QLabel(title, dialog);
    heading->setObjectName(QStringLiteral("H2"));
    heading->setWordWrap(true);
    layout->addWidget(heading);

    auto *body = new QLabel(text, dialog);
    body->setWordWrap(true);
    body->setTextFormat(Qt::PlainText);
    body->setObjectName(QStringLiteral("Muted"));
    layout->addWidget(body);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch(1);
    auto *cancel = dialogButton(cancelText, QStringLiteral("ghost"), dialog);
    auto *ok = dialogButton(okText, QStringLiteral("danger"), dialog);
    buttons->addWidget(cancel);
    buttons->addWidget(ok);
    layout->addLayout(buttons);

    QObject::connect(cancel, &QPushButton::clicked, dialog, &QDialog::reject);
    QObject::connect(ok, &QPushButton::clicked, dialog, &QDialog::accept);
    const bool accepted = dialog->exec() == QDialog::Accepted;
    delete dialog;
    return accepted;
}

void robux(QWidget *parent)
{
    QDialog *dialog = makeDialog(parent, QStringLiteral("Robux"), QSize(480, 0));
    auto *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(28, 26, 28, 22);
    layout->setSpacing(10);
    layout->setAlignment(Qt::AlignHCenter);

    auto *icon = iconLabel(dialog, Glyph::Coin, Theme::palette().accent, 58);
    layout->addWidget(icon, 0, Qt::AlignHCenter);

    auto *title = new QLabel(L(QStringLiteral("УПС!")), dialog);
    title->setObjectName(QStringLiteral("UpsTitle"));
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    auto *body = new QLabel(L(QStringLiteral("Данная валюта пока что не поддерживается...")), dialog);
    body->setAlignment(Qt::AlignCenter);
    body->setWordWrap(true);
    body->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: bold;"));
    layout->addWidget(body);

    auto *hint = new QLabel(L(QStringLiteral("Robux появятся в следующих сборках BloxBack. Пока что каталог и плейсы работают в демо-режиме.")), dialog);
    hint->setObjectName(QStringLiteral("Muted"));
    hint->setWordWrap(true);
    hint->setAlignment(Qt::AlignCenter);
    layout->addWidget(hint);

    auto *ok = dialogButton(L(QStringLiteral("Вернуться")), QStringLiteral("primary"), dialog);
    ok->setMinimumWidth(160);
    layout->addWidget(ok, 0, Qt::AlignHCenter);
    QObject::connect(ok, &QPushButton::clicked, dialog, &QDialog::accept);
    dialog->exec();
    delete dialog;
}

bool demoIntro(QWidget *parent)
{
    QDialog *dialog = makeDialog(parent, L(QStringLiteral("Демо-плейс")), QSize(540, 0));
    auto *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(24, 22, 24, 20);
    layout->setSpacing(12);

    auto *thumb = new Thumbnail(QStringLiteral(":/assets/images/place-demo-hero.jpg"), dialog);
    thumb->setFixedHeight(220);
    thumb->setBadge(QStringLiteral("DEMO"));
    layout->addWidget(thumb);

    auto *title = new QLabel(L(QStringLiteral("Добро пожаловать в демо-плейс")), dialog);
    title->setObjectName(QStringLiteral("H2"));
    layout->addWidget(title);

    auto *body = new QLabel(L(QStringLiteral("BloxBack Demo Island — витрина клиента. Он уже добавлен в «Недавно играли» и отмечен значком DEMO. Внутри можно посмотреть демо-сцену, оценить плейс и понять, как будет выглядеть запуск игры.")), dialog);
    body->setWordWrap(true);
    body->setObjectName(QStringLiteral("Muted"));
    layout->addWidget(body);

    auto *note = new QLabel(L(QStringLiteral("• Игровой движок пока не подключён.\n• Лайки, избранное и настройки сохраняются локально.\n• Все плейсы и предметы каталога — демонстрационные.")), dialog);
    note->setWordWrap(true);
    note->setStyleSheet(QStringLiteral("color: %1; font-size: 13px;").arg(Theme::palette().muted.name()));
    layout->addWidget(note);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch(1);
    auto *later = dialogButton(L(QStringLiteral("Позже")), QStringLiteral("ghost"), dialog);
    auto *open = dialogButton(L(QStringLiteral("Открыть демо")), QStringLiteral("green"), dialog);
    buttons->addWidget(later);
    buttons->addWidget(open);
    layout->addLayout(buttons);

    QObject::connect(later, &QPushButton::clicked, dialog, &QDialog::reject);
    QObject::connect(open, &QPushButton::clicked, dialog, &QDialog::accept);
    const bool accepted = dialog->exec() == QDialog::Accepted;
    delete dialog;
    return accepted;
}

void demoGame(QWidget *parent, const Place &place)
{
    QDialog *dialog = makeDialog(parent, QStringLiteral("BloxBack Demo"), QSize(980, 660));
    dialog->setMinimumSize(760, 520);
    auto *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *top = new QFrame(dialog);
    top->setStyleSheet(QStringLiteral("background: #22313F; border: none;"));
    top->setFixedHeight(46);
    auto *topLayout = new QHBoxLayout(top);
    topLayout->setContentsMargins(14, 0, 10, 0);
    topLayout->setSpacing(8);

    auto *logo = new QLabel(top);
    logo->setPixmap(glyphPixmap(Glyph::Play, QColor("#FFFFFF"), 16));
    logo->setFixedSize(16, 16);
    topLayout->addWidget(logo);

    auto *title = new QLabel(place.title, top);
    title->setStyleSheet(QStringLiteral("color: #FFFFFF; font-weight: bold; font-size: 14px;"));
    topLayout->addWidget(title);

    auto *badge = new QLabel(QStringLiteral("DEMO"), top);
    badge->setStyleSheet(QStringLiteral("background: #DA291C; color: #FFFFFF; border-radius: 3px; padding: 2px 7px; font-size: 10px; font-weight: bold;"));
    topLayout->addWidget(badge);
    topLayout->addStretch(1);

    auto *close = new QPushButton(top);
    close->setObjectName(QStringLiteral("IconButton"));
    close->setStyleSheet(QStringLiteral("QPushButton { background: transparent; border: none; } QPushButton:hover { background: #33475A; }"));
    close->setCursor(Qt::PointingHandCursor);
    close->setIcon(glyphIcon(Glyph::Close, QColor("#FFFFFF"), 18));
    close->setIconSize(QSize(18, 18));
    close->setFixedSize(30, 30);
    topLayout->addWidget(close);
    layout->addWidget(top);

    auto *scene = new DemoScene(place, dialog);
    layout->addWidget(scene, 1);

    auto *bottom = new QFrame(dialog);
    bottom->setStyleSheet(QStringLiteral("background: #F2F5F8; border: none; border-top: 1px solid #CBD5DE;"));
    bottom->setFixedHeight(54);
    auto *bottomLayout = new QHBoxLayout(bottom);
    bottomLayout->setContentsMargins(16, 0, 12, 0);
    bottomLayout->setSpacing(10);
    auto *note = new QLabel(L(QStringLiteral("Игровой движок ещё не подключён. Это визуальная демо-сцена BloxBack · %1")).arg(Store::versionLabel()), bottom);
    note->setStyleSheet(QStringLiteral("color: #4A5A68; font-size: 12px;"));
    bottomLayout->addWidget(note);
    bottomLayout->addStretch(1);
    auto *exit = new QPushButton(L(QStringLiteral("Выйти из демо")), bottom);
    exit->setProperty("variant", QStringLiteral("ghost"));
    exit->setStyleSheet(QStringLiteral("QPushButton { background: #FFFFFF; color: #22313F; border: 1px solid #B9C5D1; border-radius: 3px; padding: 6px 12px; } QPushButton:hover { background: #E8EDF2; }"));
    exit->setCursor(Qt::PointingHandCursor);
    bottomLayout->addWidget(exit);
    layout->addWidget(bottom);

    auto *timer = new QTimer(scene);
    QObject::connect(timer, &QTimer::timeout, scene, [scene] {
        scene->advance();
    });
    timer->start(60);

    QObject::connect(close, &QPushButton::clicked, dialog, &QDialog::accept);
    QObject::connect(exit, &QPushButton::clicked, dialog, &QDialog::accept);

    dialog->exec();
    delete dialog;
}

void about(QWidget *parent)
{
    message(parent, L(QStringLiteral("О BloxBack")),
            L(QStringLiteral("BloxBack — независимый клиент для общения, поиска плейсов и демонстрации интерфейса в стиле классических социальных игр.\n\nВерсия: %1\nСборка: %2\nЛицензия: GPL-3.0\n\nBloxBack не связан с Roblox Corporation. Все изображения, логотип и демонстрационные плейсы созданы для этого проекта."))
                .arg(Store::version(), Store::versionLabel()));
}

void platforms(QWidget *parent)
{
    message(parent, L(QStringLiteral("Платформы")),
            L(QStringLiteral("Windows 10/11 — портативная сборка x64.\n\nLinux — .deb для Linux Mint / Ubuntu и AppImage для CachyOS, Arch и других дистрибутивов.\n\nКлиент собран на C++/Qt без WebView. Текущая сборка: %1."))
                .arg(Store::versionLabel()));
}

void person(QWidget *parent, const Person &person)
{
    QDialog *dialog = makeDialog(parent, person.name, QSize(420, 0));
    auto *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(24, 22, 24, 20);
    layout->setSpacing(12);

    auto *top = new QHBoxLayout;
    auto *avatar = new AvatarWidget(person.color, person.face, 64, dialog);
    avatar->setOnline(person.online);
    top->addWidget(avatar);
    auto *texts = new QVBoxLayout;
    texts->setSpacing(2);
    auto *name = new QLabel(person.name, dialog);
    name->setObjectName(QStringLiteral("H2"));
    texts->addWidget(name);
    auto *status = new QLabel(L(person.status), dialog);
    status->setObjectName(QStringLiteral("Muted"));
    status->setWordWrap(true);
    texts->addWidget(status);
    top->addLayout(texts, 1);
    layout->addLayout(top);

    auto *meta = new QLabel(L(QStringLiteral("Профиль в BloxBack · демонстрационные данные")), dialog);
    meta->setObjectName(QStringLiteral("Small"));
    layout->addWidget(meta);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch(1);
    auto *close = dialogButton(L(QStringLiteral("Закрыть")), QStringLiteral("ghost"), dialog);
    buttons->addWidget(close);
    QObject::connect(close, &QPushButton::clicked, dialog, &QDialog::accept);

    if (person.kind == QStringLiteral("friend")) {
        auto *remove = dialogButton(L(QStringLiteral("Удалить из друзей")), QStringLiteral("danger"), dialog);
        buttons->addWidget(remove);
        QObject::connect(remove, &QPushButton::clicked, dialog, [dialog, person] {
            Store::instance().removeFriend(person.id);
            dialog->accept();
        });
    } else if (person.kind == QStringLiteral("request")) {
        auto *decline = dialogButton(L(QStringLiteral("Отклонить")), QStringLiteral("ghost"), dialog);
        auto *accept = dialogButton(L(QStringLiteral("Принять")), QStringLiteral("green"), dialog);
        buttons->addWidget(decline);
        buttons->addWidget(accept);
        QObject::connect(decline, &QPushButton::clicked, dialog, [dialog, person] {
            Store::instance().declineRequest(person.id);
            dialog->accept();
        });
        QObject::connect(accept, &QPushButton::clicked, dialog, [dialog, person] {
            Store::instance().acceptRequest(person.id);
            dialog->accept();
        });
    } else if (person.kind == QStringLiteral("suggested")) {
        auto *add = dialogButton(L(QStringLiteral("Добавить в друзья")), QStringLiteral("primary"), dialog);
        buttons->addWidget(add);
        QObject::connect(add, &QPushButton::clicked, dialog, [dialog, person] {
            Store::instance().addFriend(person.id);
            dialog->accept();
        });
    }
    layout->addLayout(buttons);

    dialog->exec();
    delete dialog;
}
} // namespace Dialogs
