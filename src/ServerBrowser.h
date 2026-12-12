#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QVector>

class QUdpSocket;
class QTimer;

struct ServerInfo
{
    QString address;
    quint16 port = 0;
    QString name;
    QString place;
    int players = 0;
    int maxPlayers = 16;
    qint64 lastSeen = 0;
};

class ServerBrowser : public QObject
{
    Q_OBJECT
public:
    explicit ServerBrowser(QObject *parent = nullptr);

    QVector<ServerInfo> servers() const;
    void refresh();

signals:
    void serversChanged();

private:
    void readPending();
    void prune();

    QUdpSocket *m_socket = nullptr;
    QTimer *m_timer = nullptr;
    QHash<QString, ServerInfo> m_servers;
};
