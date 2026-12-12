#pragma once

#include <QMainWindow>

class QLabel;
class QVBoxLayout;
class ServerBrowser;
struct ServerInfo;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

signals:
    void loggedOut();

private:
    void buildUi();
    void refreshServers();
    void play();
    void createServer();
    void joinServer(const ServerInfo &server);
    void openSettings();
    void updateProfile();

    ServerBrowser *m_browser = nullptr;
    QVBoxLayout *m_serverLayout = nullptr;
    QLabel *m_nickLabel = nullptr;
};
