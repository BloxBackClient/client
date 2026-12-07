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
    Theme::setCurrentId(Store::instance().theme());

    app.setStyleSheet(Theme::styleSheet());
    QPalette palette = app.palette();
    palette.setColor(QPalette::PlaceholderText, Theme::palette().muted);
    app.setPalette(palette);

    auto *auth = new AuthWindow;
    QObject::connect(auth, &AuthWindow::authenticated, &app, [auth, &app] {
        auto *window = new MainWindow;
        window->show();
        auth->hide();
        QObject::connect(window, &MainWindow::loggedOut, &app, [auth, window] {
            auth->prepareForShow();
            auth->show();
            auth->raise();
            window->deleteLater();
        });
    });

    auth->show();
    return app.exec();
}
