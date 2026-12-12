#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;

class AuthWindow : public QWidget
{
    Q_OBJECT
public:
    explicit AuthWindow(QWidget *parent = nullptr);

    void prepareForShow();

signals:
    void authenticated();

private:
    void submit();

    QLineEdit *m_nick = nullptr;
    QLabel *m_error = nullptr;
};
