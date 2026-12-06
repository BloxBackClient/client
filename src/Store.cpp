#include "Store.h"
#include "Theme.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>

namespace
{
QString makeSalt()
{
    QByteArray bytes(16, 0);
    for (int i = 0; i < bytes.size(); ++i)
        bytes[i] = static_cast<char>(QRandomGenerator::global()->bounded(256));
    return QString::fromLatin1(bytes.toHex().constData());
}

QString hashPassword(const QString &salt, const QString &password)
{
    return QString::fromLatin1(
        QCryptographicHash::hash((salt + password).toUtf8(), QCryptographicHash::Sha256).toHex().constData());
}

QJsonObject personToJson(const Person &p)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("id"), p.id);
    obj.insert(QStringLiteral("name"), p.name);
    obj.insert(QStringLiteral("status"), p.status);
    obj.insert(QStringLiteral("face"), p.face);
    obj.insert(QStringLiteral("color"), p.color.name());
    obj.insert(QStringLiteral("online"), p.online);
    obj.insert(QStringLiteral("kind"), p.kind);
    return obj;
}

Person personFromJson(const QJsonObject &obj)
{
    Person p;
    p.id = obj.value(QStringLiteral("id")).toString();
    p.name = obj.value(QStringLiteral("name")).toString();
    p.status = obj.value(QStringLiteral("status")).toString();
    p.face = obj.value(QStringLiteral("face")).toString(QStringLiteral("smile"));
    p.color = QColor(obj.value(QStringLiteral("color")).toString(QStringLiteral("#2F6FA8")));
    p.online = obj.value(QStringLiteral("online")).toBool();
    p.kind = obj.value(QStringLiteral("kind")).toString(QStringLiteral("friend"));
    return p;
}
} // namespace

Store &Store::instance()
{
    static Store store;
    return store;
}

Store::Store() = default;

QString Store::versionLabel()
{
    return QStringLiteral("PRERELEASE BUILD v1");
}

QString Store::version()
{
    return QStringLiteral("1.0.0-prerelease");
}

QString Store::dataFilePath() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return dir + QStringLiteral("/state.json");
}

void Store::init()
{
    if (m_initialized)
        return;
    m_initialized = true;
    seed();
    load();
    Theme::setCurrentId(theme());
}

void Store::seed()
{
    m_places.clear();
    m_catalog.clear();
    m_people.clear();
    m_activity.clear();
    m_notifications.clear();

    m_places = {
        {QStringLiteral("demo"), QStringLiteral("BloxBack Demo Island"), QStringLiteral("BloxBack Team"),
         QStringLiteral("Первый демонстрационный плейс BloxBack: небольшой остров с красным мостом, площадкой для спавна и парой секретов. Здесь мы проверяем, как клиент выглядит и ведёт себя до подключения игрового движка."),
         QStringLiteral(":/assets/images/place-demo.jpg"), QStringLiteral("Песочница"), QStringLiteral("сегодня"),
         1247, 184300, 9200, 12840, 312, true, 10},
        {QStringLiteral("prison"), QStringLiteral("Blockyard Prison"), QStringLiteral("KubikWorks"),
         QStringLiteral("Побег из блочной тюрьмы: охрана, двор, подземный тоннель и очень строгий распорядок дня. Собирайте команду и ищите слабое место в стене."),
         QStringLiteral(":/assets/images/place-prison.jpg"), QStringLiteral("Экшен"), QStringLiteral("3 дня назад"),
         842, 4520000, 88000, 39200, 2100, false, 6},
        {QStringLiteral("obby"), QStringLiteral("Neon Tower Obby"), QStringLiteral("sky_runner"),
         QStringLiteral("Неоновая башня с сотней этажей, движущимися платформами и лавой внизу. Один неверный прыжок — и вы снова на первом этаже."),
         QStringLiteral(":/assets/images/place-obby.jpg"), QStringLiteral("Обби"), QStringLiteral("вчера"),
         3120, 12800000, 210000, 98000, 4100, false, 9},
        {QStringLiteral("kart"), QStringLiteral("Turbo Kart Arena"), QStringLiteral("PixelPilot"),
         QStringLiteral("Аркадные гонки на блочных картах. Три круга, турбо-ускорители и трамплины. Заезжайте с друзьями и проверьте, кто быстрее."),
         QStringLiteral(":/assets/images/place-kart.jpg"), QStringLiteral("Гонки"), QStringLiteral("5 дней назад"),
         2140, 6830000, 120000, 55600, 1800, false, 7},
        {QStringLiteral("plane"), QStringLiteral("Sky Islands Flight"), QStringLiteral("CloudNine"),
         QStringLiteral("Лёгкий симулятор полёта над блочными островами. Управляйте самолётом, ищите секретные аэродромы и не врезайтесь в облака."),
         QStringLiteral(":/assets/images/place-plane.jpg"), QStringLiteral("Приключения"), QStringLiteral("неделю назад"),
         980, 2210000, 43000, 18400, 940, false, 4},
        {QStringLiteral("bunny"), QStringLiteral("Bunny Bunker"), QStringLiteral("MoonTeam"),
         QStringLiteral("В заброшенном бункере живёт очень большой и очень внимательный кролик. Найдите выход, пока он не нашёл вас. Кооперативный хоррор для смелых."),
         QStringLiteral(":/assets/images/place-bunny.jpg"), QStringLiteral("Хоррор"), QStringLiteral("2 дня назад"),
         4510, 9840000, 160000, 74100, 3300, false, 8},
        {QStringLiteral("city"), QStringLiteral("Bloxville City RP"), QStringLiteral("TownSquare"),
         QStringLiteral("Городская ролевая игра: работайте, покупайте машины, открывайте магазин и знакомьтесь с соседями. В Bloxville всегда есть чем заняться."),
         QStringLiteral(":/assets/images/place-city.jpg"), QStringLiteral("Ролевые"), QStringLiteral("сегодня"),
         5630, 17400000, 340000, 132000, 5200, false, 9}
    };

    m_catalog = {
        {QStringLiteral("cap"), QStringLiteral("Красная кепка B"), QStringLiteral("BloxBack"), QStringLiteral(":/assets/images/catalog-cap.jpg"), QStringLiteral("Головные уборы"), 25},
        {QStringLiteral("crown"), QStringLiteral("Золотая корона"), QStringLiteral("BloxBack"), QStringLiteral(":/assets/images/catalog-crown.jpg"), QStringLiteral("Головные уборы"), 150},
        {QStringLiteral("jetpack"), QStringLiteral("Реактивный ранец"), QStringLiteral("BloxBack Labs"), QStringLiteral(":/assets/images/catalog-jetpack.jpg"), QStringLiteral("Аксессуары"), 300},
        {QStringLiteral("sword"), QStringLiteral("Клинок неона"), QStringLiteral("NeonForge"), QStringLiteral(":/assets/images/catalog-sword.jpg"), QStringLiteral("Оружие"), 75}
    };

    m_people = {
        {QStringLiteral("geli_x"), QStringLiteral("geli_x"), QStringLiteral("В игре: Neon Tower Obby"), QStringLiteral("smile"), QColor("#3D8BD4"), true, QStringLiteral("friend")},
        {QStringLiteral("nesnayka22"), QStringLiteral("nesnayka22"), QStringLiteral("Онлайн"), QStringLiteral("happy"), QColor("#E2A03F"), true, QStringLiteral("friend")},
        {QStringLiteral("lazysta"), QStringLiteral("LazySta_228"), QStringLiteral("Был(а) 2 ч назад"), QStringLiteral("cool"), QColor("#7B8FA3"), false, QStringLiteral("friend")},
        {QStringLiteral("ghosty"), QStringLiteral("GhostyBoi"), QStringLiteral("В игре: Bunny Bunker"), QStringLiteral("cool"), QColor("#4C9A8E"), true, QStringLiteral("friend")},
        {QStringLiteral("moon7"), QStringLiteral("moon7"), QStringLiteral("Был(а) вчера"), QStringLiteral("sleepy"), QColor("#C25B6E"), false, QStringLiteral("friend")},
        {QStringLiteral("kubik"), QStringLiteral("kubik_master"), QStringLiteral("Хочет добавить вас в друзья"), QStringLiteral("smile"), QColor("#6E9E5A"), false, QStringLiteral("request")},
        {QStringLiteral("vint1k"), QStringLiteral("vint1k"), QStringLiteral("Хочет добавить вас в друзья"), QStringLiteral("happy"), QColor("#B5763C"), false, QStringLiteral("request")},
        {QStringLiteral("blockhead"), QStringLiteral("blockhead_ru"), QStringLiteral("12 общих друзей"), QStringLiteral("smile"), QColor("#5B87B8"), false, QStringLiteral("suggested")},
        {QStringLiteral("pixelpilot"), QStringLiteral("pixel_pilot"), QStringLiteral("8 общих друзей"), QStringLiteral("cool"), QColor("#8A9E4B"), false, QStringLiteral("suggested")},
        {QStringLiteral("fox"), QStringLiteral("redstone_fox"), QStringLiteral("5 общих друзей"), QStringLiteral("happy"), QColor("#C46A4A"), false, QStringLiteral("suggested")},
        {QStringLiteral("sunny"), QStringLiteral("sunny_builder"), QStringLiteral("3 общих друга"), QStringLiteral("smile"), QColor("#D2A24C"), false, QStringLiteral("suggested")}
    };

    m_activity = {
        {QStringLiteral("geli_x"), QStringLiteral("играет в"), QStringLiteral("obby"), QStringLiteral("2 мин назад"), QColor("#3D8BD4"), QStringLiteral("smile")},
        {QStringLiteral("GhostyBoi"), QStringLiteral("получил достижение в"), QStringLiteral("bunny"), QStringLiteral("18 мин назад"), QColor("#4C9A8E"), QStringLiteral("cool")},
        {QStringLiteral("nesnayka22"), QStringLiteral("играет в"), QStringLiteral("kart"), QStringLiteral("34 мин назад"), QColor("#E2A03F"), QStringLiteral("happy")},
        {QStringLiteral("moon7"), QStringLiteral("добавил(а) в избранное"), QStringLiteral("city"), QStringLiteral("1 ч назад"), QColor("#C25B6E"), QStringLiteral("sleepy")}
    };

    m_notifications = {
        {QStringLiteral("Новая заявка в друзья"), QStringLiteral("kubik_master хочет добавить вас в друзья"), QStringLiteral("friends"), QString()},
        {QStringLiteral("Демо-плейс доступен"), QStringLiteral("Откройте BloxBack Demo Island и посмотрите демо-сцену"), QStringLiteral("place"), QStringLiteral("demo")},
        {QStringLiteral("PRERELEASE BUILD v1"), QStringLiteral("Спасибо, что тестируете раннюю сборку клиента"), QStringLiteral("settings"), QString()}
    };
}

void Store::load()
{
    QFile file(dataFilePath());
    if (!file.exists() || !file.open(QIODevice::ReadOnly))
        return;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (!doc.isObject())
        return;

    const QJsonObject root = doc.object();
    m_accounts = root.value(QStringLiteral("accounts")).toObject();

    const QJsonObject defaultsObject = defaults();
    const QJsonObject savedSettings = root.value(QStringLiteral("settings")).toObject();
    m_settings = defaultsObject;
    for (auto it = savedSettings.begin(); it != savedSettings.end(); ++it)
        m_settings.insert(it.key(), it.value());

    const QJsonObject votes = root.value(QStringLiteral("votes")).toObject();
    for (auto it = votes.begin(); it != votes.end(); ++it)
        m_votes.insert(it.key(), it.value().toInt());

    const QJsonArray favorites = root.value(QStringLiteral("favorites")).toArray();
    for (const auto &value : favorites)
        m_favorites.insert(value.toString());

    applyPeopleState(root);
}

void Store::applyPeopleState(const QJsonObject &root)
{
    const QJsonObject people = root.value(QStringLiteral("people")).toObject();
    if (people.isEmpty())
        return;
    for (auto &person : m_people) {
        if (people.contains(person.id)) {
            const QJsonObject saved = people.value(person.id).toObject();
            const QString kind = saved.value(QStringLiteral("kind")).toString();
            if (!kind.isEmpty())
                person.kind = kind;
        }
    }
}

QJsonObject Store::defaults() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("theme"), QStringLiteral("classic"));
    obj.insert(QStringLiteral("compact"), false);
    obj.insert(QStringLiteral("animations"), true);
    obj.insert(QStringLiteral("showActivity"), true);
    obj.insert(QStringLiteral("privacyProfile"), QStringLiteral("friends"));
    obj.insert(QStringLiteral("privacyRequests"), QStringLiteral("everyone"));
    obj.insert(QStringLiteral("privacyMessages"), QStringLiteral("friends"));
    obj.insert(QStringLiteral("showOnline"), true);
    obj.insert(QStringLiteral("searchable"), true);
    obj.insert(QStringLiteral("notifyFriends"), true);
    obj.insert(QStringLiteral("notifyActivity"), false);
    obj.insert(QStringLiteral("notifyNew"), true);
    obj.insert(QStringLiteral("sounds"), true);
    obj.insert(QStringLiteral("demoSeen"), false);
    obj.insert(QStringLiteral("language"), QStringLiteral("ru"));
    return obj;
}

QJsonObject Store::buildState() const
{
    QJsonObject root;
    root.insert(QStringLiteral("format"), 1);
    root.insert(QStringLiteral("accounts"), m_accounts);
    root.insert(QStringLiteral("settings"), m_settings);

    QJsonObject votes;
    for (auto it = m_votes.constBegin(); it != m_votes.constEnd(); ++it)
        votes.insert(it.key(), it.value());
    root.insert(QStringLiteral("votes"), votes);

    QJsonArray favorites;
    for (const QString &id : m_favorites)
        favorites.append(id);
    root.insert(QStringLiteral("favorites"), favorites);

    QJsonObject people;
    for (const auto &person : m_people) {
        QJsonObject entry;
        entry.insert(QStringLiteral("kind"), person.kind);
        people.insert(person.id, entry);
    }
    root.insert(QStringLiteral("people"), people);
    return root;
}

void Store::save()
{
    const QString path = dataFilePath();
    const QFileInfo info(path);
    QDir().mkpath(info.absolutePath());

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.write(QJsonDocument(buildState()).toJson(QJsonDocument::Indented));
    file.commit();
}

bool Store::isLoggedIn() const
{
    return m_loggedIn;
}

bool Store::isGuest() const
{
    return m_guest;
}

const UserProfile &Store::profile() const
{
    return m_profile;
}

bool Store::registerAccount(const QString &username, const QString &password, const QDate &birthday,
                            const QString &gender, QString *error)
{
    const QString name = username.trimmed();
    static const QRegularExpression allowed(QStringLiteral("^[A-Za-z0-9_]{3,20}$"));
    if (!allowed.match(name).hasMatch()) {
        if (error)
            *error = QStringLiteral("Имя: 3–20 символов, только латиница, цифры и _");
        return false;
    }
    if (password.size() < 6) {
        if (error)
            *error = QStringLiteral("Пароль должен быть не короче 6 символов");
        return false;
    }
    bool hasLetter = false;
    bool hasDigit = false;
    for (const QChar ch : password) {
        if (ch.isLetter())
            hasLetter = true;
        if (ch.isDigit())
            hasDigit = true;
    }
    if (!hasLetter || !hasDigit) {
        if (error)
            *error = QStringLiteral("Пароль должен содержать буквы и цифры");
        return false;
    }

    const QString key = name.toLower();
    if (m_accounts.contains(key)) {
        if (error)
            *error = QStringLiteral("Это имя уже занято");
        return false;
    }

    const QString salt = makeSalt();
    QJsonObject account;
    account.insert(QStringLiteral("username"), name);
    account.insert(QStringLiteral("display"), name);
    account.insert(QStringLiteral("bio"), QStringLiteral("Новый житель BloxBack."));
    account.insert(QStringLiteral("color"), QStringLiteral("#2F6FA8"));
    account.insert(QStringLiteral("face"), QStringLiteral("smile"));
    account.insert(QStringLiteral("joined"), QDate::currentDate().toString(Qt::ISODate));
    account.insert(QStringLiteral("birthday"), birthday.isValid() ? birthday.toString(Qt::ISODate) : QString());
    account.insert(QStringLiteral("gender"), gender);
    account.insert(QStringLiteral("salt"), salt);
    account.insert(QStringLiteral("hash"), hashPassword(salt, password));
    m_accounts.insert(key, account);

    m_profile.username = name;
    m_profile.displayName = name;
    m_profile.bio = QStringLiteral("Новый житель BloxBack.");
    m_profile.avatarColor = QColor("#2F6FA8");
    m_profile.face = QStringLiteral("smile");
    m_profile.joined = QDate::currentDate();
    m_profile.guest = false;
    m_guest = false;
    m_loggedIn = true;
    save();
    emit authChanged();
    emit profileChanged();
    return true;
}

bool Store::login(const QString &username, const QString &password, QString *error)
{
    const QString key = username.trimmed().toLower();
    if (key.isEmpty() || password.isEmpty()) {
        if (error)
            *error = QStringLiteral("Введите имя и пароль");
        return false;
    }
    if (!m_accounts.contains(key)) {
        if (error)
            *error = QStringLiteral("Неверное имя пользователя или пароль");
        return false;
    }
    const QJsonObject account = m_accounts.value(key).toObject();
    const QString salt = account.value(QStringLiteral("salt")).toString();
    const QString hash = account.value(QStringLiteral("hash")).toString();
    if (hashPassword(salt, password) != hash) {
        if (error)
            *error = QStringLiteral("Неверное имя пользователя или пароль");
        return false;
    }

    m_profile.username = account.value(QStringLiteral("username")).toString();
    m_profile.displayName = account.value(QStringLiteral("display")).toString(m_profile.username);
    m_profile.bio = account.value(QStringLiteral("bio")).toString();
    m_profile.face = account.value(QStringLiteral("face")).toString(QStringLiteral("smile"));
    m_profile.avatarColor = QColor(account.value(QStringLiteral("color")).toString(QStringLiteral("#2F6FA8")));
    m_profile.joined = QDate::fromString(account.value(QStringLiteral("joined")).toString(), Qt::ISODate);
    if (!m_profile.joined.isValid())
        m_profile.joined = QDate::currentDate();
    m_profile.guest = false;
    m_guest = false;
    m_loggedIn = true;
    emit authChanged();
    emit profileChanged();
    return true;
}

void Store::loginGuest()
{
    m_profile.username = QStringLiteral("SanNS_Tale");
    m_profile.displayName = QStringLiteral("SanNS_Tale");
    m_profile.bio = QStringLiteral("Исследую BloxBack в демо-режиме.");
    m_profile.avatarColor = QColor("#2F6FA8");
    m_profile.face = QStringLiteral("smile");
    m_profile.joined = QDate(2024, 3, 14);
    m_profile.guest = true;
    m_guest = true;
    m_loggedIn = true;
    emit authChanged();
    emit profileChanged();
}

void Store::logout()
{
    if (!m_guest)
        save();
    m_loggedIn = false;
    m_guest = false;
    m_profile = UserProfile();
    emit authChanged();
}

const QVector<Place> &Store::places() const
{
    return m_places;
}

const Place *Store::findPlace(const QString &id) const
{
    for (const auto &place : m_places) {
        if (place.id == id)
            return &place;
    }
    return nullptr;
}

Place Store::place(const QString &id) const
{
    if (const Place *found = findPlace(id))
        return *found;
    return Place();
}

const QVector<CatalogItem> &Store::catalog() const
{
    return m_catalog;
}

QVector<Person> Store::friends() const
{
    QVector<Person> result;
    for (const auto &person : m_people) {
        if (person.kind == QStringLiteral("friend"))
            result.append(person);
    }
    return result;
}

QVector<Person> Store::requests() const
{
    QVector<Person> result;
    for (const auto &person : m_people) {
        if (person.kind == QStringLiteral("request"))
            result.append(person);
    }
    return result;
}

QVector<Person> Store::suggestions() const
{
    QVector<Person> result;
    for (const auto &person : m_people) {
        if (person.kind == QStringLiteral("suggested"))
            result.append(person);
    }
    return result;
}

QVector<Person> Store::allPeople() const
{
    return m_people;
}

QVector<Person> Store::searchPeople(const QString &query) const
{
    const QString needle = query.trimmed();
    QVector<Person> result;
    for (const auto &person : m_people) {
        if (person.kind == QStringLiteral("none"))
            continue;
        if (needle.isEmpty() || person.name.contains(needle, Qt::CaseInsensitive))
            result.append(person);
    }
    return result;
}

QVector<Place> Store::searchPlaces(const QString &query) const
{
    const QString needle = query.trimmed();
    QVector<Place> result;
    for (const auto &place : m_places) {
        if (needle.isEmpty()
            || place.title.contains(needle, Qt::CaseInsensitive)
            || place.creator.contains(needle, Qt::CaseInsensitive)
            || place.genre.contains(needle, Qt::CaseInsensitive)
            || place.description.contains(needle, Qt::CaseInsensitive)) {
            result.append(place);
        }
    }
    return result;
}

QVector<Place> Store::sortedPlaces(const QString &filter) const
{
    QVector<Place> result = m_places;
    if (filter == QStringLiteral("new")) {
        std::sort(result.begin(), result.end(), [](const Place &a, const Place &b) {
            return a.freshness > b.freshness;
        });
    } else if (filter == QStringLiteral("top")) {
        std::sort(result.begin(), result.end(), [](const Place &a, const Place &b) {
            const double scoreA = a.baseLikes - a.baseDislikes * 2.0;
            const double scoreB = b.baseLikes - b.baseDislikes * 2.0;
            return scoreA > scoreB;
        });
    } else if (filter == QStringLiteral("demo")) {
        QVector<Place> demos;
        for (const auto &place : result) {
            if (place.demo)
                demos.append(place);
        }
        return demos;
    } else {
        std::sort(result.begin(), result.end(), [](const Place &a, const Place &b) {
            return a.playing > b.playing;
        });
    }
    return result;
}

const QVector<ActivityEntry> &Store::activity() const
{
    return m_activity;
}

const QVector<NotificationEntry> &Store::notifications() const
{
    return m_notifications;
}

int Store::myVote(const QString &placeId) const
{
    return m_votes.value(placeId, 0);
}

int Store::likes(const QString &placeId) const
{
    const Place p = place(placeId);
    return p.baseLikes + (myVote(placeId) > 0 ? 1 : 0);
}

int Store::dislikes(const QString &placeId) const
{
    const Place p = place(placeId);
    return p.baseDislikes + (myVote(placeId) < 0 ? 1 : 0);
}

void Store::vote(const QString &placeId, int direction)
{
    if (direction != 0)
        direction = direction > 0 ? 1 : -1;
    if (m_votes.value(placeId, 0) == direction)
        m_votes.remove(placeId);
    else if (direction == 0)
        m_votes.remove(placeId);
    else
        m_votes.insert(placeId, direction);
    save();
    emit votesChanged(placeId);
}

bool Store::isFavorite(const QString &placeId) const
{
    return m_favorites.contains(placeId);
}

int Store::favoritesCount() const
{
    return m_favorites.size();
}

void Store::toggleFavorite(const QString &placeId)
{
    if (m_favorites.contains(placeId))
        m_favorites.remove(placeId);
    else
        m_favorites.insert(placeId);
    save();
    emit favoritesChanged(placeId);
}

Person *Store::findPerson(const QString &id)
{
    for (auto &person : m_people) {
        if (person.id == id)
            return &person;
    }
    return nullptr;
}

void Store::acceptRequest(const QString &personId)
{
    if (Person *person = findPerson(personId)) {
        person->kind = QStringLiteral("friend");
        person->status = QStringLiteral("Недавно добавлен(а)");
        save();
        emit friendsChanged();
    }
}

void Store::declineRequest(const QString &personId)
{
    if (Person *person = findPerson(personId)) {
        person->kind = QStringLiteral("suggested");
        person->status = QStringLiteral("Заявка отклонена");
        save();
        emit friendsChanged();
    }
}

void Store::removeFriend(const QString &personId)
{
    if (Person *person = findPerson(personId)) {
        person->kind = QStringLiteral("suggested");
        person->status = QStringLiteral("Вы больше не друзья");
        save();
        emit friendsChanged();
    }
}

void Store::addFriend(const QString &personId)
{
    if (Person *person = findPerson(personId)) {
        person->kind = QStringLiteral("friend");
        person->status = QStringLiteral("Недавно добавлен(а)");
        save();
        emit friendsChanged();
    }
}

void Store::markDemoSeen()
{
    m_settings.insert(QStringLiteral("demoSeen"), true);
    save();
}

bool Store::demoSeen() const
{
    return m_settings.value(QStringLiteral("demoSeen")).toBool(false);
}

QString Store::theme() const
{
    return m_settings.value(QStringLiteral("theme")).toString(QStringLiteral("classic"));
}

void Store::setTheme(const QString &themeId)
{
    Theme::setCurrentId(themeId);
    m_settings.insert(QStringLiteral("theme"), Theme::currentId());
    save();
    emit settingsChanged();
}

QVariant Store::setting(const QString &key, const QVariant &fallback) const
{
    if (m_settings.contains(key))
        return m_settings.value(key).toVariant();
    return fallback;
}

void Store::setSetting(const QString &key, const QVariant &value)
{
    if (value.userType() == QMetaType::Bool)
        m_settings.insert(key, value.toBool());
    else if (value.userType() == QMetaType::Int)
        m_settings.insert(key, value.toInt());
    else
        m_settings.insert(key, value.toString());
    save();
    emit settingsChanged();
}

void Store::resetSettings()
{
    m_settings = defaults();
    Theme::setCurrentId(QStringLiteral("classic"));
    save();
    emit settingsChanged();
}

void Store::updateProfile(const QString &displayName, const QString &bio, const QColor &color, const QString &face)
{
    m_profile.displayName = displayName.trimmed().isEmpty() ? m_profile.username : displayName.trimmed();
    m_profile.bio = bio.left(160);
    m_profile.avatarColor = color;
    m_profile.face = face;
    if (!m_guest) {
        const QString key = m_profile.username.toLower();
        if (m_accounts.contains(key)) {
            QJsonObject account = m_accounts.value(key).toObject();
            account.insert(QStringLiteral("display"), m_profile.displayName);
            account.insert(QStringLiteral("bio"), m_profile.bio);
            account.insert(QStringLiteral("color"), color.name());
            account.insert(QStringLiteral("face"), face);
            m_accounts.insert(key, account);
        }
    }
    save();
    emit profileChanged();
}

bool Store::changePassword(const QString &oldPassword, const QString &newPassword, QString *error)
{
    if (m_guest) {
        if (error)
            *error = QStringLiteral("В демо-режиме пароль изменить нельзя");
        return false;
    }
    const QString key = m_profile.username.toLower();
    if (!m_accounts.contains(key)) {
        if (error)
            *error = QStringLiteral("Аккаунт не найден");
        return false;
    }
    QJsonObject account = m_accounts.value(key).toObject();
    const QString salt = account.value(QStringLiteral("salt")).toString();
    if (hashPassword(salt, oldPassword) != account.value(QStringLiteral("hash")).toString()) {
        if (error)
            *error = QStringLiteral("Текущий пароль указан неверно");
        return false;
    }
    if (newPassword.size() < 6) {
        if (error)
            *error = QStringLiteral("Новый пароль слишком короткий");
        return false;
    }
    const QString newSalt = makeSalt();
    account.insert(QStringLiteral("salt"), newSalt);
    account.insert(QStringLiteral("hash"), hashPassword(newSalt, newPassword));
    m_accounts.insert(key, account);
    save();
    return true;
}

void Store::eraseAllData()
{
    m_accounts = QJsonObject();
    m_settings = defaults();
    m_votes.clear();
    m_favorites.clear();
    seed();
    Theme::setCurrentId(QStringLiteral("classic"));
    QFile::remove(dataFilePath());
    emit settingsChanged();
    emit friendsChanged();
    emit dataErased();
}

