#pragma once

#include <QByteArray>
#include <QHash>
#include <QObject>
#include <QString>
#include <QTcpServer>
#include <QTcpSocket>

class QTimer;
class QUdpSocket;

class NetworkSession : public QObject
{
    Q_OBJECT
public:
    enum class Mode { Offline, Host, Client };
    Q_ENUM(Mode)

    explicit NetworkSession(QObject *parent = nullptr);
    ~NetworkSession() override;

    bool startHost(const QString &serverName, const QString &place, const QString &playerName);
    bool startClient(const QString &host, quint16 port, const QString &playerName);
    void shutdown();

    Mode mode() const { return m_mode; }
    quint16 port() const { return m_port; }
    QString serverName() const { return m_serverName; }
    int peerCount() const { return m_peers.size(); }

    void broadcast(const QString &line, int exceptPeer = -1);
    void sendToServer(const QString &line);
    void sendToPeer(int peerId, const QString &line);
    void kickPeer(int peerId, const QString &code, const QString &reason);
    void banPeer(int peerId, const QString &code, const QString &reason, int minutes);

signals:
    void peerJoined(int id, const QString &name);
    void peerLeft(int id);
    void peerLine(int id, const QString &line);
    void serverLine(const QString &line);
    void hostStarted(quint16 port, const QString &name);
    void closed(const QString &code, const QString &reason);
    void logMessage(const QString &text);

private:
    struct Peer
    {
        QTcpSocket *socket = nullptr;
        QString name;
        QByteArray buffer;
    };

    void handleNewConnection();
    void handlePeerReady(int id);
    void handlePeerDisconnected(int id);
    void announce();
    void broadcastAnnouncements();
    bool nicknameAllowed(const QString &name) const;
    bool isBanned(const QString &name);
    void disconnectPeer(int id);
    void reject(QTcpSocket *socket, const QString &code, const QString &reason);
    void startClientTimeout();

    Mode m_mode = Mode::Offline;
    QTcpServer *m_server = nullptr;
    QTcpSocket *m_socket = nullptr;
    QUdpSocket *m_udp = nullptr;
    QTimer *m_announceTimer = nullptr;
    QTimer *m_connectTimer = nullptr;

    QHash<int, Peer> m_peers;
    QHash<QString, qint64> m_bans;
    int m_nextPeerId = 1;
    int m_myId = 0;
    quint16 m_port = 0;
    QString m_serverName;
    QString m_place;
    QString m_playerName;
    QByteArray m_clientBuffer;
    bool m_clientReady = false;
};
