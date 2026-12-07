#include "Pages.h"
#include "Dialogs.h"
#include "I18n.h"
#include "Theme.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QVBoxLayout>

namespace
{
void addPageFooter(QVBoxLayout *body, QWidget *parent)
{
    body->addSpacing(4);
    body->addWidget(makeFooter(parent));
}

QWidget *emptyBox(const QString &text, QWidget *parent)
{
    auto *frame = new QFrame(parent);
    frame->setObjectName(QStringLiteral("CardAlt"));
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(20, 22, 20, 22);
    auto *label = new QLabel(text, frame);
    label->setObjectName(QStringLiteral("Muted"));
    label->setAlignment(Qt::AlignCenter);
    label->setWordWrap(true);
    layout->addWidget(label);
    return frame;
}

QFrame *chatBubble(const MessageEntry &message, QWidget *parent)
{
    auto *bubble = new QFrame(parent);
    bubble->setObjectName(QStringLiteral("ChatBubble"));
    bubble->setProperty("outgoing", message.fromMe);
    bubble->setMaximumWidth(520);
    auto *layout = new QVBoxLayout(bubble);
    layout->setContentsMargins(12, 8, 12, 6);
    layout->setSpacing(2);

    auto *text = new QLabel(L(message.text), bubble);
    text->setWordWrap(true);
    text->setTextFormat(Qt::PlainText);
    text->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(text);

    auto *time = new QLabel(message.time, bubble);
    time->setObjectName(QStringLiteral("BubbleTime"));
    time->setAlignment(message.fromMe ? Qt::AlignRight : Qt::AlignLeft);
    layout->addWidget(time);
    return bubble;
}
} // namespace

MessagesPage::MessagesPage(QWidget *parent)
    : PageBase(parent)
{
    refreshPage();
}

void MessagesPage::openThreadFor(const QString &personId)
{
    for (const auto &thread : Store::instance().threads()) {
        if (thread.personId == personId) {
            m_threadId = thread.id;
            break;
        }
    }
    refreshPage();
}

void MessagesPage::rebuild()
{
    auto *view = body();
    clearLayout(view);
    Store &store = Store::instance();
    const auto threads = store.threads();

    if (m_threadId.isEmpty() && !threads.isEmpty()) {
        m_threadId = threads.first().id;
        for (const auto &thread : threads) {
            if (thread.unread > 0) {
                m_threadId = thread.id;
                break;
            }
        }
    }

    view->addWidget(makePageHeader(L(QStringLiteral("Сообщения")),
                                   L(QStringLiteral("Личные диалоги сохраняются на этом компьютере. Сервер пока не подключён.")),
                                   this));

    if (threads.isEmpty()) {
        view->addWidget(emptyBox(L(QStringLiteral("Диалогов пока нет.")), this));
        addPageFooter(view, this);
        return;
    }

    const ThreadInfo current = store.thread(m_threadId);
    store.markThreadRead(m_threadId);

    auto *columns = new QWidget(this);
    auto *columnsLayout = new QHBoxLayout(columns);
    columnsLayout->setContentsMargins(0, 0, 0, 0);
    columnsLayout->setSpacing(12);

    auto *dialogs = makeCard(columns);
    dialogs->setFixedWidth(310);
    auto *dialogsLayout = new QVBoxLayout(dialogs);
    dialogsLayout->setContentsMargins(0, 0, 0, 0);
    dialogsLayout->setSpacing(0);
    auto *dialogsTitle = new QLabel(L(QStringLiteral("Диалоги")), dialogs);
    dialogsTitle->setObjectName(QStringLiteral("H3"));
    dialogsTitle->setContentsMargins(12, 10, 12, 6);
    dialogsLayout->addWidget(dialogsTitle);

    for (const auto &thread : threads) {
        auto *button = new QPushButton(dialogs);
        button->setCheckable(true);
        button->setChecked(thread.id == m_threadId);
        button->setCursor(Qt::PointingHandCursor);
        button->setIcon(QIcon(avatarPixmap(thread.color, thread.face, 36)));
        button->setIconSize(QSize(36, 36));
        QString preview = thread.messages.isEmpty() ? QString() : L(thread.messages.last().text);
        if (preview.size() > 34)
            preview = preview.left(31) + QStringLiteral("...");
        QString text = thread.name + QStringLiteral("\n") + preview;
        if (thread.unread > 0)
            text += QStringLiteral("  (%1)").arg(thread.unread);
        button->setText(text);
        button->setMinimumHeight(58);
        button->setStyleSheet(QStringLiteral("QPushButton { background: transparent; border: none; border-bottom: 1px solid %1; text-align: left; padding: 7px 9px; } QPushButton:hover { background: %2; } QPushButton:checked { background: %2; border-left: 3px solid %3; }")
                                  .arg(Theme::palette().border.name(), Theme::palette().surfaceAlt.name(), Theme::palette().primary.name()));
        dialogsLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, id = thread.id] {
            m_threadId = id;
            refreshPage();
        });
    }
    dialogsLayout->addStretch(1);
    columnsLayout->addWidget(dialogs);

    auto *chat = makeCard(columns);
    auto *chatLayout = new QVBoxLayout(chat);
    chatLayout->setContentsMargins(14, 12, 14, 12);
    chatLayout->setSpacing(9);

    auto *chatHeader = new QHBoxLayout;
    chatHeader->setSpacing(9);
    auto *avatar = new AvatarWidget(current.color, current.face, 42, chat);
    bool chatOnline = false;
    for (const auto &person : store.allPeople()) {
        if (person.id == current.personId) {
            chatOnline = person.online;
            break;
        }
    }
    avatar->setOnline(chatOnline);
    chatHeader->addWidget(avatar);
    auto *headTexts = new QVBoxLayout;
    headTexts->setSpacing(0);
    auto *name = new QLabel(current.name, chat);
    name->setObjectName(QStringLiteral("H3"));
    name->setTextFormat(Qt::PlainText);
    headTexts->addWidget(name);
    auto *status = new QLabel(L(current.status), chat);
    status->setObjectName(QStringLiteral("Small"));
    headTexts->addWidget(status);
    chatHeader->addLayout(headTexts, 1);
    chatLayout->addLayout(chatHeader);

    auto *scroll = new QScrollArea(chat);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMinimumHeight(410);
    auto *messagesHost = new QWidget(scroll);
    messagesHost->setObjectName(QStringLiteral("PageCanvas"));
    auto *messagesLayout = new QVBoxLayout(messagesHost);
    messagesLayout->setContentsMargins(2, 2, 2, 2);
    messagesLayout->setSpacing(8);
    for (const auto &message : current.messages) {
        auto *row = new QHBoxLayout;
        if (message.fromMe) {
            row->addStretch(1);
            row->addWidget(chatBubble(message, messagesHost));
        } else {
            row->addWidget(chatBubble(message, messagesHost));
            row->addStretch(1);
        }
        messagesLayout->addLayout(row);
    }
    messagesLayout->addStretch(1);
    scroll->setWidget(messagesHost);
    chatLayout->addWidget(scroll, 1);

    auto *inputRow = new QHBoxLayout;
    inputRow->setSpacing(7);
    auto *input = new QLineEdit(chat);
    input->setPlaceholderText(L(QStringLiteral("Напишите сообщение...")));
    input->setMinimumHeight(34);
    inputRow->addWidget(input, 1);
    auto *send = makeButton(L(QStringLiteral("Отправить")), QStringLiteral("green"), chat);
    send->setIcon(glyphIcon(Glyph::Send, QColor("#FFFFFF"), 15));
    send->setIconSize(QSize(15, 15));
    inputRow->addWidget(send);
    chatLayout->addLayout(inputRow);

    const QString threadId = current.id;
    auto sendMessage = [this, input, threadId] {
        const QString text = input->text();
        if (text.trimmed().isEmpty())
            return;
        Store::instance().sendMessage(threadId, text);
        refreshPage();
    };
    connect(send, &QPushButton::clicked, this, sendMessage);
    connect(input, &QLineEdit::returnPressed, this, sendMessage);

    columnsLayout->addWidget(chat, 1);
    view->addWidget(columns);

    QTimer::singleShot(0, scroll, [scroll] {
        scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());
    });
    input->setFocus();

    addPageFooter(view, this);
}

AvatarPage::AvatarPage(QWidget *parent)
    : PageBase(parent)
{
    connect(&Store::instance(), &Store::equipmentChanged, this, [this] { scheduleRefresh(); });
    refreshPage();
}

void AvatarPage::rebuild()
{
    auto *view = body();
    clearLayout(view);
    Store &store = Store::instance();
    const UserProfile &profile = store.profile();

    view->addWidget(makePageHeader(QStringLiteral("Avatar"),
                                   L(QStringLiteral("Примерьте предметы из демо-каталога. Экипировка сохраняется локально.")),
                                   this));

    auto *row = new QWidget(this);
    auto *rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(0, 0, 0, 0);
    rowLayout->setSpacing(12);

    auto *preview = makeCard(row);
    preview->setFixedWidth(330);
    auto *previewLayout = new QVBoxLayout(preview);
    previewLayout->setContentsMargins(20, 18, 20, 18);
    previewLayout->setSpacing(8);

    auto *avatar = new AvatarWidget(profile.avatarColor, profile.face, 190, preview);
    avatar->setEquipment(store.equippedItems());
    previewLayout->addWidget(avatar, 0, Qt::AlignHCenter);
    auto *name = new QLabel(profile.displayName, preview);
    name->setObjectName(QStringLiteral("H2"));
    name->setAlignment(Qt::AlignHCenter);
    name->setTextFormat(Qt::PlainText);
    previewLayout->addWidget(name);
    auto *username = new QLabel(QStringLiteral("@%1").arg(profile.username), preview);
    username->setObjectName(QStringLiteral("Muted"));
    username->setAlignment(Qt::AlignHCenter);
    previewLayout->addWidget(username);

    auto *slotsTitle = new QLabel(L(QStringLiteral("Надето")), preview);
    slotsTitle->setObjectName(QStringLiteral("H3"));
    previewLayout->addWidget(slotsTitle);

    const QVector<QPair<QString, QString>> slotList = {
        {QStringLiteral("hat"), L(QStringLiteral("Головной убор"))},
        {QStringLiteral("back"), L(QStringLiteral("Спина"))},
        {QStringLiteral("hand"), L(QStringLiteral("Рука"))}
    };
    for (const auto &slot : slotList) {
        QString equippedName = L(QStringLiteral("Пусто"));
        for (const auto &item : store.catalog()) {
            if (item.slot == slot.first && store.isEquipped(item.id)) {
                equippedName = L(item.name);
                break;
            }
        }
        auto *line = new QLabel(QStringLiteral("%1: %2").arg(slot.second, equippedName), preview);
        line->setObjectName(QStringLiteral("Small"));
        previewLayout->addWidget(line);
    }

    auto *clear = makeButton(L(QStringLiteral("Снять всё")), QStringLiteral("ghost"), preview);
    previewLayout->addWidget(clear, 0, Qt::AlignLeft);
    connect(clear, &QPushButton::clicked, this, [] {
        const auto equipped = Store::instance().equippedItems();
        for (const QString &id : equipped)
            Store::instance().toggleEquip(id);
    });
    previewLayout->addStretch(1);
    rowLayout->addWidget(preview);

    auto *wardrobe = makeCard(row);
    auto *wardrobeLayout = new QVBoxLayout(wardrobe);
    wardrobeLayout->setContentsMargins(16, 14, 16, 16);
    wardrobeLayout->setSpacing(10);
    auto *wardrobeTitle = new QLabel(L(QStringLiteral("Гардероб")), wardrobe);
    wardrobeTitle->setObjectName(QStringLiteral("H2"));
    wardrobeLayout->addWidget(wardrobeTitle);
    auto *wardrobeSub = new QLabel(L(QStringLiteral("Все предметы — демонстрационные. Покупка за Robux пока недоступна.")), wardrobe);
    wardrobeSub->setObjectName(QStringLiteral("Muted"));
    wardrobeSub->setWordWrap(true);
    wardrobeLayout->addWidget(wardrobeSub);

    auto *gridHost = new QWidget(wardrobe);
    auto *grid = new FlowLayout(gridHost, 0, 10, 10);
    for (const auto &item : store.catalog()) {
        auto *card = new CatalogCard(item, gridHost);
        connect(card, &CatalogCard::buyRequested, this, [this](const QString &) {
            Dialogs::robux(this);
        });
        grid->addWidget(card);
    }
    wardrobeLayout->addWidget(gridHost);
    wardrobeLayout->addStretch(1);
    rowLayout->addWidget(wardrobe, 1);

    view->addWidget(row);
    addPageFooter(view, this);
}

GroupsPage::GroupsPage(QWidget *parent)
    : PageBase(parent)
{
    connect(&Store::instance(), &Store::groupsChanged, this, [this] { scheduleRefresh(); });
    refreshPage();
}

void GroupsPage::rebuild()
{
    auto *view = body();
    clearLayout(view);
    Store &store = Store::instance();

    view->addWidget(makePageHeader(L(QStringLiteral("Группы")),
                                   L(QStringLiteral("Сообщества BloxBack. Вступайте и выходите — состояние сохраняется.")),
                                   this));

    auto *tools = new QWidget(this);
    auto *toolsLayout = new QHBoxLayout(tools);
    toolsLayout->setContentsMargins(0, 0, 0, 0);
    toolsLayout->setSpacing(8);
    auto *search = new QLineEdit(tools);
    search->setPlaceholderText(L(QStringLiteral("Поиск групп")));
    search->setText(m_query);
    search->setFixedWidth(300);
    search->setClearButtonEnabled(true);
    search->addAction(glyphIcon(Glyph::Search, Theme::palette().muted, 15), QLineEdit::LeadingPosition);
    toolsLayout->addWidget(search);
    auto *find = makeButton(L(QStringLiteral("Найти")), QStringLiteral("primary"), tools);
    toolsLayout->addWidget(find);
    auto *count = new QLabel(L(QStringLiteral("Групп: %1")).arg(store.groups().size()), tools);
    count->setObjectName(QStringLiteral("Muted"));
    toolsLayout->addWidget(count);
    toolsLayout->addStretch(1);
    view->addWidget(tools);
    auto applySearch = [this, search] {
        m_query = search->text();
        QTimer::singleShot(0, this, [this] { refreshPage(); });
    };
    connect(find, &QPushButton::clicked, this, applySearch);
    connect(search, &QLineEdit::returnPressed, this, applySearch);

    auto *gridHost = new QWidget(this);
    auto *grid = new FlowLayout(gridHost, 0, 12, 12);
    int shown = 0;
    for (const auto &group : store.groups()) {
        if (!m_query.trimmed().isEmpty()
            && !group.name.contains(m_query.trimmed(), Qt::CaseInsensitive)
            && !L(group.description).contains(m_query.trimmed(), Qt::CaseInsensitive)) {
            continue;
        }
        auto *card = new QFrame(gridHost);
        card->setObjectName(QStringLiteral("GroupCard"));
        card->setFixedWidth(360);
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        auto *stripe = new QFrame(card);
        stripe->setFixedHeight(8);
        stripe->setStyleSheet(QStringLiteral("background: %1; border: none; border-top-left-radius: 3px; border-top-right-radius: 3px;").arg(group.color.name()));
        layout->addWidget(stripe);

        auto *content = new QWidget(card);
        auto *contentLayout = new QVBoxLayout(content);
        contentLayout->setContentsMargins(14, 11, 14, 13);
        contentLayout->setSpacing(5);
        auto *name = new QLabel(group.name, content);
        name->setObjectName(QStringLiteral("H3"));
        contentLayout->addWidget(name);
        auto *category = new QLabel(L(group.category), content);
        category->setObjectName(QStringLiteral("Badge"));
        contentLayout->addWidget(category, 0, Qt::AlignLeft);
        auto *description = new QLabel(L(group.description), content);
        description->setObjectName(QStringLiteral("Muted"));
        description->setWordWrap(true);
        contentLayout->addWidget(description);
        auto *members = new QLabel(L(QStringLiteral("%1 участников")).arg(formatCount(group.members)), content);
        members->setObjectName(QStringLiteral("Small"));
        contentLayout->addWidget(members);
        auto *join = makeButton(group.joined ? L(QStringLiteral("Покинуть")) : L(QStringLiteral("Вступить")),
                                group.joined ? QStringLiteral("ghost") : QStringLiteral("primary"), content);
        contentLayout->addWidget(join, 0, Qt::AlignLeft);
        connect(join, &QPushButton::clicked, this, [this, group] {
            Store::instance().toggleGroup(group.id);
            emit notify(group.joined ? L(QStringLiteral("Вы вышли из группы %1")).arg(group.name)
                                     : L(QStringLiteral("Вы вступили в группу %1")).arg(group.name));
        });
        layout->addWidget(content);
        grid->addWidget(card);
        ++shown;
    }
    if (shown == 0)
        view->addWidget(emptyBox(L(QStringLiteral("Группы не найдены.")), this));
    else
        view->addWidget(gridHost);

    addPageFooter(view, this);
}

NotificationsPage::NotificationsPage(QWidget *parent)
    : PageBase(parent)
{
    connect(&Store::instance(), &Store::notificationsChanged, this, [this] { scheduleRefresh(); });
    refreshPage();
}

void NotificationsPage::rebuild()
{
    auto *view = body();
    clearLayout(view);
    Store &store = Store::instance();

    auto *headerRow = new QWidget(this);
    auto *headerLayout = new QHBoxLayout(headerRow);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(10);
    headerLayout->addWidget(makePageHeader(L(QStringLiteral("Уведомления")),
                                           L(QStringLiteral("События клиента и заявки. Отметки о прочтении сохраняются.")),
                                           headerRow), 1);
    auto *markAll = makeButton(L(QStringLiteral("Прочитать все")), QStringLiteral("ghost"), headerRow);
    headerLayout->addWidget(markAll, 0, Qt::AlignBottom);
    connect(markAll, &QPushButton::clicked, this, [] {
        Store::instance().markAllNotificationsRead();
    });
    view->addWidget(headerRow);

    if (store.notifications().isEmpty()) {
        view->addWidget(emptyBox(L(QStringLiteral("Уведомлений пока нет.")), this));
        addPageFooter(view, this);
        return;
    }

    for (const auto &notification : store.notifications()) {
        auto *row = new QFrame(this);
        row->setObjectName(QStringLiteral("NotificationRow"));
        row->setProperty("unread", notification.unread);
        auto *layout = new QHBoxLayout(row);
        layout->setContentsMargins(12, 10, 12, 10);
        layout->setSpacing(11);

        auto *icon = new QLabel(row);
        const Glyph glyph = notification.route == QStringLiteral("friends") ? Glyph::UserPlus
                                                                            : (notification.route == QStringLiteral("settings") ? Glyph::Info : Glyph::Bell);
        icon->setPixmap(glyphPixmap(glyph, notification.unread ? Theme::palette().primary : Theme::palette().muted, 24));
        icon->setFixedSize(24, 24);
        layout->addWidget(icon);

        auto *texts = new QVBoxLayout;
        texts->setSpacing(1);
        auto *title = new QLabel(L(notification.title), row);
        title->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 14px;"));
        texts->addWidget(title);
        auto *text = new QLabel(L(notification.text), row);
        text->setObjectName(QStringLiteral("Small"));
        text->setWordWrap(true);
        texts->addWidget(text);
        auto *time = new QLabel(L(notification.time), row);
        time->setObjectName(QStringLiteral("Tiny"));
        texts->addWidget(time);
        layout->addLayout(texts, 1);

        auto *open = makeButton(L(QStringLiteral("Открыть")), notification.unread ? QStringLiteral("primary") : QStringLiteral("ghost"), row);
        open->setProperty("size", QStringLiteral("small"));
        layout->addWidget(open);
        connect(open, &QPushButton::clicked, this, [this, notification] {
            Store::instance().markNotificationRead(notification.id);
            emit navigateTo(notification.route, notification.arg);
        });
        view->addWidget(row);
    }

    addPageFooter(view, this);
}
