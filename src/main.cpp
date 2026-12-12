#include "AuthWindow.h"
#include "I18n.h"
#include "MainWindow.h"
#include "Store.h"
#include "Theme.h"

#include <QApplication>
#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QLocale>
#include <QPalette>
#include <QStringList>

namespace
{
void loadFonts()
{
    const QStringList files = {
        QStringLiteral(":/assets/fonts/SourceSans3-Regular.ttf"),
        QStringLiteral(":/assets/fonts/SourceSans3-Semibold.ttf"),
        QStringLiteral(":/assets/fonts/SourceSans3-Bold.ttf"),
        QStringLiteral(":/assets/fonts/SourceSans3-It.ttf")
    };
    for (const QString &file : files)
        QFontDatabase::addApplicationFont(file);

    QFont font(QStringLiteral("Source Sans 3"));
    font.setPixelSize(14);
    font.setStyleStrategy(QFont::PreferAntialias);
    QApplication::setFont(font);
}
} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("BloxBackClient"));
    QApplication::setOrganizationDomain(QStringLiteral("bloxback.local"));
    QApplication::setApplicationName(QStringLiteral("BloxBack"));
    QApplication::setApplicationVersion(Store::version());
    QApplication::setApplicationDisplayName(QStringLiteral("BloxBack"));
    QGuiApplication::setDesktopFileName(QStringLiteral("bloxback"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/assets/images/logo.png")));

    QLocale::setDefault(QLocale(QLocale::Russian, QLocale::Russia));

    loadFonts();
    Store::instance().init();
    I18n::instance().setLanguage(Store::instance().language());
    Theme::setCurrentId(QStringLiteral("classic"));

    app.setStyleSheet(Theme::styleSheet());
    QPalette palette = app.palette();
    palette.setColor(QPalette::PlaceholderText, Theme::palette().muted);
    app.setPalette(palette);

    auto *auth = new AuthWindow;
    auto openMain = [auth] {
        auto *window = new MainWindow;
        window->show();
        window->raise();
        window->activateWindow();
        auth->hide();
        QObject::connect(window, &MainWindow::loggedOut, auth, [auth, window] {
            auth->prepareForShow();
            auth->show();
            auth->raise();
            window->deleteLater();
        });
    };

    QObject::connect(auth, &AuthWindow::authenticated, &app, openMain);

    if (Store::instance().isLoggedIn())
        openMain();
    else
        auth->show();

    return app.exec();
}
