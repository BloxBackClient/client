#include "Pages.h"
#include "Dialogs.h"
#include "Theme.h"

#include <QApplication>
#include <QButtonGroup>
#include <QClipboard>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QStringList>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>

namespace
{
QWidget *statBlock(const QString &value, const QString &caption, QWidget *parent)
{
    auto *block = new QWidget(parent);
    auto *layout = new QVBoxLayout(block);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(1);

    auto *valueLabel = new QLabel(value, block);
    valueLabel->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: bold;"));
    layout->addWidget(valueLabel);

    auto *captionLabel = new QLabel(caption, block);
    captionLabel->setObjectName(QStringLiteral("Small"));
    layout->addWidget(captionLabel);
    return block;
}

QWidget *emptyState(const QString &text, QWidget *parent)
{
    auto *frame = new QFrame(parent);
    frame->setObjectName(QStringLiteral("CardAlt"));
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(20, 22, 20, 22);
    layout->setSpacing(4);

    auto *label = new QLabel(text, frame);
    label->setObjectName(QStringLiteral("Muted"));
    label->setAlignment(Qt::AlignCenter);
    label->setWordWrap(true);
    layout->addWidget(label);
    return frame;
}

void addFooter(QVBoxLayout *body, QWidget *parent)
{
    body->addSpacing(4);
    body->addWidget(makeFooter(parent));
}

QWidget *placeGrid(const QVector<Place> &places, QObject *context,
                   const std::function<void(const QString &)> &open, bool compact = false)
{
    auto *host = new QWidget;
    auto *flow = new FlowLayout(host, 0, 12, 12);
    for (const auto &place : places) {
        auto *card = new PlaceCard(place, compact, host);
        QObject::connect(card, &PlaceCard::opened, context, [open](const QString &id) {
            open(id);
        });
        flow->addWidget(card);
    }
    return host;
}

QPushButton *chipButton(const QString &text, bool checked, QWidget *parent)
{
    auto *button = new QPushButton(text, parent);
    button->setProperty("variant", QStringLiteral("chip"));
    button->setCheckable(true);
    button->setChecked(checked);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QString percentText(int likes, int dislikes)
{
    const int total = likes + dislikes;
    if (total <= 0)
        return QStringLiteral("Пока нет оценок");
    return QStringLiteral("%1% положительных оценок").arg(qRound(likes * 100.0 / total));
}
} // namespace

HomePage::HomePage(QWidget *parent)
    : PageBase(parent)
{
    connect(&Store::instance(), &Store::profileChanged, this, [this] { scheduleRefresh(); });
    connect(&Store::instance(), &Store::friendsChanged, this, [this] { scheduleRefresh(); });
    connect(&Store::instance(), &Store::settingsChanged, this, [this] { scheduleRefresh(); });
    refreshPage();
}

void HomePage::rebuild()
{
    auto *view = body();
    clearLayout(view);
    Store &store = Store::instance();
    const UserProfile &profile = store.profile();

    auto *greeting = makeCard(this);
    auto *greetingLayout = new QHBoxLayout(greeting);
    greetingLayout->setContentsMargins(20, 18, 20, 18);
    greetingLayout->setSpacing(16);

    auto *avatar = new AvatarWidget(profile.avatarColor, profile.face, 78, greeting);
    avatar->setOnline(true);
    greetingLayout->addWidget(avatar);

    auto *greetingText = new QVBoxLayout;
    greetingText->setSpacing(3);
    auto *hello = new QLabel(QStringLiteral("Привет, %1!").arg(profile.displayName), greeting);
    hello->setObjectName(QStringLiteral("H1"));
    hello->setTextFormat(Qt::PlainText);
    greetingText->addWidget(hello);
    auto *welcome = new QLabel(QStringLiteral("Добро пожаловать в BloxBack — клиент в раннем доступе."), greeting);
    welcome->setObjectName(QStringLiteral("Muted"));
    greetingText->addWidget(welcome);
    auto *meta = new QLabel(QStringLiteral("Друзей: %1 · В избранном: %2 · Сборка: %3")
                                .arg(store.friends().size())
                                .arg(store.favoritesCount())
                                .arg(Store::versionLabel()),
                            greeting);
    meta->setObjectName(QStringLiteral("Small"));
    greetingText->addWidget(meta);
    greetingLayout->addLayout(greetingText, 1);

    auto *profileButton = makeButton(QStringLiteral("Мой профиль"), QStringLiteral("ghost"), greeting);
    greetingLayout->addWidget(profileButton, 0, Qt::AlignVCenter);
    connect(profileButton, &QPushButton::clicked, this, &HomePage::openProfile);
    view->addWidget(greeting);

    auto *demo = new QFrame(this);
    demo->setObjectName(QStringLiteral("DemoBanner"));
    auto *demoLayout = new QHBoxLayout(demo);
    demoLayout->setContentsMargins(16, 12, 16, 12);
    demoLayout->setSpacing(12);

    auto *demoIcon = new QLabel(demo);
    demoIcon->setPixmap(glyphPixmap(Glyph::Star, Theme::palette().accent, 24));
    demoIcon->setFixedSize(24, 24);
    demoLayout->addWidget(demoIcon);

    auto *demoText = new QVBoxLayout;
    demoText->setSpacing(1);
    auto *demoTitle = new QLabel(QStringLiteral("Демо-плейс уже внутри"), demo);
    demoTitle->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 15px;"));
    demoText->addWidget(demoTitle);
    auto *demoSub = new QLabel(QStringLiteral("BloxBack Demo Island — витрина клиента. Посмотрите демо-сцену и оцените плейс."), demo);
    demoSub->setObjectName(QStringLiteral("Muted"));
    demoSub->setWordWrap(true);
    demoText->addWidget(demoSub);
    demoLayout->addLayout(demoText, 1);

    auto *demoInfo = makeButton(QStringLiteral("Подробнее"), QStringLiteral("ghost"), demo);
    demoInfo->setProperty("size", QStringLiteral("small"));
    demoLayout->addWidget(demoInfo);
    connect(demoInfo, &QPushButton::clicked, this, &HomePage::demoInfo);

    auto *demoOpen = makeButton(QStringLiteral("Открыть демо"), QStringLiteral("primary"), demo);
    demoOpen->setProperty("size", QStringLiteral("small"));
    demoLayout->addWidget(demoOpen);
    connect(demoOpen, &QPushButton::clicked, this, [this] {
        emit openPlace(QStringLiteral("demo"));
    });
    view->addWidget(demo);

    const auto friends = store.friends();
    view->addWidget(makeSectionHeader(QStringLiteral("Друзья (%1)").arg(friends.size()),
                                      QStringLiteral("Все"), this, [this] {
                                          emit openFriends();
                                      }));

    if (friends.isEmpty()) {
        view->addWidget(emptyState(QStringLiteral("Здесь появятся ваши друзья. Пока список пуст."), this));
    } else {
        auto *rowWidget = new QWidget(this);
        auto *row = new QHBoxLayout(rowWidget);
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(12);
        int count = 0;
        for (const auto &person : friends) {
            if (count++ >= 5)
                break;
            auto *tile = new FriendTile(person, rowWidget);
            connect(tile, &FriendTile::clicked, this, [this, person] {
                Dialogs::person(this, person);
            });
            row->addWidget(tile);
        }
        row->addStretch(1);
        view->addWidget(rowWidget);
    }

    view->addWidget(makeSectionHeader(QStringLiteral("Недавно играли"), QString(), this));
    const QStringList recentIds = {QStringLiteral("demo"), QStringLiteral("obby"), QStringLiteral("kart"),
                                   QStringLiteral("city"), QStringLiteral("bunny"), QStringLiteral("prison")};
    QVector<Place> recent;
    for (const QString &id : recentIds)
        recent.append(store.place(id));
    view->addWidget(placeGrid(recent, this, [this](const QString &id) {
        emit openPlace(id);
    }));

    if (store.setting(QStringLiteral("showActivity"), true).toBool()) {
        view->addWidget(makeSectionHeader(QStringLiteral("Активность друзей"), QStringLiteral("Все"), this, [this] {
            emit openFriends();
        }));

        auto *activityWidget = new QWidget(this);
        auto *activityLayout = new QHBoxLayout(activityWidget);
        activityLayout->setContentsMargins(0, 0, 0, 0);
        activityLayout->setSpacing(12);
        int count = 0;
        for (const auto &entry : store.activity()) {
            if (count++ >= 4)
                break;
            const Place place = store.place(entry.placeId);
            auto *card = new QFrame(activityWidget);
            card->setObjectName(QStringLiteral("CardAlt"));
            auto *layout = new QHBoxLayout(card);
            layout->setContentsMargins(12, 10, 12, 10);
            layout->setSpacing(9);

            auto *avatar = new AvatarWidget(entry.color, entry.face, 36, card);
            layout->addWidget(avatar);

            auto *texts = new QVBoxLayout;
            texts->setSpacing(1);
            auto *headline = new QLabel(QStringLiteral("%1 %2").arg(entry.friendName, entry.action), card);
            headline->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 12px;"));
            texts->addWidget(headline);
            auto *placeName = new QLabel(place.title, card);
            placeName->setObjectName(QStringLiteral("Small"));
            texts->addWidget(placeName);
            auto *time = new QLabel(entry.time, card);
            time->setObjectName(QStringLiteral("Tiny"));
            texts->addWidget(time);
            layout->addLayout(texts, 1);

            auto *thumb = new Thumbnail(place.image, card);
            thumb->setFixedSize(84, 48);
            layout->addWidget(thumb);
            activityLayout->addWidget(card, 1);
        }
        activityLayout->addStretch(1);
        view->addWidget(activityWidget);
    }

    view->addWidget(makeSectionHeader(QStringLiteral("Популярно сейчас"), QStringLiteral("Все игры"), this, [this] {
        emit openGames();
    }));
    view->addWidget(placeGrid(store.sortedPlaces(QStringLiteral("popular")).mid(0, 6), this, [this](const QString &id) {
        emit openPlace(id);
    }));
    addFooter(view, this);
}

GamesPage::GamesPage(QWidget *parent)
    : PageBase(parent)
{
    refreshPage();
}

void GamesPage::setFilter(const QString &filter)
{
    m_filter = filter;
    refreshPage();
}

void GamesPage::rebuild()
{
    auto *view = body();
    clearLayout(view);
    Store &store = Store::instance();

    view->addWidget(makePageHeader(QStringLiteral("Games"),
                                   QStringLiteral("Каталог плейсов BloxBack. Все данные и обложки — демонстрационные."),
                                   this));

    auto *filters = new QWidget(this);
    auto *filterLayout = new QHBoxLayout(filters);
    filterLayout->setContentsMargins(0, 0, 0, 0);
    filterLayout->setSpacing(8);

    const QVector<QPair<QString, QString>> items = {
        {QStringLiteral("all"), QStringLiteral("Все")},
        {QStringLiteral("popular"), QStringLiteral("Популярное")},
        {QStringLiteral("top"), QStringLiteral("Топ рейтинг")},
        {QStringLiteral("new"), QStringLiteral("Новое")},
        {QStringLiteral("demo"), QStringLiteral("Демо")}
    };

    auto *group = new QButtonGroup(filters);
    group->setExclusive(true);
    for (const auto &item : items) {
        auto *button = chipButton(item.second, m_filter == item.first, filters);
        filterLayout->addWidget(button);
        group->addButton(button);
        connect(button, &QPushButton::clicked, this, [this, key = item.first] {
            m_filter = key;
            scheduleRefresh();
        });
    }
    filterLayout->addStretch(1);
    view->addWidget(filters);

    const QVector<Place> places = store.sortedPlaces(m_filter);
    auto *count = new QLabel(QStringLiteral("Найдено плейсов: %1").arg(places.size()), this);
    count->setObjectName(QStringLiteral("Muted"));
    view->addWidget(count);

    if (places.isEmpty())
        view->addWidget(emptyState(QStringLiteral("В этой подборке пока нет плейсов."), this));
    else
        view->addWidget(placeGrid(places, this, [this](const QString &id) {
            emit openPlace(id);
        }));

    addFooter(view, this);
}

SearchPage::SearchPage(QWidget *parent)
    : PageBase(parent)
{
    connect(&Store::instance(), &Store::friendsChanged, this, [this] { scheduleRefresh(); });
    refreshPage();
}

void SearchPage::search(const QString &query)
{
    m_query = query;
    refreshPage();
}

void SearchPage::rebuild()
{
    auto *view = body();
    clearLayout(view);
    Store &store = Store::instance();

    const QString query = m_query.trimmed();
    view->addWidget(makePageHeader(QStringLiteral("Поиск"),
                                   query.isEmpty() ? QStringLiteral("Все плейсы и люди BloxBack")
                                                   : QStringLiteral("Результаты по запросу «%1»").arg(query),
                                   this));

    QVector<Place> places = query.isEmpty() ? store.places() : store.searchPlaces(query);
    QVector<Person> people = query.isEmpty() ? store.allPeople() : store.searchPeople(query);

    view->addWidget(makeSectionHeader(QStringLiteral("Плейсы (%1)").arg(places.size()), QString(), this));
    if (places.isEmpty()) {
        view->addWidget(emptyState(QStringLiteral("Плейсы не найдены. Попробуйте другое название, жанр или автора."), this));
    } else {
        view->addWidget(placeGrid(places.mid(0, 6), this, [this](const QString &id) {
            emit openPlace(id);
        }));
    }

    view->addWidget(makeSectionHeader(QStringLiteral("Друзья и люди (%1)").arg(people.size()), QString(), this));
    if (people.isEmpty()) {
        view->addWidget(emptyState(QStringLiteral("Никого не нашли. Проверьте написание имени."), this));
    } else {
        for (const auto &person : people) {
            auto *row = new QFrame(this);
            row->setObjectName(QStringLiteral("Card"));
            auto *layout = new QHBoxLayout(row);
            layout->setContentsMargins(12, 10, 12, 10);
            layout->setSpacing(10);

            auto *avatar = new AvatarWidget(person.color, person.face, 42, row);
            avatar->setOnline(person.online);
            layout->addWidget(avatar);

            auto *texts = new QVBoxLayout;
            texts->setSpacing(1);
            auto *name = new QLabel(person.name, row);
            name->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 14px;"));
            name->setTextFormat(Qt::PlainText);
            texts->addWidget(name);
            auto *status = new QLabel(person.status, row);
            status->setObjectName(QStringLiteral("Small"));
            texts->addWidget(status);
            layout->addLayout(texts, 1);

            auto *openProfile = makeButton(QStringLiteral("Профиль"), QStringLiteral("ghost"), row);
            openProfile->setProperty("size", QStringLiteral("small"));
            layout->addWidget(openProfile);
            connect(openProfile, &QPushButton::clicked, this, [this, person] {
                Dialogs::person(this, person);
            });

            if (person.kind == QStringLiteral("suggested")) {
                auto *add = makeButton(QStringLiteral("Добавить"), QStringLiteral("primary"), row);
                add->setProperty("size", QStringLiteral("small"));
                layout->addWidget(add);
                connect(add, &QPushButton::clicked, this, [person] {
                    Store::instance().addFriend(person.id);
                });
            } else if (person.kind == QStringLiteral("request")) {
                auto *accept = makeButton(QStringLiteral("Принять"), QStringLiteral("green"), row);
                accept->setProperty("size", QStringLiteral("small"));
                layout->addWidget(accept);
                connect(accept, &QPushButton::clicked, this, [person] {
                    Store::instance().acceptRequest(person.id);
                });
            }

            view->addWidget(row);
        }
    }
    addFooter(view, this);
}

PlacePage::PlacePage(QWidget *parent)
    : PageBase(parent)
{
    connect(&Store::instance(), &Store::votesChanged, this, [this](const QString &id) {
        if (id == m_placeId)
            refreshVotes();
    });
    connect(&Store::instance(), &Store::favoritesChanged, this, [this](const QString &id) {
        if (id == m_placeId && m_favoriteButton)
            m_favoriteButton->setText(Store::instance().isFavorite(m_placeId) ? QStringLiteral("В избранном")
                                                                            : QStringLiteral("В избранное"));
    });
    refreshPage();
}

void PlacePage::setPlaceId(const QString &placeId)
{
    m_placeId = placeId;
    refreshPage();
    if (verticalScrollBar())
        verticalScrollBar()->setValue(0);
}

QString PlacePage::placeId() const
{
    return m_placeId;
}

void PlacePage::refreshVotes()
{
    if (!m_likeButton || !m_dislikeButton)
        return;
    Store &store = Store::instance();
    m_likeButton->setText(formatCount(store.likes(m_placeId)));
    m_dislikeButton->setText(formatCount(store.dislikes(m_placeId)));
    m_likeButton->setChecked(store.myVote(m_placeId) > 0);
    m_dislikeButton->setChecked(store.myVote(m_placeId) < 0);
}

void PlacePage::rebuild()
{
    auto *view = body();
    clearLayout(view);
    m_likeButton = nullptr;
    m_dislikeButton = nullptr;
    m_favoriteButton = nullptr;

    Store &store = Store::instance();
    const Place place = store.place(m_placeId);

    auto *back = makeButton(QStringLiteral("Назад"), QStringLiteral("ghost"), this);
    back->setIcon(glyphIcon(Glyph::ChevronLeft, Theme::palette().muted, 14));
    back->setIconSize(QSize(14, 14));
    connect(back, &QPushButton::clicked, this, &PlacePage::backRequested);
    view->addWidget(back, 0, Qt::AlignLeft);

    if (place.id.isEmpty()) {
        view->addWidget(emptyState(QStringLiteral("Плейс не найден. Вернитесь в Games и выберите другой."), this));
        addFooter(view, this);
        return;
    }

    auto *hero = new QWidget(this);
    auto *heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(0, 0, 0, 0);
    heroLayout->setSpacing(18);

    auto *thumb = new Thumbnail(place.image, hero);
    thumb->setMinimumSize(420, 236);
    thumb->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    if (place.demo)
        thumb->setBadge(QStringLiteral("DEMO"));
    heroLayout->addWidget(thumb, 3);

    auto *info = makeCard(hero);
    info->setFixedWidth(390);
    auto *infoLayout = new QVBoxLayout(info);
    infoLayout->setContentsMargins(16, 14, 16, 16);
    infoLayout->setSpacing(7);

    auto *pills = new QHBoxLayout;
    pills->setSpacing(6);
    if (place.demo) {
        auto *demoPill = new QLabel(QStringLiteral("DEMO"), info);
        demoPill->setObjectName(QStringLiteral("DemoPill"));
        pills->addWidget(demoPill);
    }
    auto *genrePill = new QLabel(place.genre, info);
    genrePill->setObjectName(QStringLiteral("Badge"));
    pills->addWidget(genrePill);
    pills->addStretch(1);
    infoLayout->addLayout(pills);

    auto *title = new QLabel(place.title, info);
    title->setObjectName(QStringLiteral("H2"));
    title->setWordWrap(true);
    infoLayout->addWidget(title);

    auto *creator = new QLabel(QStringLiteral("от %1").arg(place.creator), info);
    creator->setObjectName(QStringLiteral("Muted"));
    infoLayout->addWidget(creator);

    auto *votes = new QHBoxLayout;
    votes->setSpacing(6);
    m_likeButton = new QPushButton(info);
    m_likeButton->setProperty("variant", QStringLiteral("vote"));
    m_likeButton->setCheckable(true);
    m_likeButton->setCursor(Qt::PointingHandCursor);
    m_likeButton->setIcon(glyphIcon(Glyph::ThumbUp, Theme::palette().muted, 14));
    m_likeButton->setIconSize(QSize(14, 14));
    m_likeButton->setToolTip(QStringLiteral("Нравится"));
    votes->addWidget(m_likeButton);
    connect(m_likeButton, &QPushButton::clicked, this, [this] {
        Store::instance().vote(m_placeId, 1);
    });

    m_dislikeButton = new QPushButton(info);
    m_dislikeButton->setProperty("variant", QStringLiteral("vote"));
    m_dislikeButton->setCheckable(true);
    m_dislikeButton->setCursor(Qt::PointingHandCursor);
    m_dislikeButton->setIcon(glyphIcon(Glyph::ThumbDown, Theme::palette().muted, 14));
    m_dislikeButton->setIconSize(QSize(14, 14));
    m_dislikeButton->setToolTip(QStringLiteral("Не нравится"));
    votes->addWidget(m_dislikeButton);
    connect(m_dislikeButton, &QPushButton::clicked, this, [this] {
        Store::instance().vote(m_placeId, -1);
    });

    auto *percent = new QLabel(percentText(store.likes(place.id), store.dislikes(place.id)), info);
    percent->setObjectName(QStringLiteral("Small"));
    votes->addWidget(percent);
    votes->addStretch(1);
    infoLayout->addLayout(votes);

    infoLayout->addWidget(makeDivider(info));

    auto *stats = new QGridLayout;
    stats->setContentsMargins(0, 0, 0, 0);
    stats->setHorizontalSpacing(10);
    stats->setVerticalSpacing(4);
    auto addStat = [&info, &stats](int row, const QString &caption, const QString &value) {
        auto *key = new QLabel(caption, info);
        key->setObjectName(QStringLiteral("Muted"));
        key->setStyleSheet(QStringLiteral("font-size: 12px;"));
        stats->addWidget(key, row, 0);
        auto *val = new QLabel(value, info);
        val->setStyleSheet(QStringLiteral("font-size: 12px; font-weight: bold;"));
        val->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        stats->addWidget(val, row, 1);
    };
    addStat(0, QStringLiteral("Играют сейчас"), QString::number(place.playing));
    addStat(1, QStringLiteral("Всего посещений"), formatCount(place.visits));
    addStat(2, QStringLiteral("В избранном"), formatCount(place.favorites));
    addStat(3, QStringLiteral("Обновлено"), place.updated);
    infoLayout->addLayout(stats);

    auto *play = makeButton(QStringLiteral("Играть"), QStringLiteral("green"), info);
    play->setProperty("size", QStringLiteral("large"));
    play->setIcon(glyphIcon(Glyph::Play, QColor("#FFFFFF"), 16));
    play->setIconSize(QSize(16, 16));
    infoLayout->addWidget(play);
    connect(play, &QPushButton::clicked, this, [this] {
        emit playRequested(m_placeId);
    });

    auto *secondary = new QHBoxLayout;
    secondary->setSpacing(6);
    m_favoriteButton = makeButton(store.isFavorite(place.id) ? QStringLiteral("В избранном")
                                                             : QStringLiteral("В избранное"),
                                  QStringLiteral("ghost"), info);
    m_favoriteButton->setIcon(glyphIcon(Glyph::Heart, Theme::palette().muted, 14));
    m_favoriteButton->setIconSize(QSize(14, 14));
    secondary->addWidget(m_favoriteButton);
    connect(m_favoriteButton, &QPushButton::clicked, this, [this] {
        const bool wasFavorite = Store::instance().isFavorite(m_placeId);
        Store::instance().toggleFavorite(m_placeId);
        emit notify(wasFavorite ? QStringLiteral("Убрано из избранного") : QStringLiteral("Добавлено в избранное"));
    });

    auto *share = makeButton(QStringLiteral("Поделиться"), QStringLiteral("ghost"), info);
    share->setIcon(glyphIcon(Glyph::External, Theme::palette().muted, 14));
    share->setIconSize(QSize(14, 14));
    secondary->addWidget(share);
    connect(share, &QPushButton::clicked, this, [this] {
        QApplication::clipboard()->setText(QStringLiteral("https://bloxback.local/place/%1").arg(m_placeId));
        emit notify(QStringLiteral("Ссылка на плейс скопирована"));
    });
    secondary->addStretch(1);
    infoLayout->addLayout(secondary);

    if (place.demo) {
        auto *demoNote = new QLabel(QStringLiteral("Это демо-плейс: движок не подключён, запуск показывает демо-сцену."), info);
        demoNote->setObjectName(QStringLiteral("Small"));
        demoNote->setWordWrap(true);
        infoLayout->addWidget(demoNote);
    }
    infoLayout->addStretch(1);

    heroLayout->addWidget(info, 0);
    view->addWidget(hero);
    refreshVotes();

    auto *description = makeCard(this);
    auto *descriptionLayout = new QVBoxLayout(description);
    descriptionLayout->setContentsMargins(18, 16, 18, 18);
    descriptionLayout->setSpacing(6);
    auto *aboutTitle = new QLabel(QStringLiteral("Об этом плейсе"), description);
    aboutTitle->setObjectName(QStringLiteral("H3"));
    descriptionLayout->addWidget(aboutTitle);
    auto *about = new QLabel(place.description, description);
    about->setObjectName(QStringLiteral("Muted"));
    about->setTextFormat(Qt::PlainText);
    about->setWordWrap(true);
    about->setTextInteractionFlags(Qt::TextSelectableByMouse);
    descriptionLayout->addWidget(about);
    view->addWidget(description);

    QVector<Place> related;
    for (const auto &candidate : store.places()) {
        if (candidate.id != place.id && related.size() < 5)
            related.append(candidate);
    }
    view->addWidget(makeSectionHeader(QStringLiteral("Похожие плейсы"), QString(), this));
    view->addWidget(placeGrid(related, this, [this](const QString &id) {
        emit openPlace(id);
    }));
    addFooter(view, this);
}

CatalogPage::CatalogPage(QWidget *parent)
    : PageBase(parent)
{
    refreshPage();
}

void CatalogPage::rebuild()
{
    auto *view = body();
    clearLayout(view);
    Store &store = Store::instance();

    view->addWidget(makePageHeader(QStringLiteral("Catalog"),
                                   QStringLiteral("Демонстрационные предметы. Покупки временно недоступны: Robux пока не поддерживаются."),
                                   this));

    auto *note = new QFrame(this);
    note->setObjectName(QStringLiteral("DemoBanner"));
    auto *noteLayout = new QHBoxLayout(note);
    noteLayout->setContentsMargins(14, 10, 14, 10);
    noteLayout->setSpacing(10);
    auto *icon = new QLabel(note);
    icon->setPixmap(glyphPixmap(Glyph::Coin, Theme::palette().accent, 20));
    icon->setFixedSize(20, 20);
    noteLayout->addWidget(icon);
    auto *text = new QLabel(QStringLiteral("Цены указаны в Robux. Нажмите «Купить», чтобы увидеть сообщение о поддержке валюты."), note);
    text->setObjectName(QStringLiteral("Muted"));
    text->setWordWrap(true);
    noteLayout->addWidget(text, 1);
    auto *details = makeButton(QStringLiteral("Подробнее"), QStringLiteral("ghost"), note);
    details->setProperty("size", QStringLiteral("small"));
    noteLayout->addWidget(details);
    connect(details, &QPushButton::clicked, this, [this] {
        Dialogs::robux(this);
    });
    view->addWidget(note);

    auto *filters = new QWidget(this);
    auto *filterLayout = new QHBoxLayout(filters);
    filterLayout->setContentsMargins(0, 0, 0, 0);
    filterLayout->setSpacing(8);
    const QVector<QPair<QString, QString>> categories = {
        {QStringLiteral("all"), QStringLiteral("Все")},
        {QStringLiteral("Головные уборы"), QStringLiteral("Головные уборы")},
        {QStringLiteral("Аксессуары"), QStringLiteral("Аксессуары")},
        {QStringLiteral("Оружие"), QStringLiteral("Оружие")}
    };
    auto *group = new QButtonGroup(filters);
    group->setExclusive(true);
    for (const auto &category : categories) {
        auto *button = chipButton(category.second, m_filter == category.first, filters);
        filterLayout->addWidget(button);
        group->addButton(button);
        connect(button, &QPushButton::clicked, this, [this, key = category.first] {
            m_filter = key;
            scheduleRefresh();
        });
    }
    filterLayout->addStretch(1);
    view->addWidget(filters);

    auto *gridHost = new QWidget(this);
    auto *grid = new FlowLayout(gridHost, 0, 12, 12);
    int shown = 0;
    for (const auto &item : store.catalog()) {
        if (m_filter != QStringLiteral("all") && item.category != m_filter)
            continue;
        auto *card = new CatalogCard(item, gridHost);
        connect(card, &CatalogCard::buyRequested, this, [this](const QString &) {
            Dialogs::robux(this);
        });
        grid->addWidget(card);
        ++shown;
    }
    if (shown == 0)
        view->addWidget(emptyState(QStringLiteral("В этой категории пока нет предметов."), this));
    else
        view->addWidget(gridHost);

    view->addWidget(makeSectionHeader(QStringLiteral("Мои покупки"), QString(), this));
    view->addWidget(emptyState(QStringLiteral("Покупок пока нет. Когда Robux станут доступны, купленные предметы появятся здесь."), this));
    addFooter(view, this);
}

DevelopPage::DevelopPage(QWidget *parent)
    : PageBase(parent)
{
    refreshPage();
}

void DevelopPage::rebuild()
{
    auto *view = body();
    clearLayout(view);
    Store &store = Store::instance();
    view->addWidget(makePageHeader(QStringLiteral("Develop"),
                                   QStringLiteral("Инструменты разработчика появятся вместе с игровым движком."),
                                   this));

    auto *tools = new QWidget(this);
    auto *toolsLayout = new QHBoxLayout(tools);
    toolsLayout->setContentsMargins(0, 0, 0, 0);
    toolsLayout->setSpacing(12);
    const QVector<QPair<Glyph, QPair<QString, QString>>> cards = {
        {Glyph::Grid, {QStringLiteral("Создать плейс"), QStringLiteral("Новый проект, настройки и публикация.")}},
        {Glyph::Code, {QStringLiteral("Загрузить модель"), QStringLiteral("Импорт блочных моделей и ассетов.")}},
        {Glyph::Palette, {QStringLiteral("Плагины"), QStringLiteral("Расширения редактора и автоматизация.")}}
    };
    for (const auto &entry : cards) {
        auto *card = makeCard(tools);
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(16, 14, 16, 16);
        layout->setSpacing(6);
        auto *icon = new QLabel(card);
        icon->setPixmap(glyphPixmap(entry.first, Theme::palette().primary, 26));
        icon->setFixedSize(26, 26);
        layout->addWidget(icon);
        auto *title = new QLabel(entry.second.first, card);
        title->setObjectName(QStringLiteral("H3"));
        layout->addWidget(title);
        auto *text = new QLabel(entry.second.second, card);
        text->setObjectName(QStringLiteral("Muted"));
        text->setWordWrap(true);
        layout->addWidget(text);
        auto *action = makeButton(QStringLiteral("Недоступно"), QStringLiteral("ghost"), card);
        layout->addWidget(action, 0, Qt::AlignLeft);
        connect(action, &QPushButton::clicked, this, [this, name = entry.second.first] {
            Dialogs::message(this, name, QStringLiteral("Этот инструмент появится после подключения движка. Сейчас доступен только демонстрационный плейс."));
        });
        toolsLayout->addWidget(card, 1);
    }
    view->addWidget(tools);

    auto *stats = makeCard(this);
    auto *statsLayout = new QVBoxLayout(stats);
    statsLayout->setContentsMargins(18, 16, 18, 18);
    statsLayout->setSpacing(10);
    auto *statsTitle = new QLabel(QStringLiteral("Статистика разработчика"), stats);
    statsTitle->setObjectName(QStringLiteral("H3"));
    statsLayout->addWidget(statsTitle);
    auto *statsRow = new QHBoxLayout;
    statsRow->setSpacing(30);
    statsRow->addWidget(statBlock(QStringLiteral("0"), QStringLiteral("посещений"), stats));
    statsRow->addWidget(statBlock(QStringLiteral("R$ 0"), QStringLiteral("заработок"), stats));
    statsRow->addWidget(statBlock(QStringLiteral("1"), QStringLiteral("плейс"), stats));
    statsRow->addStretch(1);
    statsLayout->addLayout(statsRow);
    auto *statsNote = new QLabel(QStringLiteral("Статистика появится после подключения сервера. Пока это локальная заглушка."), stats);
    statsNote->setObjectName(QStringLiteral("Small"));
    statsLayout->addWidget(statsNote);
    view->addWidget(stats);

    view->addWidget(makeSectionHeader(QStringLiteral("Ваши плейсы"), QString(), this));
    const Place demo = store.place(QStringLiteral("demo"));
    auto *placeRow = new QFrame(this);
    placeRow->setObjectName(QStringLiteral("Card"));
    auto *placeLayout = new QHBoxLayout(placeRow);
    placeLayout->setContentsMargins(12, 10, 12, 10);
    placeLayout->setSpacing(12);
    auto *thumb = new Thumbnail(demo.image, placeRow);
    thumb->setFixedSize(120, 68);
    thumb->setBadge(QStringLiteral("DEMO"));
    placeLayout->addWidget(thumb);
    auto *placeTexts = new QVBoxLayout;
    placeTexts->setSpacing(2);
    auto *placeName = new QLabel(demo.title, placeRow);
    placeName->setStyleSheet(QStringLiteral("font-weight: bold;"));
    placeTexts->addWidget(placeName);
    auto *placeMeta = new QLabel(QStringLiteral("Обновлено %1 · %2").arg(demo.updated, Store::versionLabel()), placeRow);
    placeMeta->setObjectName(QStringLiteral("Small"));
    placeTexts->addWidget(placeMeta);
    placeLayout->addLayout(placeTexts, 1);
    auto *open = makeButton(QStringLiteral("Открыть"), QStringLiteral("primary"), placeRow);
    placeLayout->addWidget(open);
    connect(open, &QPushButton::clicked, this, [this] {
        emit openPlace(QStringLiteral("demo"));
    });
    auto *edit = makeButton(QStringLiteral("Редактировать"), QStringLiteral("ghost"), placeRow);
    placeLayout->addWidget(edit);
    connect(edit, &QPushButton::clicked, this, [this] {
        Dialogs::message(this, QStringLiteral("Редактор плейсов"),
                         QStringLiteral("Редактор станет доступен после подключения движка. Пока можно открыть демо-плейс и посмотреть его карточку."));
    });
    view->addWidget(placeRow);

    addFooter(view, this);
}

RobuxPage::RobuxPage(QWidget *parent)
    : PageBase(parent)
{
    setMaxContentWidth(900);
    refreshPage();
}

void RobuxPage::rebuild()
{
    auto *view = body();
    clearLayout(view);

    view->addSpacing(24);
    auto *center = new QHBoxLayout;
    center->addStretch(1);
    auto *card = makeCard(this);
    card->setFixedWidth(620);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(30, 26, 30, 26);
    layout->setSpacing(10);
    layout->setAlignment(Qt::AlignHCenter);

    auto *icon = new QLabel(card);
    icon->setPixmap(glyphPixmap(Glyph::Coin, Theme::palette().accent, 64));
    icon->setFixedSize(64, 64);
    layout->addWidget(icon, 0, Qt::AlignHCenter);

    auto *title = new QLabel(QStringLiteral("УПС!"), card);
    title->setObjectName(QStringLiteral("UpsTitle"));
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    auto *bodyLabel = new QLabel(QStringLiteral("Данная валюта пока что не поддерживается..."), card);
    bodyLabel->setAlignment(Qt::AlignCenter);
    bodyLabel->setWordWrap(true);
    bodyLabel->setStyleSheet(QStringLiteral("font-size: 17px; font-weight: bold;"));
    layout->addWidget(bodyLabel);

    auto *hint = new QLabel(QStringLiteral("Robux появятся в следующих сборках BloxBack. Пока что каталог, покупки и баланс работают в демонстрационном режиме."), card);
    hint->setObjectName(QStringLiteral("Muted"));
    hint->setAlignment(Qt::AlignCenter);
    hint->setWordWrap(true);
    hint->setMaximumWidth(500);
    layout->addWidget(hint);

    auto *balance = new QFrame(card);
    balance->setObjectName(QStringLiteral("CardAlt"));
    auto *balanceLayout = new QHBoxLayout(balance);
    balanceLayout->setContentsMargins(14, 10, 14, 10);
    auto *balanceLabel = new QLabel(QStringLiteral("Ваш баланс"), balance);
    balanceLabel->setObjectName(QStringLiteral("Muted"));
    balanceLayout->addWidget(balanceLabel);
    balanceLayout->addStretch(1);
    auto *balanceValue = new QLabel(QStringLiteral("R$ 0"), balance);
    balanceValue->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 16px;"));
    balanceLayout->addWidget(balanceValue);
    layout->addWidget(balance);

    auto *home = makeButton(QStringLiteral("На главную"), QStringLiteral("primary"), card);
    home->setProperty("size", QStringLiteral("large"));
    layout->addWidget(home, 0, Qt::AlignHCenter);
    connect(home, &QPushButton::clicked, this, &RobuxPage::goHome);

    auto *note = new QLabel(QStringLiteral("PRERELEASE BUILD v1 · валюта появится позже"), card);
    note->setObjectName(QStringLiteral("Tiny"));
    note->setAlignment(Qt::AlignCenter);
    layout->addWidget(note);

    center->addWidget(card);
    center->addStretch(1);
    view->addLayout(center);
    addFooter(view, this);
}

FriendsPage::FriendsPage(QWidget *parent)
    : PageBase(parent)
{
    connect(&Store::instance(), &Store::friendsChanged, this, [this] { scheduleRefresh(); });
    refreshPage();
}

void FriendsPage::rebuild()
{
    auto *view = body();
    clearLayout(view);
    Store &store = Store::instance();

    view->addWidget(makePageHeader(QStringLiteral("Друзья"),
                                   QStringLiteral("Управляйте друзьями, заявками и рекомендациями."),
                                   this));

    auto *tools = new QWidget(this);
    auto *toolsLayout = new QHBoxLayout(tools);
    toolsLayout->setContentsMargins(0, 0, 0, 0);
    toolsLayout->setSpacing(8);

    auto *search = new QLineEdit(tools);
    search->setPlaceholderText(QStringLiteral("Поиск по друзьям"));
    search->setText(m_query);
    search->setFixedWidth(280);
    search->setClearButtonEnabled(true);
    search->addAction(glyphIcon(Glyph::Search, Theme::palette().muted, 15), QLineEdit::LeadingPosition);
    toolsLayout->addWidget(search);
    connect(search, &QLineEdit::returnPressed, this, [this, search] {
        m_query = search->text();
        scheduleRefresh();
    });

    const int friendCount = store.friends().size();
    const int requestCount = store.requests().size();
    const int suggestedCount = store.suggestions().size();
    auto *group = new QButtonGroup(tools);
    group->setExclusive(true);
    const QVector<QPair<QString, int>> tabs = {
        {QStringLiteral("Друзья (%1)").arg(friendCount), 0},
        {QStringLiteral("Заявки (%1)").arg(requestCount), 1},
        {QStringLiteral("Рекомендации (%1)").arg(suggestedCount), 2}
    };
    for (const auto &tab : tabs) {
        auto *button = chipButton(tab.first, m_tab == tab.second, tools);
        toolsLayout->addWidget(button);
        group->addButton(button);
        connect(button, &QPushButton::clicked, this, [this, tab = tab.second] {
            m_tab = tab;
            scheduleRefresh();
        });
    }
    toolsLayout->addStretch(1);
    view->addWidget(tools);

    QVector<Person> people;
    if (m_tab == 1)
        people = store.requests();
    else if (m_tab == 2)
        people = store.suggestions();
    else
        people = store.friends();

    if (!m_query.trimmed().isEmpty()) {
        QVector<Person> filtered;
        for (const auto &person : people) {
            if (person.name.contains(m_query.trimmed(), Qt::CaseInsensitive))
                filtered.append(person);
        }
        people = filtered;
    }

    if (people.isEmpty()) {
        view->addWidget(emptyState(m_query.isEmpty() ? QStringLiteral("Здесь пока пусто.")
                                                     : QStringLiteral("Никого не нашли по этому запросу."),
                                   this));
    } else {
        for (const auto &person : people) {
            auto *row = new QFrame(this);
            row->setObjectName(QStringLiteral("Card"));
            auto *layout = new QHBoxLayout(row);
            layout->setContentsMargins(14, 12, 14, 12);
            layout->setSpacing(12);

            auto *avatar = new AvatarWidget(person.color, person.face, 48, row);
            avatar->setOnline(person.online);
            layout->addWidget(avatar);

            auto *texts = new QVBoxLayout;
            texts->setSpacing(1);
            auto *name = new QLabel(person.name, row);
            name->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 15px;"));
            name->setTextFormat(Qt::PlainText);
            texts->addWidget(name);
            auto *status = new QLabel(person.status, row);
            status->setObjectName(QStringLiteral("Small"));
            texts->addWidget(status);
            layout->addLayout(texts, 1);

            if (m_tab == 0) {
                auto *profile = makeButton(QStringLiteral("Профиль"), QStringLiteral("ghost"), row);
                layout->addWidget(profile);
                connect(profile, &QPushButton::clicked, this, [this, person] {
                    Dialogs::person(this, person);
                });
                auto *remove = makeButton(QStringLiteral("Удалить"), QStringLiteral("ghost"), row);
                layout->addWidget(remove);
                connect(remove, &QPushButton::clicked, this, [this, person] {
                    Store::instance().removeFriend(person.id);
                    emit notify(QStringLiteral("%1 удалён(а) из друзей").arg(person.name));
                });
            } else if (m_tab == 1) {
                auto *decline = makeButton(QStringLiteral("Отклонить"), QStringLiteral("ghost"), row);
                layout->addWidget(decline);
                connect(decline, &QPushButton::clicked, this, [this, person] {
                    Store::instance().declineRequest(person.id);
                    emit notify(QStringLiteral("Заявка от %1 отклонена").arg(person.name));
                });
                auto *accept = makeButton(QStringLiteral("Принять"), QStringLiteral("green"), row);
                layout->addWidget(accept);
                connect(accept, &QPushButton::clicked, this, [this, person] {
                    Store::instance().acceptRequest(person.id);
                    emit notify(QStringLiteral("%1 теперь у вас в друзьях").arg(person.name));
                });
            } else {
                auto *add = makeButton(QStringLiteral("Добавить"), QStringLiteral("primary"), row);
                layout->addWidget(add);
                connect(add, &QPushButton::clicked, this, [this, person] {
                    Store::instance().addFriend(person.id);
                    emit notify(QStringLiteral("Заявка отправлена: %1").arg(person.name));
                });
                auto *profile = makeButton(QStringLiteral("Профиль"), QStringLiteral("ghost"), row);
                layout->addWidget(profile);
                connect(profile, &QPushButton::clicked, this, [this, person] {
                    Dialogs::person(this, person);
                });
            }

            view->addWidget(row);
        }
    }

    addFooter(view, this);
}

ProfilePage::ProfilePage(QWidget *parent)
    : PageBase(parent)
{
    connect(&Store::instance(), &Store::profileChanged, this, [this] { scheduleRefresh(); });
    connect(&Store::instance(), &Store::friendsChanged, this, [this] { scheduleRefresh(); });
    refreshPage();
}

void ProfilePage::rebuild()
{
    auto *view = body();
    clearLayout(view);
    Store &store = Store::instance();
    const UserProfile &profile = store.profile();

    auto *banner = new QFrame(this);
    banner->setObjectName(QStringLiteral("ProfileBanner"));
    const QColor start = profile.avatarColor;
    const QColor end = Theme::blend(profile.avatarColor, QColor("#101820"), 0.58);
    banner->setStyleSheet(QStringLiteral("QFrame#ProfileBanner { background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 %1, stop:1 %2); border: none; border-radius: 4px; }")
                              .arg(start.name(), end.name()));
    auto *bannerLayout = new QHBoxLayout(banner);
    bannerLayout->setContentsMargins(24, 22, 24, 22);
    bannerLayout->setSpacing(18);

    auto *avatarFrame = new QFrame(banner);
    avatarFrame->setStyleSheet(QStringLiteral("background: #FFFFFF; border-radius: 54px;"));
    avatarFrame->setFixedSize(108, 108);
    auto *avatarLayout = new QVBoxLayout(avatarFrame);
    avatarLayout->setContentsMargins(6, 6, 6, 6);
    auto *avatar = new AvatarWidget(profile.avatarColor, profile.face, 96, avatarFrame);
    avatarLayout->addWidget(avatar, 0, Qt::AlignCenter);
    bannerLayout->addWidget(avatarFrame, 0, Qt::AlignVCenter);

    auto *info = new QVBoxLayout;
    info->setSpacing(2);
    auto *name = new QLabel(profile.displayName, banner);
    name->setStyleSheet(QStringLiteral("color: #FFFFFF; font-size: 30px; font-weight: bold;"));
    name->setTextFormat(Qt::PlainText);
    info->addWidget(name);
    auto *username = new QLabel(QStringLiteral("@%1").arg(profile.username), banner);
    username->setStyleSheet(QStringLiteral("color: #DCE8F2; font-size: 14px;"));
    info->addWidget(username);
    auto *bio = new QLabel(profile.bio.isEmpty() ? QStringLiteral("Пока без описания.") : profile.bio, banner);
    bio->setStyleSheet(QStringLiteral("color: #F2F7FB; font-size: 14px;"));
    bio->setTextFormat(Qt::PlainText);
    bio->setWordWrap(true);
    bio->setMaximumWidth(640);
    info->addWidget(bio);
    auto *joined = new QLabel(QStringLiteral("В BloxBack с %1").arg(profile.joined.toString(QStringLiteral("dd.MM.yyyy"))), banner);
    joined->setStyleSheet(QStringLiteral("color: #DCE8F2; font-size: 12px;"));
    info->addWidget(joined);
    bannerLayout->addLayout(info, 1);

    auto *edit = new QPushButton(QStringLiteral("Редактировать профиль"), banner);
    edit->setCursor(Qt::PointingHandCursor);
    edit->setStyleSheet(QStringLiteral("QPushButton { background: #FFFFFF; color: #22313F; border: none; border-radius: 3px; padding: 8px 14px; font-weight: bold; } QPushButton:hover { background: #F2F5F8; }"));
    bannerLayout->addWidget(edit, 0, Qt::AlignTop);
    connect(edit, &QPushButton::clicked, this, &ProfilePage::openSettings);
    view->addWidget(banner);

    auto *stats = makeCard(this);
    auto *statsLayout = new QHBoxLayout(stats);
    statsLayout->setContentsMargins(20, 14, 20, 14);
    statsLayout->setSpacing(34);
    statsLayout->addWidget(statBlock(QStringLiteral("%1").arg(store.friends().size()), QStringLiteral("друзей"), stats));
    statsLayout->addWidget(statBlock(QStringLiteral("1"), QStringLiteral("плейс"), stats));
    statsLayout->addWidget(statBlock(QStringLiteral("%1").arg(store.favoritesCount()), QStringLiteral("в избранном"), stats));
    statsLayout->addWidget(statBlock(profile.joined.toString(QStringLiteral("dd.MM.yyyy")), QStringLiteral("дата регистрации"), stats));
    statsLayout->addStretch(1);
    view->addWidget(stats);

    auto *badgeRow = new QHBoxLayout;
    badgeRow->setSpacing(6);
    const QStringList badges = {QStringLiteral("PRERELEASE"), QStringLiteral("ДЕМО-ТЕСТЕР"), QStringLiteral("РАННИЙ ДОСТУП")};
    for (int i = 0; i < badges.size(); ++i) {
        auto *badge = new QLabel(badges.at(i), this);
        badge->setObjectName(i == 0 ? QStringLiteral("DemoPill") : QStringLiteral("Badge"));
        badgeRow->addWidget(badge);
    }
    badgeRow->addStretch(1);
    view->addLayout(badgeRow);

    if (profile.guest) {
        auto *guest = new QFrame(this);
        guest->setObjectName(QStringLiteral("DemoBanner"));
        auto *guestLayout = new QHBoxLayout(guest);
        guestLayout->setContentsMargins(16, 12, 16, 12);
        auto *guestText = new QLabel(QStringLiteral("Вы в демо-режиме. Прогресс профиля не сохранится после выхода — создайте локальный аккаунт."), guest);
        guestText->setObjectName(QStringLiteral("Muted"));
        guestText->setWordWrap(true);
        guestLayout->addWidget(guestText, 1);
        auto *create = makeButton(QStringLiteral("Создать аккаунт"), QStringLiteral("primary"), guest);
        guestLayout->addWidget(create);
        connect(create, &QPushButton::clicked, this, &ProfilePage::createAccount);
        view->addWidget(guest);
    }

    const auto friends = store.friends();
    view->addWidget(makeSectionHeader(QStringLiteral("Друзья (%1)").arg(friends.size()), QString(), this));
    if (friends.isEmpty()) {
        view->addWidget(emptyState(QStringLiteral("Список друзей пуст."), this));
    } else {
        auto *friendsWidget = new QWidget(this);
        auto *friendsLayout = new QHBoxLayout(friendsWidget);
        friendsLayout->setContentsMargins(0, 0, 0, 0);
        friendsLayout->setSpacing(12);
        int count = 0;
        for (const auto &person : friends) {
            if (count++ >= 5)
                break;
            auto *tile = new FriendTile(person, friendsWidget);
            connect(tile, &FriendTile::clicked, this, [this, person] {
                Dialogs::person(this, person);
            });
            friendsLayout->addWidget(tile);
        }
        friendsLayout->addStretch(1);
        view->addWidget(friendsWidget);
    }

    view->addWidget(makeSectionHeader(QStringLiteral("Мои плейсы"), QString(), this));
    QVector<Place> demoPlaces;
    for (const auto &place : store.places()) {
        if (place.demo)
            demoPlaces.append(place);
    }
    view->addWidget(placeGrid(demoPlaces, this, [this](const QString &id) {
        emit openPlace(id);
    }));

    addFooter(view, this);
}
