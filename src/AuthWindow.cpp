#include "AuthWindow.h"
#include "Dialogs.h"
#include "I18n.h"
#include "Store.h"
#include "Theme.h"
#include "Widgets.h"

#include <QButtonGroup>
#include <QCloseEvent>
#include <QComboBox>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QStackedWidget>
#include <QStringList>
#include <QVBoxLayout>

namespace
{
QLabel *fieldLabel(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setStyleSheet(QStringLiteral("color: #4A5A68; font-size: 11px; font-weight: bold;"));
    return label;
}

QLabel *heroChip(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setStyleSheet(QStringLiteral("background: #2E4050; color: #E6EEF5; border-radius: 3px; padding: 5px 10px; font-size: 11px;"));
    return label;
}
} // namespace

AuthWindow::AuthWindow(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("AuthRoot"));
    setWindowTitle(L(QStringLiteral("BloxBack — вход")));
    setWindowIcon(QIcon(QStringLiteral(":/assets/images/logo.png")));
    setMinimumSize(1060, 720);
    resize(1280, 820);
    setStyleSheet(Theme::authStyleSheet());

    m_background.load(QStringLiteral(":/assets/images/auth-hero.jpg"));
    retranslate();
}

void AuthWindow::retranslate()
{
    if (QLayout *oldLayout = layout()) {
        clearLayout(oldLayout);
        delete oldLayout;
    }

    m_navUser = nullptr;
    m_navPass = nullptr;
    m_forms = nullptr;
    m_tabRegister = nullptr;
    m_tabLogin = nullptr;
    m_regUser = nullptr;
    m_regPass = nullptr;
    m_regConfirm = nullptr;
    m_day = nullptr;
    m_month = nullptr;
    m_year = nullptr;
    m_genderM = nullptr;
    m_genderF = nullptr;
    m_registerError = nullptr;
    m_loginUser = nullptr;
    m_loginPass = nullptr;
    m_loginError = nullptr;

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(buildNavBar());

    auto *content = new QWidget(this);
    auto *contentLayout = new QHBoxLayout(content);
    contentLayout->setContentsMargins(56, 28, 56, 28);
    contentLayout->setSpacing(48);
    contentLayout->addWidget(buildHero(), 1, Qt::AlignVCenter);
    contentLayout->addWidget(buildCard(), 0, Qt::AlignVCenter);
    root->addWidget(content, 1);

    m_builtLanguage = I18n::instance().language();
    setMode(0);
}

QWidget *AuthWindow::buildNavBar()
{
    auto *nav = new QFrame(this);
    nav->setObjectName(QStringLiteral("AuthNav"));
    nav->setFixedHeight(54);

    auto *layout = new QHBoxLayout(nav);
    layout->setContentsMargins(16, 0, 16, 0);
    layout->setSpacing(6);

    auto *logo = new QLabel(nav);
    QPixmap logoPixmap(QStringLiteral(":/assets/images/logo.png"));
    if (!logoPixmap.isNull())
        logo->setPixmap(logoPixmap.scaled(30, 30, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setFixedSize(30, 30);
    layout->addWidget(logo);

    auto *brand = new QLabel(QStringLiteral("BLOXBACK"), nav);
    brand->setObjectName(QStringLiteral("AuthBrand"));
    layout->addWidget(brand);

    auto *version = new QLabel(Store::versionLabel(), nav);
    version->setObjectName(QStringLiteral("AuthVersion"));
    layout->addWidget(version);
    layout->addSpacing(10);

    auto *play = new QPushButton(QStringLiteral("Play"), nav);
    play->setObjectName(QStringLiteral("AuthNavLink"));
    play->setCursor(Qt::PointingHandCursor);
    layout->addWidget(play);
    connect(play, &QPushButton::clicked, this, [this] {
        setMode(0);
        if (m_regUser)
            m_regUser->setFocus();
    });

    auto *about = new QPushButton(QStringLiteral("About"), nav);
    about->setObjectName(QStringLiteral("AuthNavLink"));
    about->setCursor(Qt::PointingHandCursor);
    layout->addWidget(about);
    connect(about, &QPushButton::clicked, this, [this] {
        Dialogs::about(this);
    });

    auto *platforms = new QPushButton(QStringLiteral("Platforms"), nav);
    platforms->setObjectName(QStringLiteral("AuthNavLink"));
    platforms->setCursor(Qt::PointingHandCursor);
    layout->addWidget(platforms);
    connect(platforms, &QPushButton::clicked, this, [this] {
        Dialogs::platforms(this);
    });

    layout->addStretch(1);

    m_navUser = new QLineEdit(nav);
    m_navUser->setObjectName(QStringLiteral("AuthNavField"));
    m_navUser->setPlaceholderText(L(QStringLiteral("Имя пользователя")));
    m_navUser->setFixedWidth(152);
    layout->addWidget(m_navUser);

    m_navPass = new QLineEdit(nav);
    m_navPass->setObjectName(QStringLiteral("AuthNavField"));
    m_navPass->setPlaceholderText(L(QStringLiteral("Пароль")));
    m_navPass->setEchoMode(QLineEdit::Password);
    m_navPass->setFixedWidth(132);
    layout->addWidget(m_navPass);

    auto *login = new QPushButton(L(QStringLiteral("Вход")), nav);
    login->setObjectName(QStringLiteral("AuthNavLogin"));
    login->setCursor(Qt::PointingHandCursor);
    layout->addWidget(login);
    connect(login, &QPushButton::clicked, this, &AuthWindow::submitNavLogin);
    connect(m_navPass, &QLineEdit::returnPressed, this, &AuthWindow::submitNavLogin);
    connect(m_navUser, &QLineEdit::returnPressed, this, [this] {
        m_navPass->setFocus();
    });

    return nav;
}

QWidget *AuthWindow::buildHero()
{
    auto *hero = new QWidget(this);
    auto *layout = new QVBoxLayout(hero);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    layout->addStretch(1);

    auto *logo = new QLabel(hero);
    QPixmap logoPixmap(QStringLiteral(":/assets/images/logo.png"));
    if (!logoPixmap.isNull())
        logo->setPixmap(logoPixmap.scaled(92, 92, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setFixedSize(92, 92);
    layout->addWidget(logo);

    auto *title = new QLabel(QStringLiteral("BLOXBACK"), hero);
    title->setObjectName(QStringLiteral("AuthHeroTitle"));
    layout->addWidget(title);

    auto *tagline = new QLabel(L(QStringLiteral("Мир, собранный из блоков.")), hero);
    tagline->setObjectName(QStringLiteral("AuthHeroSub"));
    layout->addWidget(tagline);

    auto *body = new QLabel(L(QStringLiteral("Находите плейсы, добавляйте друзей и настраивайте клиент под себя. Это ранняя сборка — мы только начинаем.")), hero);
    body->setWordWrap(true);
    body->setMaximumWidth(470);
    body->setStyleSheet(QStringLiteral("color: #DCE8F2; font-size: 15px;"));
    layout->addWidget(body);

    auto *chips = new QHBoxLayout;
    chips->setSpacing(8);
    chips->addWidget(heroChip(L(QStringLiteral("Плейсы")), hero));
    chips->addWidget(heroChip(L(QStringLiteral("Друзья")), hero));
    chips->addWidget(heroChip(L(QStringLiteral("Демо")), hero));
    chips->addStretch(1);
    layout->addLayout(chips);
    layout->addSpacing(8);

    auto *credit = new QLabel(L(QStringLiteral("%1 · C++/Qt · без WebView")).arg(Store::versionLabel()), hero);
    credit->setObjectName(QStringLiteral("AuthVersion"));
    layout->addWidget(credit);
    layout->addStretch(1);

    return hero;
}

QWidget *AuthWindow::buildCard()
{
    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("AuthCard"));
    card->setFixedWidth(400);

    auto *shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(34);
    shadow->setOffset(0, 9);
    shadow->setColor(QColor(4, 10, 16, 130));
    card->setGraphicsEffect(shadow);

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(7);

    auto *title = new QLabel(L(QStringLiteral("Создай аккаунт и начинай играть")), card);
    title->setObjectName(QStringLiteral("AuthCardTitle"));
    title->setWordWrap(true);
    layout->addWidget(title);

    auto *sub = new QLabel(L(QStringLiteral("Локальная предрелизная сборка BloxBack v1")), card);
    sub->setObjectName(QStringLiteral("AuthCardSub"));
    layout->addWidget(sub);

    auto *tabs = new QHBoxLayout;
    tabs->setSpacing(0);
    m_tabRegister = new QPushButton(L(QStringLiteral("Регистрация")), card);
    m_tabRegister->setObjectName(QStringLiteral("AuthTab"));
    m_tabRegister->setCheckable(true);
    m_tabRegister->setCursor(Qt::PointingHandCursor);
    m_tabLogin = new QPushButton(L(QStringLiteral("Вход")), card);
    m_tabLogin->setObjectName(QStringLiteral("AuthTab"));
    m_tabLogin->setCheckable(true);
    m_tabLogin->setCursor(Qt::PointingHandCursor);
    auto *group = new QButtonGroup(card);
    group->setExclusive(true);
    group->addButton(m_tabRegister, 0);
    group->addButton(m_tabLogin, 1);
    tabs->addWidget(m_tabRegister);
    tabs->addWidget(m_tabLogin);
    layout->addLayout(tabs);

    connect(m_tabRegister, &QPushButton::clicked, this, [this] { setMode(0); });
    connect(m_tabLogin, &QPushButton::clicked, this, [this] { setMode(1); });

    m_forms = new QStackedWidget(card);
    m_forms->addWidget(buildRegisterForm());
    m_forms->addWidget(buildLoginForm());
    layout->addWidget(m_forms);

    auto *dividerRow = new QHBoxLayout;
    auto *leftLine = new QFrame(card);
    leftLine->setFixedHeight(1);
    leftLine->setStyleSheet(QStringLiteral("background: #E1E7ED;"));
    auto *orLabel = new QLabel(L(QStringLiteral("или")), card);
    orLabel->setObjectName(QStringLiteral("AuthDivider"));
    auto *rightLine = new QFrame(card);
    rightLine->setFixedHeight(1);
    rightLine->setStyleSheet(QStringLiteral("background: #E1E7ED;"));
    dividerRow->addWidget(leftLine, 1);
    dividerRow->addWidget(orLabel);
    dividerRow->addWidget(rightLine, 1);
    layout->addLayout(dividerRow);

    auto *demo = new QPushButton(L(QStringLiteral("Войти в демо-режим")), card);
    demo->setObjectName(QStringLiteral("AuthGhost"));
    demo->setCursor(Qt::PointingHandCursor);
    demo->setToolTip(L(QStringLiteral("Демо-профиль SanNS_Tale без регистрации")));
    layout->addWidget(demo);
    connect(demo, &QPushButton::clicked, this, [this] {
        Store::instance().loginGuest();
        finishAuth();
    });

    auto *note = new QLabel(L(QStringLiteral("Данные аккаунта хранятся только на этом компьютере.")), card);
    note->setObjectName(QStringLiteral("AuthCardSub"));
    note->setAlignment(Qt::AlignHCenter);
    note->setWordWrap(true);
    layout->addWidget(note);

    return card;
}

QWidget *AuthWindow::buildRegisterForm()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 4, 0, 0);
    layout->setSpacing(4);

    layout->addWidget(fieldLabel(L(QStringLiteral("Имя пользователя")), page));
    m_regUser = new QLineEdit(page);
    m_regUser->setObjectName(QStringLiteral("AuthField"));
    m_regUser->setPlaceholderText(L(QStringLiteral("3–20 символов, латиница и цифры")));
    m_regUser->setMaxLength(20);
    m_regUser->setMinimumHeight(34);
    layout->addWidget(m_regUser);

    layout->addWidget(fieldLabel(L(QStringLiteral("Пароль")), page));
    m_regPass = new QLineEdit(page);
    m_regPass->setObjectName(QStringLiteral("AuthField"));
    m_regPass->setPlaceholderText(L(QStringLiteral("Не короче 6 символов, буквы и цифры")));
    m_regPass->setEchoMode(QLineEdit::Password);
    m_regPass->setMinimumHeight(34);
    layout->addWidget(m_regPass);

    layout->addWidget(fieldLabel(L(QStringLiteral("Повторите пароль")), page));
    m_regConfirm = new QLineEdit(page);
    m_regConfirm->setObjectName(QStringLiteral("AuthField"));
    m_regConfirm->setPlaceholderText(L(QStringLiteral("Ещё раз")));
    m_regConfirm->setEchoMode(QLineEdit::Password);
    m_regConfirm->setMinimumHeight(34);
    layout->addWidget(m_regConfirm);

    layout->addWidget(fieldLabel(L(QStringLiteral("Дата рождения")), page));
    auto *birthday = new QHBoxLayout;
    birthday->setSpacing(6);
    m_day = new QComboBox(page);
    m_day->setObjectName(QStringLiteral("AuthCombo"));
    m_day->addItem(L(QStringLiteral("День")), 0);
    for (int i = 1; i <= 31; ++i)
        m_day->addItem(QString::number(i), i);
    m_month = new QComboBox(page);
    m_month->setObjectName(QStringLiteral("AuthCombo"));
    m_month->addItem(L(QStringLiteral("Месяц")), 0);
    const QStringList months = {L(QStringLiteral("Январь")), L(QStringLiteral("Февраль")), L(QStringLiteral("Март")),
                                L(QStringLiteral("Апрель")), L(QStringLiteral("Май")), L(QStringLiteral("Июнь")),
                                L(QStringLiteral("Июль")), L(QStringLiteral("Август")), L(QStringLiteral("Сентябрь")),
                                L(QStringLiteral("Октябрь")), L(QStringLiteral("Ноябрь")), L(QStringLiteral("Декабрь"))};
    for (int i = 0; i < months.size(); ++i)
        m_month->addItem(months.at(i), i + 1);
    m_year = new QComboBox(page);
    m_year->setObjectName(QStringLiteral("AuthCombo"));
    m_year->addItem(L(QStringLiteral("Год")), 0);
    for (int year = QDate::currentDate().year(); year >= 1920; --year)
        m_year->addItem(QString::number(year), year);
    m_day->setMinimumHeight(32);
    m_month->setMinimumHeight(32);
    m_year->setMinimumHeight(32);
    birthday->addWidget(m_day, 1);
    birthday->addWidget(m_month, 2);
    birthday->addWidget(m_year, 1);
    layout->addLayout(birthday);

    layout->addWidget(fieldLabel(L(QStringLiteral("Пол (необязательно)")), page));
    auto *gender = new QHBoxLayout;
    gender->setSpacing(6);
    m_genderM = new QPushButton(L(QStringLiteral("М")), page);
    m_genderM->setObjectName(QStringLiteral("AuthGender"));
    m_genderM->setCheckable(true);
    m_genderM->setCursor(Qt::PointingHandCursor);
    m_genderM->setFixedWidth(52);
    m_genderF = new QPushButton(L(QStringLiteral("Ж")), page);
    m_genderF->setObjectName(QStringLiteral("AuthGender"));
    m_genderF->setCheckable(true);
    m_genderF->setCursor(Qt::PointingHandCursor);
    m_genderF->setFixedWidth(52);
    auto *genderGroup = new QButtonGroup(page);
    genderGroup->setExclusive(true);
    genderGroup->addButton(m_genderM);
    genderGroup->addButton(m_genderF);
    gender->addWidget(m_genderM);
    gender->addWidget(m_genderF);
    gender->addStretch(1);
    layout->addLayout(gender);

    m_registerError = new QLabel(page);
    m_registerError->setObjectName(QStringLiteral("AuthError"));
    m_registerError->setWordWrap(true);
    m_registerError->hide();
    layout->addWidget(m_registerError);

    auto *submit = new QPushButton(L(QStringLiteral("Создать аккаунт")), page);
    submit->setObjectName(QStringLiteral("AuthGreen"));
    submit->setCursor(Qt::PointingHandCursor);
    submit->setMinimumHeight(38);
    layout->addWidget(submit);
    connect(submit, &QPushButton::clicked, this, &AuthWindow::submitRegistration);
    connect(m_regConfirm, &QLineEdit::returnPressed, this, &AuthWindow::submitRegistration);

    auto *legal = new QLabel(L(QStringLiteral("Аккаунт создаётся локально. Сервер и проверка почты пока не используются.")), page);
    legal->setObjectName(QStringLiteral("AuthCardSub"));
    legal->setWordWrap(true);
    layout->addWidget(legal);

    return page;
}

QWidget *AuthWindow::buildLoginForm()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 4, 0, 0);
    layout->setSpacing(6);

    auto *title = new QLabel(L(QStringLiteral("Вход в аккаунт")), page);
    title->setObjectName(QStringLiteral("AuthCardTitle"));
    layout->addWidget(title);

    layout->addWidget(fieldLabel(L(QStringLiteral("Имя пользователя")), page));
    m_loginUser = new QLineEdit(page);
    m_loginUser->setObjectName(QStringLiteral("AuthField"));
    m_loginUser->setPlaceholderText(L(QStringLiteral("Ваше имя")));
    m_loginUser->setMinimumHeight(34);
    layout->addWidget(m_loginUser);

    layout->addWidget(fieldLabel(L(QStringLiteral("Пароль")), page));
    m_loginPass = new QLineEdit(page);
    m_loginPass->setObjectName(QStringLiteral("AuthField"));
    m_loginPass->setPlaceholderText(L(QStringLiteral("Пароль")));
    m_loginPass->setEchoMode(QLineEdit::Password);
    m_loginPass->setMinimumHeight(34);
    layout->addWidget(m_loginPass);

    m_loginError = new QLabel(page);
    m_loginError->setObjectName(QStringLiteral("AuthError"));
    m_loginError->setWordWrap(true);
    m_loginError->hide();
    layout->addWidget(m_loginError);

    auto *submit = new QPushButton(L(QStringLiteral("Войти")), page);
    submit->setObjectName(QStringLiteral("AuthGreen"));
    submit->setCursor(Qt::PointingHandCursor);
    submit->setMinimumHeight(38);
    layout->addWidget(submit);
    connect(submit, &QPushButton::clicked, this, &AuthWindow::submitLoginForm);
    connect(m_loginPass, &QLineEdit::returnPressed, this, &AuthWindow::submitLoginForm);

    auto *forgot = new QPushButton(L(QStringLiteral("Забыли пароль?")), page);
    forgot->setObjectName(QStringLiteral("AuthLinkDark"));
    forgot->setCursor(Qt::PointingHandCursor);
    layout->addWidget(forgot, 0, Qt::AlignLeft);
    connect(forgot, &QPushButton::clicked, this, [this] {
        Dialogs::message(this, L(QStringLiteral("Восстановление пароля")),
                         L(QStringLiteral("В этой сборке ещё нет сервера и восстановления по почте. Пароль хранится только на этом компьютере.\n\nЕсли пароль утерян, создайте новый аккаунт или войдите в демо-режим.")));
    });

    auto *hint = new QLabel(L(QStringLiteral("Нет аккаунта? Переключитесь на вкладку «Регистрация».")), page);
    hint->setObjectName(QStringLiteral("AuthCardSub"));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    return page;
}

void AuthWindow::setMode(int mode)
{
    if (!m_forms)
        return;
    m_forms->setCurrentIndex(mode == 1 ? 1 : 0);
    if (m_tabRegister)
        m_tabRegister->setChecked(mode == 0);
    if (m_tabLogin)
        m_tabLogin->setChecked(mode == 1);
    if (m_registerError)
        m_registerError->hide();
    if (m_loginError)
        m_loginError->hide();
    if (mode == 0 && m_regUser)
        m_regUser->setFocus();
    if (mode == 1 && m_loginUser)
        m_loginUser->setFocus();
}

QDate AuthWindow::selectedBirthday(bool *complete) const
{
    const int day = m_day ? m_day->currentData().toInt() : 0;
    const int month = m_month ? m_month->currentData().toInt() : 0;
    const int year = m_year ? m_year->currentData().toInt() : 0;
    *complete = day > 0 && month > 0 && year > 0;
    if (!*complete)
        return QDate();
    return QDate(year, month, day);
}

void AuthWindow::submitRegistration()
{
    if (!m_regUser || !m_regPass || !m_regConfirm)
        return;
    m_registerError->hide();

    if (m_regPass->text() != m_regConfirm->text()) {
        showRegisterError(L(QStringLiteral("Пароли не совпадают")));
        return;
    }

    bool complete = false;
    const QDate birthday = selectedBirthday(&complete);
    const bool anyBirthday = (m_day && m_day->currentIndex() > 0) || (m_month && m_month->currentIndex() > 0)
        || (m_year && m_year->currentIndex() > 0);
    if (anyBirthday && !complete) {
        showRegisterError(L(QStringLiteral("Заполните дату рождения полностью или оставьте все поля пустыми")));
        return;
    }
    if (complete && !birthday.isValid()) {
        showRegisterError(L(QStringLiteral("Проверьте дату рождения")));
        return;
    }

    const QString gender = m_genderM && m_genderM->isChecked()
        ? L(QStringLiteral("М"))
        : (m_genderF && m_genderF->isChecked() ? L(QStringLiteral("Ж")) : QString());

    QString error;
    if (!Store::instance().registerAccount(m_regUser->text(), m_regPass->text(), birthday, gender, &error)) {
        showRegisterError(error);
        return;
    }
    finishAuth();
}

void AuthWindow::submitLoginForm()
{
    if (!m_loginUser || !m_loginPass)
        return;
    m_loginError->hide();
    QString error;
    if (!Store::instance().login(m_loginUser->text(), m_loginPass->text(), &error)) {
        showLoginError(error);
        return;
    }
    finishAuth();
}

void AuthWindow::submitNavLogin()
{
    if (!m_navUser || !m_navPass)
        return;
    QString error;
    if (!Store::instance().login(m_navUser->text(), m_navPass->text(), &error)) {
        setMode(1);
        if (m_loginUser)
            m_loginUser->setText(m_navUser->text());
        showLoginError(error);
        return;
    }
    finishAuth();
}

void AuthWindow::finishAuth()
{
    if (m_navPass)
        m_navPass->clear();
    if (m_regPass)
        m_regPass->clear();
    if (m_regConfirm)
        m_regConfirm->clear();
    if (m_loginPass)
        m_loginPass->clear();
    emit authenticated();
}

void AuthWindow::showRegisterError(const QString &text)
{
    if (!m_registerError)
        return;
    m_registerError->setText(L(text));
    m_registerError->show();
}

void AuthWindow::showLoginError(const QString &text)
{
    if (!m_loginError)
        return;
    m_loginError->setText(L(text));
    m_loginError->show();
}

void AuthWindow::prepareForShow()
{
    if (m_builtLanguage != I18n::instance().language())
        retranslate();
    if (m_navUser)
        m_navUser->clear();
    if (m_navPass)
        m_navPass->clear();
    if (m_loginUser)
        m_loginUser->clear();
    if (m_loginPass)
        m_loginPass->clear();
    if (m_regUser)
        m_regUser->clear();
    if (m_regPass)
        m_regPass->clear();
    if (m_regConfirm)
        m_regConfirm->clear();
    if (m_registerError)
        m_registerError->hide();
    if (m_loginError)
        m_loginError->hide();
    setMode(0);
}

void AuthWindow::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    p.fillRect(rect(), QColor("#101A24"));

    if (!m_background.isNull()) {
        const QPixmap scaled = m_background.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        const int x = (width() - scaled.width()) / 2;
        const int y = (height() - scaled.height()) / 2;
        p.drawPixmap(x, y, scaled);
    }

    QLinearGradient shade(0, 0, width() * 0.8, 0);
    shade.setColorAt(0.0, QColor(6, 14, 22, 205));
    shade.setColorAt(0.52, QColor(6, 14, 22, 95));
    shade.setColorAt(1.0, QColor(6, 14, 22, 145));
    p.fillRect(rect(), shade);

    QLinearGradient bottom(0, height() * 0.65, 0, height());
    bottom.setColorAt(0.0, QColor(6, 14, 22, 0));
    bottom.setColorAt(1.0, QColor(6, 14, 22, 120));
    p.fillRect(rect(), bottom);
}

void AuthWindow::closeEvent(QCloseEvent *event)
{
    event->accept();
}
