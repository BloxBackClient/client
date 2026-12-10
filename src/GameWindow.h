#pragma once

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
               QWidget *parent = nullptr);

    GameView *view() const { return m_view; }

signals:
    void closed();

protected:
    void closeEvent(QCloseEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    QLabel *m_titleLabel = nullptr;
    GameView *m_view = nullptr;
};
