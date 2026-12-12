#include "AuthWindow.h"

#include "Store.h"

#include <QFrame>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

AuthWindow::AuthWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("BloxBack — вход"));
    setWindowIcon(QIcon(QStringLiteral(":/assets/images/logo.png")));
    setMinimumSize(560, 440);
    resize(720, 480);
    setObjectName(QStringLiteral("AuthRoot"));
    setStyleSheet(QStringLiteral(
        "QWidget#AuthRoot { background: #1B2A38; font-family: 'Source Sans 3'; }"
        "QFrame#Card { background: #FFFFFF; border-radius: 6px; }"
        "QFrame#Card QLabel { background: transparent; color: #1F2A36; }"
        "QLabel#Title { color: #1F2A36; font-size: 26px; font-weight: bold; }"
        "QLabel#Sub { color: #6B7A88; font-size: 13px; }"
        "QLabel#Error { color: #C9433E; font-size: 12px; }"
        "QLabel#Hint { color: #6B7A88; font-size: 11px; }"
        "QLabel#Version { color: #9FB0C0; font-size: 11px; }"
        "QLineEdit { background: #F2F4F6; color: #1F2A36; border: 1px solid #C9D0D6;"
        " border-radius: 4px; padding: 10px 12px; font-size: 15px; }"
        "QLineEdit:focus { border-color: #2F7EC4; background: #FFFFFF; }"
        "QPushButton#Play { background: #00A651; color: #FFFFFF; border: none; border-radius: 4px;"
        " padding: 11px 18px; font-size: 16px; font-weight: bold; }"
        "QPushButton#Play:hover { background: #0BB85C; }"
        "QPushButton#Play:pressed { background: #008A43; }"));

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addStretch(1);

    auto *row = new QHBoxLayout;
    row->addStretch(1);

    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("Card"));
    card->setFixedWidth(420);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(34, 30, 34, 26);
    layout->setSpacing(10);

    auto *logo = new QLabel(card);
    logo->setPixmap(QIcon(QStringLiteral(":/assets/images/logo.png")).pixmap(QSize(56, 56)));
    logo->setAlignment(Qt::AlignCenter);
    layout->addWidget(logo);

    auto *title = new QLabel(QStringLiteral("BloxBack"), card);
    title->setObjectName(QStringLiteral("Title"));
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    auto *sub = new QLabel(QStringLiteral("Вход по нику — без пароля и почты"), card);
    sub->setObjectName(QStringLiteral("Sub"));
    sub->setAlignment(Qt::AlignCenter);
    layout->addWidget(sub);
    layout->addSpacing(8);

    m_nick = new QLineEdit(card);
    m_nick->setPlaceholderText(QStringLiteral("Ник (3–20: A-Z, 0-9, _ -)"));
    m_nick->setMaxLength(20);
    m_nick->setMinimumHeight(42);
    layout->addWidget(m_nick);

    m_error = new QLabel(QString(), card);
    m_error->setObjectName(QStringLiteral("Error"));
    m_error->setWordWrap(true);
    m_error->setMinimumHeight(18);
    layout->addWidget(m_error);

    auto *play = new QPushButton(QStringLiteral("Играть"), card);
    play->setObjectName(QStringLiteral("Play"));
    play->setCursor(Qt::PointingHandCursor);
    play->setMinimumHeight(44);
    layout->addWidget(play);

    auto *hint = new QLabel(QStringLiteral("Ник хранится на этом компьютере и виден друзьям "
                                           "в локальной сети."), card);
    hint->setObjectName(QStringLiteral("Hint"));
    hint->setWordWrap(true);
    hint->setAlignment(Qt::AlignCenter);
    layout->addWidget(hint);

    row->addWidget(card);
    row->addStretch(1);
    outer->addLayout(row);
    outer->addStretch(1);

    auto *version = new QLabel(QStringLiteral("BloxBack %1 · Engine 1.0.0")
                                   .arg(Store::versionLabel()), this);
    version->setObjectName(QStringLiteral("Version"));
    version->setAlignment(Qt::AlignCenter);
    outer->addWidget(version);
    outer->addSpacing(12);

    connect(play, &QPushButton::clicked, this, &AuthWindow::submit);
    connect(m_nick, &QLineEdit::returnPressed, this, &AuthWindow::submit);
}

void AuthWindow::prepareForShow()
{
    const QString last = Store::instance().setting(QStringLiteral("lastNick")).toString();
    if (!last.isEmpty())
        m_nick->setText(last);
    m_error->clear();
    m_nick->setFocus();
    m_nick->selectAll();
}

void AuthWindow::submit()
{
    QString error;
    if (!Store::instance().loginByNickname(m_nick->text(), &error)) {
        m_error->setText(error);
        return;
    }
    m_error->clear();
    emit authenticated();
}
