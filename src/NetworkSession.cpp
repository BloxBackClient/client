#include "NetworkSession.h"

#include <QDateTime>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <QRegularExpression>
#include <QTimer>
#include <QUdpSocket>

namespace
{
constexpr quint16 kDiscoveryPort = 27016;
constexpr quint16 kHostPort = 27015;
constexpr int kMaxPlayers = 16;
constexpr int kMaxLine = 4096;

QString sanitizeLine(QString line)
{
    line.replace(QLatin1Char('\n'), QLatin1Char(' '));
    line.replace(QLatin1Char('\r'), QLatin1Char(' '));
    return line;
}

QString peerKey(const QHostAddress &address, quint16 port)
{
    return address.toString() + QLatin1Char(':') + QString::number(port);
}
} // namespace

NetworkSession::NetworkSession(QObject *parent)
    : QObject(parent)
{
}

NetworkSession::~NetworkSession()
{
    shutdown();
}

bool NetworkSession::nicknameAllowed(const QString &name) const
{
    static const QRegularExpression pattern(QStringLiteral("^[A-Za-z0-9_-]{3,20}$"));
    return pattern.match(name).hasMatch();
}

bool NetworkSession::isBanned(const QString &name)
{
    const QString key = name.toLower();
    const auto it = m_bans.find(key);
    if (it == m_bans.end())
        return false;
    if (it.value() <= QDateTime::currentMSecsSinceEpoch()) {
        m_bans.erase(it);
        return false;
    }
    return true;
}

bool NetworkSession::startHost(const QString &serverName, const QString &place,
                               const QString &playerName)
{
    shutdown();
    m_mode = Mode::Host;
    m_serverName = serverName;
    m_place = place;
    m_playerName = playerName;

    m_server = new QTcpServer(this);
    if (!m_server->listen(QHostAddress::Any, kHostPort))
        m_server->listen(QHostAddress::Any, 0);
    if (!m_server->isListening()) {
        emit closed(QStringLiteral("502"), QStringLiteral("Cannot open a local server"));
        return false;
    }
    m_port = m_server->serverPort();
    connect(m_server, &QTcpServer::newConnection, this, &NetworkSession::handleNewConnection);

    m_udp = new QUdpSocket(this);
    m_announceTimer = new QTimer(this);
    m_announceTimer->setInterval(1000);
    connect(m_announceTimer, &QTimer::timeout, this, &NetworkSession::broadcastAnnouncements);
    m_announceTimer->start();
    broadcastAnnouncements();

    emit logMessage(QStringLiteral("LOCALSERVER started on port %1").arg(m_port));
    emit hostStarted(m_port, m_serverName);
    return true;
}

bool NetworkSession::startClient(const QString &host, quint16 port, const QString &playerName)
{
    shutdown();
    m_mode = Mode::Client;
    m_playerName = playerName;
    m_port = port;
    m_clientReady = false;
    m_clientBuffer.clear();

    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::connected, this, [this] {
        m_socket->write("HELLO|" + m_playerName.toUtf8() + "\n");
        m_socket->flush();
    });
    connect(m_socket, &QTcpSocket::readyRead, this, [this] {
        m_clientBuffer.append(m_socket->readAll());
        while (true) {
            const int index = m_clientBuffer.indexOf('\n');
            if (index < 0)
                break;
            const QByteArray raw = m_clientBuffer.left(index).trimmed();
            m_clientBuffer.remove(0, index + 1);
            if (raw.size() > kMaxLine)
                continue;
            const QString line = QString::fromUtf8(raw);
            if (line.startsWith(QLatin1String("welcome|"))) {
                m_myId = line.section(QLatin1Char('|'), 1, 1).toInt();
                m_clientReady = true;
                if (m_connectTimer)
                    m_connectTimer->stop();
                emit serverLine(line);
            } else if (line.startsWith(QLatin1String("ERR|"))) {
                const QString code = line.section(QLatin1Char('|'), 1, 1);
                const QString reason = line.section(QLatin1Char('|'), 2);
                emit serverLine(QStringLiteral("kicked|%1|%2").arg(code, reason));
                QTimer::singleShot(30, this, [this, code, reason] {
                    if (m_socket)
                        m_socket->disconnectFromHost();
                    emit closed(code, reason);
                });
            } else {
                emit serverLine(line);
            }
        }
    });
    connect(m_socket, &QTcpSocket::disconnected, this, [this] {
        if (m_mode != Mode::Client)
            return;
        if (m_clientReady)
            emit closed(QStringLiteral("502"), QStringLiteral("Connection to the server was lost"));
    });
    connect(m_socket, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        if (m_mode != Mode::Client || m_clientReady)
            return;
        if (m_connectTimer)
            m_connectTimer->stop();
        emit closed(QStringLiteral("502"), QStringLiteral("Cannot connect (check the network)"));
    });

    startClientTimeout();
    m_socket->connectToHost(host, port);
    return true;
}

void NetworkSession::startClientTimeout()
{
    m_connectTimer = new QTimer(this);
    m_connectTimer->setSingleShot(true);
    m_connectTimer->setInterval(6000);
    connect(m_connectTimer, &QTimer::timeout, this, [this] {
        if (m_clientReady)
            return;
        if (m_socket)
            m_socket->abort();
        emit closed(QStringLiteral("502"), QStringLiteral("Connection timed out"));
    });
    m_connectTimer->start();
}

void NetworkSession::shutdown()
{
    if (m_announceTimer)
        m_announceTimer->stop();
    if (m_connectTimer) {
        m_connectTimer->stop();
        m_connectTimer->deleteLater();
        m_connectTimer = nullptr;
    }
    if (m_socket) {
        m_socket->disconnect(this);
        m_socket->abort();
        m_socket->deleteLater();
        m_socket = nullptr;
    }
    for (auto it = m_peers.begin(); it != m_peers.end(); ++it) {
        if (it.value().socket) {
            it.value().socket->disconnect(this);
            it.value().socket->abort();
            it.value().socket->deleteLater();
        }
    }
    m_peers.clear();
    if (m_server) {
        m_server->close();
        m_server->deleteLater();
        m_server = nullptr;
    }
    if (m_udp) {
        m_udp->close();
        m_udp->deleteLater();
        m_udp = nullptr;
    }
    m_mode = Mode::Offline;
    m_clientReady = false;
}

void NetworkSession::handleNewConnection()
{
    while (m_server && m_server->hasPendingConnections()) {
        QTcpSocket *socket = m_server->nextPendingConnection();
        if (m_peers.size() >= kMaxPlayers) {
            reject(socket, QStringLiteral("KICK"), QStringLiteral("Server is full"));
            continue;
        }
        const int id = m_nextPeerId++;
        Peer peer;
        peer.socket = socket;
        m_peers.insert(id, peer);

        connect(socket, &QTcpSocket::readyRead, this, [this, id] { handlePeerReady(id); });
        connect(socket, &QTcpSocket::disconnected, this, [this, id] { handlePeerDisconnected(id); });
    }
}

void NetworkSession::reject(QTcpSocket *socket, const QString &code, const QString &reason)
{
    if (!socket)
        return;
    socket->write(QStringLiteral("ERR|%1|%2\n").arg(code, reason).toUtf8());
    socket->flush();
    socket->disconnectFromHost();
    socket->deleteLater();
}

void NetworkSession::handlePeerReady(int id)
{
    auto it = m_peers.find(id);
    if (it == m_peers.end() || !it.value().socket)
        return;
    QTcpSocket *socket = it.value().socket;
    QByteArray &pending = it.value().buffer;
    pending.append(socket->readAll());
    while (true) {
        const int index = pending.indexOf('\n');
        if (index < 0)
            break;
        const QByteArray raw = pending.left(index).trimmed();
        pending.remove(0, index + 1);
        if (raw.isEmpty() || raw.size() > kMaxLine)
            continue;
        const QString line = QString::fromUtf8(raw);

        if (it.value().name.isEmpty()) {
            if (!line.startsWith(QLatin1String("HELLO|"))) {
                reject(socket, QStringLiteral("DIED"), QStringLiteral("Handshake expected"));
                m_peers.remove(id);
                return;
            }
            const QString name = line.section(QLatin1Char('|'), 1, 1).trimmed();
            if (!nicknameAllowed(name)) {
                reject(socket, QStringLiteral("DIED"), QStringLiteral("Forbidden characters in nickname"));
                m_peers.remove(id);
                return;
            }
            if (isBanned(name)) {
                reject(socket, QStringLiteral("BAN"), QStringLiteral("You are banned on this server"));
                m_peers.remove(id);
                return;
            }
            if (name.compare(m_playerName, Qt::CaseInsensitive) == 0) {
                reject(socket, QStringLiteral("DIED"), QStringLiteral("Nickname is already in use"));
                m_peers.remove(id);
                return;
            }
            for (auto other = m_peers.begin(); other != m_peers.end(); ++other) {
                if (other.key() != id && other.value().name.compare(name, Qt::CaseInsensitive) == 0) {
                    reject(socket, QStringLiteral("DIED"), QStringLiteral("Nickname is already in use"));
                    m_peers.remove(id);
                    return;
                }
            }
            it.value().name = name;
            socket->write(QStringLiteral("welcome|%1\n").arg(id).toUtf8());
            socket->flush();
            emit peerJoined(id, name);
            continue;
        }

        emit peerLine(id, line);
    }
}

void NetworkSession::handlePeerDisconnected(int id)
{
    auto it = m_peers.find(id);
    if (it == m_peers.end())
        return;
    const QString name = it.value().name;
    if (it.value().socket)
        it.value().socket->deleteLater();
    m_peers.erase(it);
    if (!name.isEmpty())
        emit logMessage(QStringLiteral("%1 disconnected").arg(name));
    emit peerLeft(id);
}

void NetworkSession::broadcast(const QString &line, int exceptPeer)
{
    const QByteArray payload = sanitizeLine(line).toUtf8() + '\n';
    for (auto it = m_peers.begin(); it != m_peers.end(); ++it) {
        if (it.key() == exceptPeer)
            continue;
        if (it.value().socket && it.value().socket->state() == QAbstractSocket::ConnectedState) {
            it.value().socket->write(payload);
            it.value().socket->flush();
        }
    }
}

void NetworkSession::sendToServer(const QString &line)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    m_socket->write(sanitizeLine(line).toUtf8() + '\n');
    m_socket->flush();
}

void NetworkSession::sendToPeer(int peerId, const QString &line)
{
    auto it = m_peers.find(peerId);
    if (it == m_peers.end() || !it.value().socket)
        return;
    it.value().socket->write(sanitizeLine(line).toUtf8() + '\n');
    it.value().socket->flush();
}

void NetworkSession::disconnectPeer(int id)
{
    auto it = m_peers.find(id);
    if (it == m_peers.end())
        return;
    if (it.value().socket) {
        QTcpSocket *socket = it.value().socket;
        socket->flush();
        QTimer::singleShot(120, socket, [socket] { socket->disconnectFromHost(); });
    }
}

void NetworkSession::kickPeer(int peerId, const QString &code, const QString &reason)
{
    sendToPeer(peerId, QStringLiteral("kicked|%1|%2").arg(code, sanitizeLine(reason)));
    disconnectPeer(peerId);
}

void NetworkSession::banPeer(int peerId, const QString &code, const QString &reason, int minutes)
{
    auto it = m_peers.find(peerId);
    if (it != m_peers.end() && !it.value().name.isEmpty()) {
        m_bans.insert(it.value().name.toLower(),
                      QDateTime::currentMSecsSinceEpoch() + qint64(qMax(1, minutes)) * 60000);
    }
    sendToPeer(peerId, QStringLiteral("kicked|%1|%2").arg(code, sanitizeLine(reason)));
    disconnectPeer(peerId);
}

void NetworkSession::broadcastAnnouncements()
{
    if (m_mode != Mode::Host || !m_udp)
        return;

    QJsonObject object;
    object.insert(QStringLiteral("app"), QStringLiteral("bloxback"));
    object.insert(QStringLiteral("v"), 1);
    object.insert(QStringLiteral("port"), static_cast<int>(m_port));
    object.insert(QStringLiteral("name"), m_serverName);
    object.insert(QStringLiteral("place"), m_place);
    object.insert(QStringLiteral("players"), m_peers.size() + 1);
    object.insert(QStringLiteral("max"), kMaxPlayers);
    const QByteArray payload = QJsonDocument(object).toJson(QJsonDocument::Compact);

    QList<QHostAddress> targets;
    targets << QHostAddress(QHostAddress::Broadcast) << QHostAddress(QStringLiteral("127.0.0.1"));
    const auto interfaces = QNetworkInterface::allInterfaces();
    for (const QNetworkInterface &iface : interfaces) {
        if (!(iface.flags() & QNetworkInterface::IsUp)
            || !(iface.flags() & QNetworkInterface::IsRunning)
            || (iface.flags() & QNetworkInterface::IsLoopBack))
            continue;
        for (const QNetworkAddressEntry &entry : iface.addressEntries()) {
            if (entry.ip().protocol() != QAbstractSocket::IPv4Protocol)
                continue;
            const quint32 ip = entry.ip().toIPv4Address();
            const quint32 mask = entry.netmask().toIPv4Address();
            if (mask == 0)
                continue;
            const quint32 broadcast = (ip & mask) | ~mask;
            const QString broadcastText = QStringLiteral("%1.%2.%3.%4")
                                              .arg((broadcast >> 24) & 0xFF)
                                              .arg((broadcast >> 16) & 0xFF)
                                              .arg((broadcast >> 8) & 0xFF)
                                              .arg(broadcast & 0xFF);
            targets << QHostAddress(broadcastText);
        }
    }
    for (const QHostAddress &address : targets)
        m_udp->writeDatagram(payload, address, kDiscoveryPort);
}
