#include "ServerBrowser.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QHostAddress>
#include <QNetworkDatagram>

#include <algorithm>
#include <QTimer>
#include <QUdpSocket>

namespace
{
constexpr quint16 kDiscoveryPort = 27016;
constexpr qint64 kServerTimeToLive = 5000;

// Prefer the Radmin VPN range, then classic LAN ranges, then anything else.
int addressPriority(const QString &address)
{
    if (address.startsWith(QLatin1String("26.")))
        return 0;
    if (address.startsWith(QLatin1String("10.")) || address.startsWith(QLatin1String("192.168."))
        || address.startsWith(QLatin1String("172.16.")) || address.startsWith(QLatin1String("172.17."))
        || address.startsWith(QLatin1String("172.18.")) || address.startsWith(QLatin1String("172.19."))
        || address.startsWith(QLatin1String("172.2")) || address.startsWith(QLatin1String("172.30."))
        || address.startsWith(QLatin1String("172.31.")))
        return 1;
    return 2;
}
} // namespace

ServerBrowser::ServerBrowser(QObject *parent)
    : QObject(parent)
{
    m_socket = new QUdpSocket(this);
    m_socket->bind(QHostAddress::AnyIPv4, kDiscoveryPort,
                   QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    connect(m_socket, &QUdpSocket::readyRead, this, &ServerBrowser::readPending);

    m_timer = new QTimer(this);
    m_timer->setInterval(1500);
    connect(m_timer, &QTimer::timeout, this, [this] {
        prune();
        emit serversChanged();
    });
    m_timer->start();
}

QVector<ServerInfo> ServerBrowser::servers() const
{
    QVector<ServerInfo> list;
    list.reserve(m_servers.size());
    for (const ServerInfo &server : m_servers)
        list.append(server);
    std::sort(list.begin(), list.end(), [](const ServerInfo &a, const ServerInfo &b) {
        if (a.name != b.name)
            return a.name < b.name;
        return a.port < b.port;
    });
    return list;
}

void ServerBrowser::refresh()
{
    prune();
    emit serversChanged();
}

void ServerBrowser::prune()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    for (auto it = m_servers.begin(); it != m_servers.end();) {
        if (now - it.value().lastSeen > kServerTimeToLive)
            it = m_servers.erase(it);
        else
            ++it;
    }
}

void ServerBrowser::readPending()
{
    bool changed = false;
    while (m_socket->hasPendingDatagrams()) {
        const QNetworkDatagram datagram = m_socket->receiveDatagram();
        const QJsonDocument document = QJsonDocument::fromJson(datagram.data());
        if (!document.isObject())
            continue;
        const QJsonObject object = document.object();
        if (object.value(QStringLiteral("app")).toString() != QLatin1String("bloxback"))
            continue;
        const int port = object.value(QStringLiteral("port")).toInt();
        if (port <= 0 || port > 65535)
            continue;
        ServerInfo info;
        info.address = datagram.senderAddress().toString();
        info.port = static_cast<quint16>(port);
        info.name = object.value(QStringLiteral("name")).toString(QStringLiteral("LOCALSERVER"));
        info.place = object.value(QStringLiteral("place")).toString();
        info.players = object.value(QStringLiteral("players")).toInt(1);
        info.maxPlayers = object.value(QStringLiteral("max")).toInt(16);
        info.lastSeen = QDateTime::currentMSecsSinceEpoch();
        // The same host is announced on every interface (LAN, Radmin, virtual
        // adapters). Keep one entry and prefer the Radmin address.
        const QString key = info.name + QLatin1Char('|') + QString::number(info.port);
        const auto existing = m_servers.find(key);
        if (existing != m_servers.end()) {
            if (addressPriority(info.address) < addressPriority(existing.value().address))
                existing.value().address = info.address;
            existing.value().players = info.players;
            existing.value().lastSeen = info.lastSeen;
        } else {
            m_servers.insert(key, info);
        }
        changed = true;
    }
    if (changed)
        emit serversChanged();
}
