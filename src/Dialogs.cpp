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

    auto *body = new QLabel(L(QStringLiteral("BloxBack Demo Island — витрина клиента. Он уже добавлен в «Недавно играли» и отмечен значком DEMO. Внутри можно погулять по острову, пройтись по красному мосту и посмотреть, как работает встроенный движок.")), dialog);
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
