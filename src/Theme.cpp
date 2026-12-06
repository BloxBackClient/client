#include "Theme.h"

#include <QStringList>

namespace Theme
{
static QString s_current = QStringLiteral("classic");

const QVector<Palette> &palettes()
{
    static const QVector<Palette> list = {
        {QStringLiteral("classic"), QStringLiteral("Классика"),
         QColor("#E8EDF2"), QColor("#FFFFFF"), QColor("#F2F5F8"), QColor("#CBD5DE"), QColor("#AEBBC7"),
         QColor("#22313F"), QColor("#6C7D8C"), QColor("#2F6FA8"), QColor("#275F91"), QColor("#FFFFFF"),
         QColor("#2F6FA8"), QColor("#275F91"), QColor("#1F4E79"), QColor("#00A651"), QColor("#008C44"),
         QColor("#D9534F"), QColor("#C4433F"), QColor("#DA291C"), QColor("#FFFFFF"), QColor("#B9C5D1"),
         QColor("#E4EBF2"), QColor("#3B5266"), QColor("#FFF3F1")},
        {QStringLiteral("midnight"), QStringLiteral("Полночь"),
         QColor("#11171E"), QColor("#1A232D"), QColor("#22303C"), QColor("#2D3D4C"), QColor("#415568"),
         QColor("#E9F0F6"), QColor("#95A7B7"), QColor("#0D141C"), QColor("#18232F"), QColor("#F2F7FB"),
         QColor("#3F8FD6"), QColor("#57A2E4"), QColor("#2F76B4"), QColor("#17A55A"), QColor("#1DBB68"),
         QColor("#E0645F"), QColor("#EC7A75"), QColor("#E23B2E"), QColor("#1F2A35"), QColor("#354859"),
         QColor("#253442"), QColor("#C6D5E2"), QColor("#2A1E1E")},
        {QStringLiteral("daybreak"), QStringLiteral("Рассвет"),
         QColor("#F4F1EC"), QColor("#FFFFFF"), QColor("#F7F4EF"), QColor("#DDD5CA"), QColor("#C5BBAD"),
         QColor("#2C3038"), QColor("#78736C"), QColor("#26313B"), QColor("#33414D"), QColor("#FFFFFF"),
         QColor("#2F6FA8"), QColor("#275F91"), QColor("#1F4E79"), QColor("#0F9D58"), QColor("#0C8449"),
         QColor("#C9524D"), QColor("#B4433E"), QColor("#D8342A"), QColor("#FFFFFF"), QColor("#C9C0B4"),
         QColor("#EDE7DE"), QColor("#4B463F"), QColor("#FBEDEA")},
        {QStringLiteral("crimson"), QStringLiteral("Багровая"),
         QColor("#191214"), QColor("#241A1D"), QColor("#2E2125"), QColor("#443136"), QColor("#5C4047"),
         QColor("#F6ECEE"), QColor("#B39AA0"), QColor("#2A151A"), QColor("#3A1D24"), QColor("#FFF5F5"),
         QColor("#C93C36"), QColor("#DB4A44"), QColor("#A92E29"), QColor("#1C9C58"), QColor("#22B365"),
         QColor("#E2574F"), QColor("#EF6A62"), QColor("#E01B24"), QColor("#332428"), QColor("#533B41"),
         QColor("#38262A"), QColor("#E8C9CD"), QColor("#3A2022")}
    };
    return list;
}

const Palette &palette(const QString &id)
{
    const auto &list = palettes();
    for (const auto &item : list) {
        if (item.id == id)
            return item;
    }
    return list.first();
}

const Palette &palette()
{
    return palette(s_current);
}

QString currentId()
{
    return s_current;
}

void setCurrentId(const QString &id)
{
    const auto &list = palettes();
    for (const auto &item : list) {
        if (item.id == id) {
            s_current = id;
            return;
        }
    }
    s_current = QStringLiteral("classic");
}

QString hex(const QColor &color)
{
    return color.name(QColor::HexRgb);
}

QColor blend(const QColor &a, const QColor &b, qreal t)
{
    const qreal u = qBound(0.0, t, 1.0);
    return QColor(qRound(a.red() * (1.0 - u) + b.red() * u),
                  qRound(a.green() * (1.0 - u) + b.green() * u),
                  qRound(a.blue() * (1.0 - u) + b.blue() * u));
}

QColor readableOn(const QColor &background)
{
    return background.lightness() > 145 ? QColor("#22313F") : QColor("#FFFFFF");
}

QString styleSheet()
{
    const Palette &p = palette();
    const QString arrow = p.text.lightness() < 128 ? QStringLiteral("chevron-light") : QStringLiteral("chevron-dark");
    const QString bg = hex(p.bg);
    const QString surface = hex(p.surface);
    const QString surfaceAlt = hex(p.surfaceAlt);
    const QString border = hex(p.border);
    const QString borderStrong = hex(p.borderStrong);
    const QString text = hex(p.text);
    const QString muted = hex(p.muted);
    const QString nav = hex(p.nav);
    const QString navAlt = hex(p.navAlt);
    const QString navText = hex(p.navText);
    const QString primary = hex(p.primary);
    const QString primaryHover = hex(p.primaryHover);
    const QString primaryPressed = hex(p.primaryPressed);
    const QString success = hex(p.success);
    const QString successHover = hex(p.successHover);
    const QString danger = hex(p.danger);
    const QString dangerHover = hex(p.dangerHover);
    const QString accent = hex(p.accent);
    const QString input = hex(p.input);
    const QString inputBorder = hex(p.inputBorder);
    const QString chipBg = hex(p.chipBg);
    const QString chipText = hex(p.chipText);
    const QString banner = hex(p.banner);

    QString css;
    css += QStringLiteral(
        "* { font-family: \"Source Sans 3\"; }\n"
        "QWidget { color: %1; font-size: 14px; }\n"
        "QMainWindow, QWidget#AppRoot, QWidget#PageCanvas { background: %2; }\n"
        "QDialog { background: %3; }\n"
        "QLabel { background: transparent; }\n"
        "QToolTip { background: %3; color: %1; border: 1px solid %4; padding: 5px 8px; }\n"
        "QFrame#Card { background: %3; border: 1px solid %4; border-radius: 4px; }\n"
        "QFrame#CardAlt { background: %5; border: 1px solid %4; border-radius: 4px; }\n"
        "QFrame#NavBar { background: %6; border: none; border-bottom: 2px solid %7; }\n"
        "QFrame#Footer { background: transparent; border: none; border-top: 1px solid %4; }\n"
        "QFrame#DemoBanner { background: %21; border: 1px solid %4; border-left: 4px solid %18; border-radius: 4px; }\n"
        "QFrame#PlaceCard { background: %3; border: 1px solid %4; border-radius: 4px; }\n"
        "QFrame#PlaceCard:hover { border: 1px solid %16; }\n"
        "QFrame#FriendTile { background: %5; border: 1px solid %4; border-radius: 4px; }\n"
        "QFrame#FriendTile:hover { border: 1px solid %16; background: %3; }\n"
        "QFrame#SettingRow { background: transparent; border: none; border-bottom: 1px solid %4; }\n"
        "QLabel#H1 { font-size: 28px; font-weight: bold; }\n"
        "QLabel#H2 { font-size: 20px; font-weight: bold; }\n"
        "QLabel#H3 { font-size: 16px; font-weight: bold; }\n"
        "QLabel#Muted { color: %8; }\n"
        "QLabel#Small { font-size: 12px; color: %8; }\n"
        "QLabel#Tiny { font-size: 11px; color: %8; }\n"
        "QLabel#Error { color: %19; font-size: 13px; }\n"
        "QLabel#Brand { color: %9; font-size: 21px; font-weight: bold; letter-spacing: 1px; }\n"
        "QLabel#VersionBadge { color: %9; background: %7; border-radius: 3px; padding: 2px 6px; font-size: 10px; letter-spacing: 1px; }\n"
        "QLabel#RobuxLabel { color: %9; font-size: 13px; font-weight: bold; }\n"
        "QLabel#PlaceTitle { font-size: 14px; font-weight: bold; }\n"
        "QLabel#PlaceMeta { font-size: 11px; color: %8; }\n"
        "QLabel#VoteCount { font-size: 11px; color: %8; }\n"
        "QLabel#SectionTitle { font-size: 18px; font-weight: bold; }\n"
        "QLabel#UpsTitle { font-size: 38px; font-weight: bold; color: %19; letter-spacing: 1px; }\n"
        "QLabel#Price { font-size: 14px; font-weight: bold; color: %20; }\n"
        "QLabel#Badge { background: %12; color: %13; border-radius: 3px; padding: 2px 7px; font-size: 10px; font-weight: bold; }\n"
        "QLabel#DemoPill { background: %18; color: #FFFFFF; border-radius: 3px; padding: 2px 7px; font-size: 10px; font-weight: bold; }\n"
        "QPushButton { background: %3; color: %1; border: 1px solid %4; border-radius: 3px; padding: 7px 14px; font-size: 13px; }\n"
        "QPushButton:hover { background: %5; border-color: %14; }\n"
        "QPushButton:pressed { background: %12; }\n"
        "QPushButton:disabled { color: %8; background: %5; border-color: %4; }\n"
        "QPushButton[variant=\"primary\"] { background: %16; color: #FFFFFF; border: 1px solid %16; }\n"
        "QPushButton[variant=\"primary\"]:hover { background: %17; border-color: %17; }\n"
        "QPushButton[variant=\"primary\"]:pressed { background: %22; }\n"
        "QPushButton[variant=\"green\"] { background: %10; color: #FFFFFF; border: 1px solid %10; }\n"
        "QPushButton[variant=\"green\"]:hover { background: %11; border-color: %11; }\n"
        "QPushButton[variant=\"danger\"] { background: %19; color: #FFFFFF; border: 1px solid %19; }\n"
        "QPushButton[variant=\"danger\"]:hover { background: %21; border-color: %21; }\n"
        "QPushButton[variant=\"ghost\"] { background: transparent; border: 1px solid %14; }\n"
        "QPushButton[variant=\"ghost\"]:hover { background: %5; }\n"
        "QPushButton[variant=\"link\"] { background: transparent; border: none; color: %16; padding: 2px 2px; text-align: left; }\n"
        "QPushButton[variant=\"link\"]:hover { color: %17; text-decoration: underline; }\n"
        "QPushButton[variant=\"chip\"] { background: %3; border: 1px solid %4; border-radius: 14px; padding: 5px 13px; color: %1; }\n"
        "QPushButton[variant=\"chip\"]:hover { border-color: %16; }\n"
        "QPushButton[variant=\"chip\"]:checked { background: %16; border-color: %16; color: #FFFFFF; }\n"
        "QPushButton[variant=\"vote\"] { background: transparent; border: 1px solid transparent; padding: 3px 6px; color: %8; }\n"
        "QPushButton[variant=\"vote\"]:hover { background: %5; border-color: %4; }\n"
        "QPushButton[variant=\"vote\"]:checked { background: %12; border-color: %16; color: %16; }\n"
        "QPushButton[size=\"large\"] { padding: 11px 22px; font-size: 15px; }\n"
        "QPushButton[size=\"small\"] { padding: 4px 10px; font-size: 12px; }\n"
        "QPushButton#NavLink { background: transparent; color: %9; border: none; border-radius: 0; padding: 0 14px; font-size: 14px; font-weight: bold; }\n"
        "QPushButton#NavLink:hover { background: %7; }\n"
        "QPushButton#NavLink:checked { background: %22; }\n"
        "QPushButton#IconButton { background: transparent; border: none; padding: 4px; border-radius: 4px; }\n"
        "QPushButton#IconButton:hover { background: %5; }\n"
        "QPushButton#IconButton[nav=\"true\"] { background: transparent; }\n"
        "QPushButton#IconButton[nav=\"true\"]:hover { background: %7; }\n"
        "QPushButton#ThemeTile { background: %3; border: 1px solid %4; border-radius: 4px; padding: 8px; text-align: left; }\n"
        "QPushButton#ThemeTile:hover { border-color: %16; }\n"
        "QPushButton#ThemeTile:checked { border: 2px solid %16; background: %5; }\n"
        "QPushButton#NavUser { background: transparent; color: %9; border: none; padding: 0 6px; text-align: left; }\n"
        "QPushButton#NavUser:hover { background: %7; }\n"
        "QPushButton#NavRobux { background: transparent; color: %9; border: none; padding: 0 8px; font-weight: bold; }\n"
        "QPushButton#NavRobux:hover { background: %7; }\n"
        "QLineEdit, QTextEdit { background: %15; color: %1; border: 1px solid %14; border-radius: 3px; padding: 7px 9px; selection-background-color: %16; }\n"
        "QLineEdit:focus, QTextEdit:focus { border: 1px solid %16; }\n"
        "QLineEdit#Search { background: %3; color: %1; border: 1px solid %14; border-radius: 3px; padding: 4px 9px; }\n"
        "QComboBox { background: %15; color: %1; border: 1px solid %14; border-radius: 3px; padding: 6px 9px; min-height: 20px; }\n"
        "QComboBox:hover { border-color: %16; }\n"
        "QComboBox::drop-down { border: none; width: 24px; }\n"
        "QComboBox::down-arrow { image: url(:/assets/images/%23.png); width: 10px; height: 6px; }\n"
        "QComboBox QAbstractItemView { background: %3; color: %1; border: 1px solid %4; selection-background-color: %16; selection-color: #FFFFFF; outline: none; }\n"
        "QCheckBox { background: transparent; spacing: 8px; }\n"
        "QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid %14; border-radius: 3px; background: %15; }\n"
        "QCheckBox::indicator:checked { background: %10; border-color: %10; image: url(:/assets/images/check.png); }\n"
        "QScrollArea { background: transparent; border: none; }\n"
        "QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }\n"
        "QScrollBar::handle:vertical { background: %14; min-height: 30px; border-radius: 5px; }\n"
        "QScrollBar::handle:vertical:hover { background: %8; }\n"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }\n"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }\n"
        "QScrollBar:horizontal { background: transparent; height: 10px; }\n"
        "QScrollBar::handle:horizontal { background: %14; min-width: 30px; border-radius: 5px; }\n"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }\n"
        "QMenu { background: %3; color: %1; border: 1px solid %4; padding: 4px; }\n"
        "QMenu::item { padding: 7px 18px; border-radius: 3px; }\n"
        "QMenu::item:selected { background: %16; color: #FFFFFF; }\n"
        "QSplitter::handle { background: %4; }\n");

    const QStringList values = {
        text, bg, surface, border, surfaceAlt, nav, navAlt, muted, navText,
        success, successHover, chipBg, chipText, inputBorder, input, primary,
        primaryHover, accent, danger, dangerHover, banner, primaryPressed, arrow
    };
    for (int i = values.size(); i >= 1; --i)
        css.replace(QStringLiteral("%") + QString::number(i), values.at(i - 1));
    return css;
}

QString authStyleSheet()
{
    return QStringLiteral(
        "QWidget#AuthRoot { background: #101A24; }\n"
        "QFrame#AuthNav { background: #22313F; border: none; border-bottom: 1px solid #15222E; }\n"
        "QLabel#AuthBrand { color: #FFFFFF; font-size: 20px; font-weight: bold; letter-spacing: 1px; }\n"
        "QLabel#AuthVersion { color: #9FB4C6; font-size: 10px; letter-spacing: 1px; }\n"
        "QPushButton#AuthNavLink { background: transparent; color: #FFFFFF; border: none; padding: 0 13px; font-size: 13px; }\n"
        "QPushButton#AuthNavLink:hover { background: #2E4050; }\n"
        "QLineEdit#AuthNavField { background: #FFFFFF; color: #22313F; border: 1px solid #C7D2DC; border-radius: 3px; padding: 4px 8px; min-height: 22px; }\n"
        "QPushButton#AuthNavLogin { background: #00A651; color: #FFFFFF; border: 1px solid #00A651; border-radius: 3px; padding: 5px 14px; font-weight: bold; }\n"
        "QPushButton#AuthNavLogin:hover { background: #008C44; border-color: #008C44; }\n"
        "QLabel#AuthHeroTitle { color: #FFFFFF; font-size: 46px; font-weight: bold; letter-spacing: 3px; }\n"
        "QLabel#AuthHeroSub { color: #E2ECF5; font-size: 18px; }\n"
        "QLabel#AuthHeroSmall { color: #9FB4C6; font-size: 12px; }\n"
        "QFrame#AuthCard { background: #FFFFFF; border: 1px solid #D5DEE7; border-radius: 5px; }\n"
        "QFrame#AuthCard QLabel { color: #22313F; }\n"
        "QLabel#AuthCardTitle { color: #22313F; font-size: 17px; font-weight: bold; }\n"
        "QLabel#AuthCardSub { color: #6C7D8C; font-size: 12px; }\n"
        "QLabel#AuthFieldHint { color: #8A99A6; font-size: 10px; }\n"
        "QLabel#AuthError { color: #C0392B; font-size: 12px; }\n"
        "QLineEdit#AuthField, QComboBox#AuthCombo { background: #FFFFFF; color: #22313F; border: 1px solid #C7D2DC; border-radius: 3px; padding: 6px 9px; min-height: 22px; }\n"
        "QLineEdit#AuthField:focus, QComboBox#AuthCombo:focus { border: 1px solid #2F6FA8; }\n"
        "QComboBox#AuthCombo::drop-down { border: none; width: 20px; }\n"
        "QComboBox#AuthCombo::down-arrow { image: url(:/assets/images/chevron-dark.png); width: 10px; height: 6px; }\n"
        "QComboBox#AuthCombo QAbstractItemView { background: #FFFFFF; color: #22313F; selection-background-color: #2F6FA8; selection-color: #FFFFFF; }\n"
        "QPushButton#AuthTab { background: #E8EEF4; color: #5B6E7E; border: 1px solid #D5DEE7; padding: 6px 12px; font-size: 12px; }\n"
        "QPushButton#AuthTab:checked { background: #FFFFFF; color: #1F4E79; font-weight: bold; border-bottom: 2px solid #2F6FA8; }\n"
        "QPushButton#AuthGreen { background: #00A651; color: #FFFFFF; border: 1px solid #00A651; border-radius: 3px; padding: 9px 16px; font-size: 14px; font-weight: bold; }\n"
        "QPushButton#AuthGreen:hover { background: #008C44; border-color: #008C44; }\n"
        "QPushButton#AuthLinkDark { background: transparent; color: #2F6FA8; border: none; padding: 2px; font-size: 12px; }\n"
        "QPushButton#AuthLinkDark:hover { color: #1F4E79; text-decoration: underline; }\n"
        "QPushButton#AuthGhost { background: transparent; color: #5B6E7E; border: 1px solid #C7D2DC; border-radius: 3px; padding: 6px 10px; font-size: 12px; }\n"
        "QPushButton#AuthGhost:hover { background: #F2F5F8; }\n"
        "QPushButton#AuthGender { background: #FFFFFF; color: #5B6E7E; border: 1px solid #C7D2DC; border-radius: 3px; padding: 4px 12px; }\n"
        "QPushButton#AuthGender:checked { background: #E8F0F8; color: #1F4E79; border-color: #2F6FA8; }\n"
        "QLabel#AuthDivider { color: #A8B5C0; font-size: 11px; }\n"
        "QToolTip { background: #22313F; color: #FFFFFF; border: 1px solid #15222E; padding: 4px 7px; }\n");
}

} // namespace Theme
