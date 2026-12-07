#include "Pages.h"
#include "Dialogs.h"
#include "I18n.h"
#include "Theme.h"
#include "Widgets.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QLayoutItem>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QTextCursor>
#include <QTextEdit>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

namespace
{
QPixmap themeSwatch(const Palette &palette)
{
    QPixmap pm(52, 30);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(palette.border, 1));
    p.setBrush(palette.bg);
    p.drawRoundedRect(QRectF(0.5, 0.5, 51, 29), 4, 4);
    p.setPen(Qt::NoPen);
    p.setBrush(palette.surface);
    p.drawRect(QRectF(5, 5, 42, 8));
    p.setBrush(palette.primary);
    p.drawRoundedRect(QRectF(5, 16, 24, 9), 2, 2);
    p.setBrush(palette.success);
    p.drawRoundedRect(QRectF(32, 16, 9, 9), 2, 2);
    p.setBrush(palette.accent);
    p.drawRoundedRect(QRectF(44, 16, 3, 9), 1, 1);
    return pm;
}

QLabel *smallHeading(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setStyleSheet(QStringLiteral("font-size: 11px; font-weight: bold; color: %1;")
                             .arg(Theme::palette().muted.name()));
    return label;
}
} // namespace

SettingsPage::SettingsPage(QWidget *parent)
    : PageBase(parent)
{
    setMaxContentWidth(1020);
    m_color = Store::instance().profile().avatarColor;
    refreshPage();
}

void SettingsPage::rebuild()
{
    auto *view = body();
    clearLayout(view);
    Store &store = Store::instance();
    const UserProfile &profile = store.profile();
    m_color = profile.avatarColor;
    m_themeButtons.clear();
    m_colorButtons.clear();
    m_colors.clear();

    view->addWidget(makePageHeader(L(QStringLiteral("Настройки")),
                                   L(QStringLiteral("Профиль, внешний вид, аккаунт, приватность, уведомления и язык.")),
                                   this));

    auto *columnsHost = new QWidget(this);
    auto *columns = new QHBoxLayout(columnsHost);
    columns->setContentsMargins(0, 0, 0, 0);
    columns->setSpacing(12);

    auto *navCard = makeCard(columnsHost);
    navCard->setFixedWidth(212);
    auto *navLayout = new QVBoxLayout(navCard);
    navLayout->setContentsMargins(7, 9, 7, 9);
    navLayout->setSpacing(2);
    auto *navTitle = new QLabel(L(QStringLiteral("Разделы")), navCard);
    navTitle->setObjectName(QStringLiteral("H3"));
    navTitle->setContentsMargins(7, 0, 7, 5);
    navLayout->addWidget(navTitle);

    auto *sections = new QStackedWidget(columnsHost);
    auto *tabGroup = new QButtonGroup(navCard);
    tabGroup->setExclusive(true);

    auto addTab = [&](const QString &text, QWidget *page) {
        auto *button = new QPushButton(text, navCard);
        button->setObjectName(QStringLiteral("SettingsTab"));
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        navLayout->addWidget(button);
        tabGroup->addButton(button);
        const int index = sections->count();
        sections->addWidget(page);
        connect(button, &QPushButton::clicked, this, [this, sections, index] {
            m_section = index;
            sections->setCurrentIndex(index);
        });
        return button;
    };

    auto newSection = [sections]() {
        auto *page = new QWidget(sections);
        auto *layout = new QVBoxLayout(page);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(12);
        return page;
    };

    // Profile
    auto *profilePage = newSection();
    auto *profileCard = makeCard(profilePage);
    auto *profileLayout = new QVBoxLayout(profileCard);
    profileLayout->setContentsMargins(20, 18, 20, 20);
    profileLayout->setSpacing(10);
    auto *profileTitle = new QLabel(L(QStringLiteral("Профиль")), profileCard);
    profileTitle->setObjectName(QStringLiteral("H2"));
    profileLayout->addWidget(profileTitle);
    auto *profileSub = new QLabel(L(QStringLiteral("Имя, описание и аватар видны на странице профиля.")), profileCard);
    profileSub->setObjectName(QStringLiteral("Muted"));
    profileLayout->addWidget(profileSub);

    auto *profileTop = new QHBoxLayout;
    profileTop->setSpacing(18);
    auto *avatarColumn = new QVBoxLayout;
    avatarColumn->setSpacing(5);
    m_avatar = new AvatarWidget(m_color, profile.face, 88, profileCard);
    m_avatar->setEquipment(store.equippedItems());
    avatarColumn->addWidget(m_avatar, 0, Qt::AlignHCenter);
    auto *avatarCaption = new QLabel(L(QStringLiteral("Предпросмотр")), profileCard);
    avatarCaption->setObjectName(QStringLiteral("Tiny"));
    avatarCaption->setAlignment(Qt::AlignHCenter);
    avatarColumn->addWidget(avatarCaption);
    auto *avatarLink = makeButton(L(QStringLiteral("Открыть Avatar")), QStringLiteral("link"), profileCard);
    avatarColumn->addWidget(avatarLink, 0, Qt::AlignHCenter);
    connect(avatarLink, &QPushButton::clicked, this, [this] {
        emit openAvatar();
    });
    profileTop->addLayout(avatarColumn);

    auto *fields = new QVBoxLayout;
    fields->setSpacing(6);
    fields->addWidget(smallHeading(L(QStringLiteral("Отображаемое имя")), profileCard));
    m_display = new QLineEdit(profile.displayName, profileCard);
    m_display->setMaxLength(24);
    m_display->setPlaceholderText(L(QStringLiteral("Как вас показывать")));
    fields->addWidget(m_display);

    auto *bioHeader = new QHBoxLayout;
    bioHeader->addWidget(smallHeading(L(QStringLiteral("О себе")), profileCard));
    bioHeader->addStretch(1);
    m_bioCount = new QLabel(profileCard);
    m_bioCount->setObjectName(QStringLiteral("Tiny"));
    bioHeader->addWidget(m_bioCount);
    fields->addLayout(bioHeader);

    m_bio = new QTextEdit(profileCard);
    m_bio->setPlainText(L(profile.bio));
    m_bio->setFixedHeight(72);
    m_bio->setPlaceholderText(L(QStringLiteral("Пара слов о вас (до 160 символов)")));
    fields->addWidget(m_bio);
    auto updateCounter = [this] {
        if (!m_bio || !m_bioCount)
            return;
        QString text = m_bio->toPlainText();
        if (text.size() > 160) {
            QSignalBlocker blocker(m_bio);
            m_bio->setPlainText(text.left(160));
            m_bio->moveCursor(QTextCursor::End);
            text = m_bio->toPlainText();
        }
        m_bioCount->setText(QStringLiteral("%1 / 160").arg(text.size()));
    };
    updateCounter();
    connect(m_bio, &QTextEdit::textChanged, this, updateCounter);

    auto *faceRow = new QHBoxLayout;
    faceRow->setSpacing(8);
    faceRow->addWidget(smallHeading(L(QStringLiteral("Лицо аватара")), profileCard));
    m_face = new QComboBox(profileCard);
    m_face->addItem(L(QStringLiteral("Улыбка")), QStringLiteral("smile"));
    m_face->addItem(L(QStringLiteral("Весёлый")), QStringLiteral("happy"));
    m_face->addItem(L(QStringLiteral("Крутой")), QStringLiteral("cool"));
    m_face->addItem(L(QStringLiteral("Сонный")), QStringLiteral("sleepy"));
    const int faceIndex = m_face->findData(profile.face);
    if (faceIndex >= 0)
        m_face->setCurrentIndex(faceIndex);
    faceRow->addWidget(m_face);
    faceRow->addStretch(1);
    fields->addLayout(faceRow);

    fields->addWidget(smallHeading(L(QStringLiteral("Цвет аватара")), profileCard));
    auto *colors = new QHBoxLayout;
    colors->setSpacing(7);
    const QVector<QPair<QColor, QString>> palette = {
        {QColor("#2F7EC4"), L(QStringLiteral("Синий"))},
        {QColor("#00A651"), L(QStringLiteral("Зелёный"))},
        {QColor("#DA291C"), L(QStringLiteral("Красный"))},
        {QColor("#E2A03F"), L(QStringLiteral("Оранжевый"))},
        {QColor("#4C9A8E"), L(QStringLiteral("Бирюзовый"))},
        {QColor("#C25B6E"), L(QStringLiteral("Розовый"))},
        {QColor("#5B87B8"), L(QStringLiteral("Голубой"))},
        {QColor("#6C7D8C"), L(QStringLiteral("Серый"))}
    };
    auto *colorGroup = new QButtonGroup(profileCard);
    colorGroup->setExclusive(true);
    for (const auto &entry : palette) {
        auto *button = new QPushButton(profileCard);
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setFixedSize(28, 28);
        button->setToolTip(entry.second);
        colorGroup->addButton(button);
        m_colorButtons.append(button);
        m_colors.append(entry.first);
        button->setChecked(entry.first == m_color);
        colors->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, color = entry.first] {
            m_color = color;
            if (m_avatar && m_face)
                m_avatar->setIdentity(m_color, m_face->currentData().toString());
            updateColorButtons();
        });
    }
    colors->addStretch(1);
    fields->addLayout(colors);
    updateColorButtons();
    if (m_face) {
        connect(m_face, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, [this](int) {
            if (m_avatar && m_face)
                m_avatar->setIdentity(m_color, m_face->currentData().toString());
        });
    }

    auto *saveRow = new QHBoxLayout;
    saveRow->setSpacing(10);
    auto *save = makeButton(L(QStringLiteral("Сохранить профиль")), QStringLiteral("primary"), profileCard);
    saveRow->addWidget(save);
    auto *openProfile = makeButton(L(QStringLiteral("Открыть профиль")), QStringLiteral("link"), profileCard);
    saveRow->addWidget(openProfile);
    saveRow->addStretch(1);
    m_profileNote = new QLabel(profileCard);
    m_profileNote->setObjectName(QStringLiteral("Small"));
    saveRow->addWidget(m_profileNote);
    fields->addLayout(saveRow);
    connect(save, &QPushButton::clicked, this, &SettingsPage::saveProfile);
    connect(openProfile, &QPushButton::clicked, this, &SettingsPage::openProfile);
    profileTop->addLayout(fields, 1);
    profileLayout->addLayout(profileTop);
    profilePage->layout()->addWidget(profileCard);
    profilePage->layout()->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));
    auto *profileTab = addTab(L(QStringLiteral("Профиль")), profilePage);

    // Appearance
    auto *appearancePage = newSection();
    auto *appearanceCard = makeCard(appearancePage);
    auto *appearanceLayout = new QVBoxLayout(appearanceCard);
    appearanceLayout->setContentsMargins(20, 18, 20, 20);
    appearanceLayout->setSpacing(10);
    auto *appearanceTitle = new QLabel(L(QStringLiteral("Внешний вид")), appearanceCard);
    appearanceTitle->setObjectName(QStringLiteral("H2"));
    appearanceLayout->addWidget(appearanceTitle);
    auto *appearanceSub = new QLabel(L(QStringLiteral("Тема применяется ко всему клиенту сразу.")), appearanceCard);
    appearanceSub->setObjectName(QStringLiteral("Muted"));
    appearanceLayout->addWidget(appearanceSub);

    auto *themes = new QHBoxLayout;
    themes->setSpacing(8);
    auto *themeGroup = new QButtonGroup(appearanceCard);
    themeGroup->setExclusive(true);
    for (const auto &paletteItem : Theme::palettes()) {
        auto *button = new QPushButton(L(paletteItem.name), appearanceCard);
        button->setObjectName(QStringLiteral("ThemeTile"));
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setIcon(QIcon(themeSwatch(paletteItem)));
        button->setIconSize(QSize(52, 30));
        button->setMinimumHeight(54);
        button->setChecked(Theme::currentId() == paletteItem.id);
        themeGroup->addButton(button);
        m_themeButtons.append({paletteItem.id, button});
        themes->addWidget(button, 1);
        connect(button, &QPushButton::clicked, this, [this, id = paletteItem.id] {
            Store::instance().setTheme(id);
            refreshThemeChecks();
            if (m_statusNote)
                m_statusNote->setText(L(QStringLiteral("Тема применена")));
        });
    }
    appearanceLayout->addLayout(themes);
    m_compact = new QCheckBox(L(QStringLiteral("Компактные карточки плейсов")), appearanceCard);
    m_compact->setChecked(store.setting(QStringLiteral("compact"), false).toBool());
    appearanceLayout->addWidget(m_compact);
    connect(m_compact, &QCheckBox::toggled, this, [](bool checked) {
        Store::instance().setSetting(QStringLiteral("compact"), checked);
    });
    m_animations = new QCheckBox(L(QStringLiteral("Плавные переходы и анимации")), appearanceCard);
    m_animations->setChecked(store.setting(QStringLiteral("animations"), true).toBool());
    appearanceLayout->addWidget(m_animations);
    connect(m_animations, &QCheckBox::toggled, this, [](bool checked) {
        Store::instance().setSetting(QStringLiteral("animations"), checked);
    });
    m_statusNote = new QLabel(L(QStringLiteral("Настройки сохраняются автоматически.")), appearanceCard);
    m_statusNote->setObjectName(QStringLiteral("Small"));
    appearanceLayout->addWidget(m_statusNote);
    appearancePage->layout()->addWidget(appearanceCard);
    appearancePage->layout()->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));
    auto *appearanceTab = addTab(L(QStringLiteral("Внешний вид")), appearancePage);

    // Account
    auto *accountPage = newSection();
    auto *accountCard = makeCard(accountPage);
    auto *accountLayout = new QVBoxLayout(accountCard);
    accountLayout->setContentsMargins(20, 18, 20, 20);
    accountLayout->setSpacing(9);
    auto *accountTitle = new QLabel(L(QStringLiteral("Аккаунт")), accountCard);
    accountTitle->setObjectName(QStringLiteral("H2"));
    accountLayout->addWidget(accountTitle);
    auto *accountRow = new QHBoxLayout;
    auto *accountName = new QLabel(QStringLiteral("@%1").arg(profile.username), accountCard);
    accountName->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 15px;"));
    accountRow->addWidget(accountName);
    auto *accountType = new QLabel(profile.guest ? L(QStringLiteral("демо-режим")) : L(QStringLiteral("локальный аккаунт")), accountCard);
    accountType->setObjectName(QStringLiteral("Badge"));
    accountRow->addWidget(accountType);
    accountRow->addStretch(1);
    accountLayout->addLayout(accountRow);

    if (profile.guest) {
        auto *guestNote = new QLabel(L(QStringLiteral("Демо-профиль не сохраняется после выхода. Создайте аккаунт, чтобы сохранить настройки и избранное.")), accountCard);
        guestNote->setObjectName(QStringLiteral("Muted"));
        guestNote->setWordWrap(true);
        accountLayout->addWidget(guestNote);
        auto *create = makeButton(L(QStringLiteral("Создать аккаунт")), QStringLiteral("primary"), accountCard);
        accountLayout->addWidget(create, 0, Qt::AlignLeft);
        connect(create, &QPushButton::clicked, this, [this] {
            Store::instance().logout();
            emit loggedOut();
        });
    }
    auto *passwordTitle = new QLabel(L(QStringLiteral("Смена пароля")), accountCard);
    passwordTitle->setObjectName(QStringLiteral("H3"));
    accountLayout->addWidget(passwordTitle);
    auto *passwordRow = new QHBoxLayout;
    passwordRow->setSpacing(6);
    m_oldPassword = new QLineEdit(accountCard);
    m_oldPassword->setPlaceholderText(L(QStringLiteral("Текущий пароль")));
    m_oldPassword->setEchoMode(QLineEdit::Password);
    m_newPassword = new QLineEdit(accountCard);
    m_newPassword->setPlaceholderText(L(QStringLiteral("Новый пароль")));
    m_newPassword->setEchoMode(QLineEdit::Password);
    m_newConfirm = new QLineEdit(accountCard);
    m_newConfirm->setPlaceholderText(L(QStringLiteral("Повторите новый")));
    m_newConfirm->setEchoMode(QLineEdit::Password);
    passwordRow->addWidget(m_oldPassword);
    passwordRow->addWidget(m_newPassword);
    passwordRow->addWidget(m_newConfirm);
    auto *change = makeButton(L(QStringLiteral("Изменить пароль")), QStringLiteral("ghost"), accountCard);
    passwordRow->addWidget(change);
    accountLayout->addLayout(passwordRow);
    connect(change, &QPushButton::clicked, this, &SettingsPage::changePassword);
    m_passwordNote = new QLabel(accountCard);
    m_passwordNote->setObjectName(QStringLiteral("Small"));
    accountLayout->addWidget(m_passwordNote);
    if (profile.guest) {
        m_oldPassword->setEnabled(false);
        m_newPassword->setEnabled(false);
        m_newConfirm->setEnabled(false);
        change->setEnabled(false);
        m_passwordNote->setText(L(QStringLiteral("В демо-режиме смена пароля недоступна.")));
    }
    auto *logout = makeButton(L(QStringLiteral("Выйти из аккаунта")), QStringLiteral("danger"), accountCard);
    accountLayout->addWidget(logout, 0, Qt::AlignLeft);
    connect(logout, &QPushButton::clicked, this, [this] {
        if (Dialogs::confirm(this, L(QStringLiteral("Выйти из аккаунта?")),
                             L(QStringLiteral("Вы вернётесь на экран входа. Локальные данные профиля сохранятся.")),
                             L(QStringLiteral("Выйти")))) {
            Store::instance().logout();
            emit loggedOut();
        }
    });
    accountPage->layout()->addWidget(accountCard);
    accountPage->layout()->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));
    auto *accountTab = addTab(L(QStringLiteral("Аккаунт")), accountPage);

    // Privacy
    auto *privacyPage = newSection();
    auto *privacyCard = makeCard(privacyPage);
    auto *privacyLayout = new QVBoxLayout(privacyCard);
    privacyLayout->setContentsMargins(20, 18, 20, 20);
    privacyLayout->setSpacing(9);
    auto *privacyTitle = new QLabel(L(QStringLiteral("Приватность")), privacyCard);
    privacyTitle->setObjectName(QStringLiteral("H2"));
    privacyLayout->addWidget(privacyTitle);
    auto makePrivacyCombo = [this, privacyCard](const QString &key,
                                                const QVector<QPair<QString, QString>> &options) {
        auto *combo = new QComboBox(privacyCard);
        for (const auto &option : options)
            combo->addItem(option.second, option.first);
        const int index = combo->findData(Store::instance().setting(key).toString());
        if (index >= 0)
            combo->setCurrentIndex(index);
        connect(combo, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this,
                [combo, key](int) { Store::instance().setSetting(key, combo->currentData().toString()); });
        return combo;
    };
    auto addPrivacyRow = [&privacyLayout, privacyCard](const QString &label, QWidget *control) {
        auto *row = new QWidget(privacyCard);
        auto *layout = new QHBoxLayout(row);
        layout->setContentsMargins(0, 0, 0, 0);
        auto *text = new QLabel(label, row);
        layout->addWidget(text, 1);
        layout->addWidget(control);
        privacyLayout->addWidget(row);
    };
    m_profilePrivacy = makePrivacyCombo(QStringLiteral("privacyProfile"),
                                        {{QStringLiteral("everyone"), L(QStringLiteral("Все"))},
                                         {QStringLiteral("friends"), L(QStringLiteral("Только друзья"))},
                                         {QStringLiteral("private"), L(QStringLiteral("Только я"))}});
    addPrivacyRow(L(QStringLiteral("Кто видит мой профиль")), m_profilePrivacy);
    m_requestPrivacy = makePrivacyCombo(QStringLiteral("privacyRequests"),
                                        {{QStringLiteral("everyone"), L(QStringLiteral("Все"))},
                                         {QStringLiteral("friends"), L(QStringLiteral("Только друзья"))}});
    addPrivacyRow(L(QStringLiteral("Кто может отправлять заявки")), m_requestPrivacy);
    m_messagePrivacy = makePrivacyCombo(QStringLiteral("privacyMessages"),
                                        {{QStringLiteral("everyone"), L(QStringLiteral("Все"))},
                                         {QStringLiteral("friends"), L(QStringLiteral("Только друзья"))},
                                         {QStringLiteral("private"), L(QStringLiteral("Никто"))}});
    addPrivacyRow(L(QStringLiteral("Кто может писать сообщения")), m_messagePrivacy);
    m_showOnline = new QCheckBox(L(QStringLiteral("Показывать статус «онлайн»")), privacyCard);
    m_showOnline->setChecked(store.setting(QStringLiteral("showOnline"), true).toBool());
    privacyLayout->addWidget(m_showOnline);
    connect(m_showOnline, &QCheckBox::toggled, this, [](bool checked) {
        Store::instance().setSetting(QStringLiteral("showOnline"), checked);
    });
    m_searchable = new QCheckBox(L(QStringLiteral("Показывать меня в поиске друзей")), privacyCard);
    m_searchable->setChecked(store.setting(QStringLiteral("searchable"), true).toBool());
    privacyLayout->addWidget(m_searchable);
    connect(m_searchable, &QCheckBox::toggled, this, [](bool checked) {
        Store::instance().setSetting(QStringLiteral("searchable"), checked);
    });
    privacyPage->layout()->addWidget(privacyCard);
    privacyPage->layout()->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));
    auto *privacyTab = addTab(L(QStringLiteral("Приватность")), privacyPage);

    // Notifications
    auto *notifyPage = newSection();
    auto *notifyCard = makeCard(notifyPage);
    auto *notifyLayout = new QVBoxLayout(notifyCard);
    notifyLayout->setContentsMargins(20, 18, 20, 20);
    notifyLayout->setSpacing(8);
    auto *notifyTitle = new QLabel(L(QStringLiteral("Уведомления")), notifyCard);
    notifyTitle->setObjectName(QStringLiteral("H2"));
    notifyLayout->addWidget(notifyTitle);
    auto makeNotify = [this, notifyCard](const QString &key, const QString &text, bool fallback) {
        auto *box = new QCheckBox(text, notifyCard);
        box->setChecked(Store::instance().setting(key, fallback).toBool());
        connect(box, &QCheckBox::toggled, this, [key](bool checked) {
            Store::instance().setSetting(key, checked);
        });
        return box;
    };
    m_notifyFriends = makeNotify(QStringLiteral("notifyFriends"), L(QStringLiteral("Заявки в друзья")), true);
    m_notifyActivity = makeNotify(QStringLiteral("notifyActivity"), L(QStringLiteral("Активность друзей")), false);
    m_notifyNew = makeNotify(QStringLiteral("notifyNew"), L(QStringLiteral("Новые плейсы и обновления")), true);
    m_sounds = makeNotify(QStringLiteral("sounds"), L(QStringLiteral("Звуки интерфейса")), true);
    notifyLayout->addWidget(m_notifyFriends);
    notifyLayout->addWidget(m_notifyActivity);
    notifyLayout->addWidget(m_notifyNew);
    notifyLayout->addWidget(m_sounds);
    notifyPage->layout()->addWidget(notifyCard);
    notifyPage->layout()->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));
    auto *notifyTab = addTab(L(QStringLiteral("Уведомления")), notifyPage);

    // Language
    auto *languagePage = newSection();
    auto *languageCard = makeCard(languagePage);
    auto *languageLayout = new QVBoxLayout(languageCard);
    languageLayout->setContentsMargins(20, 18, 20, 20);
    languageLayout->setSpacing(10);
    auto *languageTitle = new QLabel(L(QStringLiteral("Язык")), languageCard);
    languageTitle->setObjectName(QStringLiteral("H2"));
    languageLayout->addWidget(languageTitle);
    auto *languageSub = new QLabel(L(QStringLiteral("Интерфейс переключается сразу. Русский и английский используют один и тот же локальный профиль.")), languageCard);
    languageSub->setObjectName(QStringLiteral("Muted"));
    languageSub->setWordWrap(true);
    languageLayout->addWidget(languageSub);
    auto *languageRow = new QHBoxLayout;
    languageRow->setSpacing(8);
    auto *languageGroup = new QButtonGroup(languageCard);
    languageGroup->setExclusive(true);
    auto *ruButton = makeButton(L(QStringLiteral("Русский")), QStringLiteral("chip"), languageCard);
    auto *enButton = makeButton(QStringLiteral("English"), QStringLiteral("chip"), languageCard);
    ruButton->setCheckable(true);
    enButton->setCheckable(true);
    ruButton->setChecked(!I18n::instance().isEnglish());
    enButton->setChecked(I18n::instance().isEnglish());
    ruButton->setMinimumHeight(42);
    enButton->setMinimumHeight(42);
    languageGroup->addButton(ruButton);
    languageGroup->addButton(enButton);
    languageRow->addWidget(ruButton, 1);
    languageRow->addWidget(enButton, 1);
    languageLayout->addLayout(languageRow);
    connect(ruButton, &QPushButton::clicked, this, [] { Store::instance().setLanguage(QStringLiteral("ru")); });
    connect(enButton, &QPushButton::clicked, this, [] { Store::instance().setLanguage(QStringLiteral("en")); });
    auto *languageNote = new QLabel(L(QStringLiteral("Названия разделов Games / Catalog / Develop / ROBUX остаются как в классическом клиенте.")), languageCard);
    languageNote->setObjectName(QStringLiteral("Small"));
    languageNote->setWordWrap(true);
    languageLayout->addWidget(languageNote);
    languagePage->layout()->addWidget(languageCard);
    languagePage->layout()->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));
    auto *languageTab = addTab(L(QStringLiteral("Язык")), languagePage);

    // About
    auto *aboutPage = newSection();
    auto *aboutCard = makeCard(aboutPage);
    auto *aboutLayout = new QVBoxLayout(aboutCard);
    aboutLayout->setContentsMargins(20, 18, 20, 20);
    aboutLayout->setSpacing(8);
    auto *aboutTitle = new QLabel(L(QStringLiteral("О приложении")), aboutCard);
    aboutTitle->setObjectName(QStringLiteral("H2"));
    aboutLayout->addWidget(aboutTitle);
    auto *version = new QLabel(L(QStringLiteral("BloxBack %1 · %2 · C++/Qt, без WebView")).arg(Store::version(), Store::versionLabel()), aboutCard);
    version->setObjectName(QStringLiteral("Muted"));
    version->setWordWrap(true);
    aboutLayout->addWidget(version);
    auto *disclaimer = new QLabel(L(QStringLiteral("Независимый клиент. Не связан с Roblox Corporation. Все обложки, аватары и демо-плейсы созданы для BloxBack.")), aboutCard);
    disclaimer->setObjectName(QStringLiteral("Small"));
    disclaimer->setWordWrap(true);
    aboutLayout->addWidget(disclaimer);
    auto *aboutButtons = new QHBoxLayout;
    aboutButtons->setSpacing(8);
    auto *updates = makeButton(L(QStringLiteral("Проверить обновления")), QStringLiteral("ghost"), aboutCard);
    auto *reset = makeButton(L(QStringLiteral("Сбросить настройки")), QStringLiteral("ghost"), aboutCard);
    auto *erase = makeButton(L(QStringLiteral("Удалить локальные данные")), QStringLiteral("danger"), aboutCard);
    aboutButtons->addWidget(updates);
    aboutButtons->addWidget(reset);
    aboutButtons->addStretch(1);
    aboutButtons->addWidget(erase);
    aboutLayout->addLayout(aboutButtons);
    connect(updates, &QPushButton::clicked, this, [this] {
        Dialogs::message(this, L(QStringLiteral("Обновления")),
                         L(QStringLiteral("У вас последняя предрелизная сборка: %1.\n\nСледующие сборки будут появляться в GitHub Actions репозитория BloxBackClient/client.")).arg(Store::versionLabel()));
    });
    connect(reset, &QPushButton::clicked, this, &SettingsPage::resetAllSettings);
    connect(erase, &QPushButton::clicked, this, &SettingsPage::eraseData);
    auto *links = new QHBoxLayout;
    links->setSpacing(8);
    auto *github = makeButton(QStringLiteral("GitHub — BloxBackClient"), QStringLiteral("ghost"), aboutCard);
    github->setIcon(glyphIcon(Glyph::External, Theme::palette().muted, 15));
    github->setIconSize(QSize(15, 15));
    links->addWidget(github);
    connect(github, &QPushButton::clicked, this, [] {
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://github.com/BloxBackClient")));
    });
    auto *discord = makeButton(L(QStringLiteral("Discord — сообщество")), QStringLiteral("primary"), aboutCard);
    discord->setIcon(glyphIcon(Glyph::External, QColor("#FFFFFF"), 15));
    discord->setIconSize(QSize(15, 15));
    links->addWidget(discord);
    connect(discord, &QPushButton::clicked, this, [] {
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://discord.gg/v8KVnBwMy")));
    });
    links->addStretch(1);
    aboutLayout->addLayout(links);
    aboutPage->layout()->addWidget(aboutCard);
    aboutPage->layout()->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));
    auto *aboutTab = addTab(L(QStringLiteral("О приложении")), aboutPage);

    // Assembling
    navLayout->addStretch(1);
    auto *versionNote = new QLabel(Store::versionLabel(), navCard);
    versionNote->setObjectName(QStringLiteral("Tiny"));
    versionNote->setContentsMargins(7, 4, 7, 0);
    navLayout->addWidget(versionNote);

    columns->addWidget(navCard);
    columns->addWidget(sections, 1);
    view->addWidget(columnsHost);

    const QVector<QPushButton *> tabs = {profileTab, appearanceTab, accountTab, privacyTab, notifyTab, languageTab, aboutTab};
    const int current = qBound(0, m_section, int(tabs.size()) - 1);
    tabs.at(current)->setChecked(true);
    sections->setCurrentIndex(current);

    view->addSpacing(4);
    view->addWidget(makeFooter(this));
}

void SettingsPage::updateColorButtons()
{
    for (int i = 0; i < m_colorButtons.size() && i < m_colors.size(); ++i) {
        auto *button = m_colorButtons.at(i);
        const QColor color = m_colors.at(i);
        const bool selected = color == m_color;
        button->setChecked(selected);
        button->setStyleSheet(QStringLiteral("QPushButton { background: %1; border: 3px solid %2; border-radius: 14px; } QPushButton:hover { border-color: %3; }")
                                  .arg(color.name(),
                                       selected ? Theme::palette().text.name() : QStringLiteral("#FFFFFF"),
                                       Theme::palette().primary.name()));
    }
}

void SettingsPage::saveProfile()
{
    if (!m_display || !m_bio || !m_face)
        return;
    const QString display = m_display->text().trimmed();
    if (display.size() < 2) {
        if (m_profileNote) {
            m_profileNote->setStyleSheet(QStringLiteral("color: %1;").arg(Theme::palette().danger.name()));
            m_profileNote->setText(L(QStringLiteral("Имя: минимум 2 символа")));
        }
        return;
    }
    Store::instance().updateProfile(display, m_bio->toPlainText(), m_color, m_face->currentData().toString());
    if (m_avatar)
        m_avatar->setIdentity(m_color, m_face->currentData().toString());
    if (m_profileNote) {
        m_profileNote->setStyleSheet(QStringLiteral("color: %1;").arg(Theme::palette().success.name()));
        m_profileNote->setText(L(QStringLiteral("Профиль сохранён")));
    }
    emit notify(L(QStringLiteral("Профиль обновлён")));
}

void SettingsPage::changePassword()
{
    if (!m_oldPassword || !m_newPassword || !m_newConfirm || !m_passwordNote)
        return;
    if (m_newPassword->text() != m_newConfirm->text()) {
        m_passwordNote->setStyleSheet(QStringLiteral("color: %1;").arg(Theme::palette().danger.name()));
        m_passwordNote->setText(L(QStringLiteral("Новые пароли не совпадают")));
        return;
    }
    QString error;
    if (!Store::instance().changePassword(m_oldPassword->text(), m_newPassword->text(), &error)) {
        m_passwordNote->setStyleSheet(QStringLiteral("color: %1;").arg(Theme::palette().danger.name()));
        m_passwordNote->setText(L(error));
        return;
    }
    m_oldPassword->clear();
    m_newPassword->clear();
    m_newConfirm->clear();
    m_passwordNote->setStyleSheet(QStringLiteral("color: %1;").arg(Theme::palette().success.name()));
    m_passwordNote->setText(L(QStringLiteral("Пароль изменён")));
    emit notify(L(QStringLiteral("Пароль изменён")));
}

void SettingsPage::resetAllSettings()
{
    if (!Dialogs::confirm(this, L(QStringLiteral("Сбросить настройки?")),
                          L(QStringLiteral("Тема, приватность и уведомления вернутся к значениям по умолчанию. Профиль и аккаунт останутся на месте.")),
                          L(QStringLiteral("Сбросить"))))
        return;
    Store::instance().resetSettings();
    emit notify(L(QStringLiteral("Настройки сброшены")));
    QTimer::singleShot(0, this, [this] {
        refreshPage();
    });
}

void SettingsPage::eraseData()
{
    if (!Dialogs::confirm(this, L(QStringLiteral("Удалить все локальные данные?")),
                          L(QStringLiteral("Будут удалены аккаунты, профиль, голоса, избранное и настройки на этом компьютере. Это действие нельзя отменить.")),
                          L(QStringLiteral("Удалить всё"))))
        return;
    Store::instance().eraseAllData();
    emit dataErased();
}

void SettingsPage::refreshThemeChecks()
{
    for (const auto &entry : m_themeButtons) {
        if (entry.second)
            entry.second->setChecked(entry.first == Theme::currentId());
    }
}
