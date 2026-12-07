#pragma once

#include <QDate>
#include <QPixmap>
#include <QWidget>

class QCloseEvent;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;

class AuthWindow : public QWidget
{
    Q_OBJECT
public:
    explicit AuthWindow(QWidget *parent = nullptr);

    void prepareForShow();
    void retranslate();

signals:
    void authenticated();

protected:
    void paintEvent(QPaintEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    QWidget *buildNavBar();
    QWidget *buildHero();
    QWidget *buildCard();
    QWidget *buildRegisterForm();
    QWidget *buildLoginForm();

    void setMode(int mode);
    void submitRegistration();
    void submitLoginForm();
    void submitNavLogin();
    void finishAuth();
    void showRegisterError(const QString &text);
    void showLoginError(const QString &text);
    QDate selectedBirthday(bool *complete) const;

    QPixmap m_background;

    QLineEdit *m_navUser = nullptr;
    QLineEdit *m_navPass = nullptr;

    QStackedWidget *m_forms = nullptr;
    QPushButton *m_tabRegister = nullptr;
    QPushButton *m_tabLogin = nullptr;

    QLineEdit *m_regUser = nullptr;
    QLineEdit *m_regPass = nullptr;
    QLineEdit *m_regConfirm = nullptr;
    QComboBox *m_day = nullptr;
    QComboBox *m_month = nullptr;
    QComboBox *m_year = nullptr;
    QPushButton *m_genderM = nullptr;
    QPushButton *m_genderF = nullptr;
    QLabel *m_registerError = nullptr;

    QLineEdit *m_loginUser = nullptr;
    QLineEdit *m_loginPass = nullptr;
    QLabel *m_loginError = nullptr;
    QString m_builtLanguage;
};
