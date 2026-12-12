#pragma once

#include "NetworkSession.h"

#include <QWidget>

class QCloseEvent;
class QShowEvent;
class QLabel;
class GameView;

class GameWindow : public QWidget
{
    Q_OBJECT
public:
    GameWindow(const QString &placeTitle, const QString &placeId, const QString &username,
               NetworkSession::Mode mode, const QString &host, quint16 port,
               const QString &serverName, QWidget *parent = nullptr);

    GameView *view() const { return m_view; }

signals:
    void closed();

protected:
    void closeEvent(QCloseEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    QLabel *m_titleLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    GameView *m_view = nullptr;
    NetworkSession *m_session = nullptr;
    NetworkSession::Mode m_mode = NetworkSession::Mode::Offline;
};
