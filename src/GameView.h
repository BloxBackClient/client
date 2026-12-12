#pragma once

#include <QElapsedTimer>
#include <QWidget>

class QTimer;
class LuaEngine;
class NetworkSession;

class GameView : public QWidget
{
    Q_OBJECT
public:
    explicit GameView(const QString &placeId, const QString &username,
                      const QString &clientVersion, const QString &mode,
                      NetworkSession *session, QWidget *parent = nullptr);
    ~GameView() override;

    QString engineError() const;

signals:
    void leaveRequested();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void onTick();
    void updateCursor();
    static QString keyName(QKeyEvent *event);

    LuaEngine *m_engine = nullptr;
    QTimer *m_timer = nullptr;
    QElapsedTimer m_clock;
    qint64 m_lastTick = 0;
    bool m_ready = false;
};
