#include "Theme.h"

#include <QStringList>

namespace Theme
{
static QString s_current = QStringLiteral("classic");

const QVector<Palette> &palettes()
{
    static const QVector<Palette> list = {
        {QStringLiteral("classic"), QStringLiteral("Классика"),
         QColor("#E4E7EA"), QColor("#FFFFFF"), QColor("#F2F4F6"), QColor("#C9D0D6"), QColor("#AEB8C2"),
         QColor("#1F2A36"), QColor("#6B7A88"), QColor("#1B2A38"), QColor("#2A3B4C"), QColor("#FFFFFF"),
         QColor("#2F7EC4"), QColor("#3C8FD8"), QColor("#24639C"), QColor("#00A651"), QColor("#0BB85C"),
         QColor("#C9433E"), QColor("#D95A55"), QColor("#E2231A"), QColor("#FFFFFF"), QColor("#B7C2CC"),
         QColor("#E8EDF2"), QColor("#3B5266"), QColor("#FFF3F1")},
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
    return background.lightness() > 145 ? QColor("#1F2A36") : QColor("#FFFFFF");
}

QString styleSheet()
{
    const Palette &p = palette();

    QString css = QString::fromLatin1(R"QSS(
* { font-family: "Source Sans 3"; }
QWidget { color: @text@; font-size: 14px; }
QMainWindow, QWidget#AppRoot, QWidget#PageCanvas { background: @bg@; }
QDialog { background: @surface@; }
QLabel { background: transparent; }
QToolTip { background: @nav@; color: @nav-text@; border: 1px solid @nav-alt@; padding: 5px 8px; }

QFrame#Card, QFrame#RailCard, QFrame#GroupCard, QFrame#ProfileCard {
    background: @surface@;
    border: 1px solid @border@;
    border-top-color: @surface-light@;
    border-radius: 3px;
}
QFrame#CardAlt { background: @surface-alt@; border: 1px solid @border@; border-radius: 3px; }
QFrame#DemoBanner { background: @banner@; border: 1px solid @border@; border-left: 4px solid @accent@; border-radius: 3px; }
QFrame#PlaceCard { background: @surface@; border: 1px solid @border@; border-radius: 3px; }
QFrame#PlaceCard:hover { border: 1px solid @primary@; }
QFrame#FriendTile { background: @surface-alt@; border: 1px solid @border@; border-radius: 3px; }
QFrame#FriendTile:hover { border: 1px solid @primary@; background: @surface@; }
QFrame#NavBar { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @nav-light@, stop:1 @nav-dark@); border: none; border-bottom: 2px solid @nav-dark@; }
QFrame#SectionBar { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @primary@, stop:1 @primary-dark@); border: 1px solid @primary-dark@; border-radius: 3px; }
QFrame#ChatBubble { background: @surface-alt@; border: 1px solid @border@; border-radius: 9px; }
QFrame#ChatBubble[outgoing="true"] { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @primary@, stop:1 @primary-dark@); border-color: @primary-dark@; }
QFrame#ThreadRow { background: transparent; border: none; border-bottom: 1px solid @border@; }
QFrame#ThreadRow:hover { background: @surface-alt@; }
QFrame#ThreadRow[selected="true"] { background: @surface-alt@; border-left: 3px solid @primary@; }
QFrame#NotificationRow { background: @surface@; border: 1px solid @border@; border-radius: 3px; }
QFrame#NotificationRow[unread="true"] { background: @surface-alt@; border-left: 3px solid @primary@; }
QFrame#Footer { background: transparent; border: none; border-top: 1px solid @border@; }

QLabel#H1 { font-size: 27px; font-weight: bold; }
QLabel#H2 { font-size: 19px; font-weight: bold; }
QLabel#H3 { font-size: 15px; font-weight: bold; }
QLabel#Muted { color: @muted@; }
QLabel#Small { font-size: 12px; color: @muted@; }
QLabel#Tiny { font-size: 11px; color: @muted@; }
QLabel#Error { color: @danger@; font-size: 13px; }
QLabel#Brand { color: @nav-text@; font-size: 20px; font-weight: bold; letter-spacing: 1px; }
QLabel#VersionBadge { color: @nav-text@; background: @nav-alt@; border: 1px solid @nav-dark@; border-radius: 2px; padding: 2px 6px; font-size: 9px; letter-spacing: 1px; }
QLabel#RobuxLabel { color: @nav-text@; font-size: 13px; font-weight: bold; }
QLabel#SectionTitle { font-size: 18px; font-weight: bold; }
QLabel#SectionBarTitle { color: #FFFFFF; font-size: 15px; font-weight: bold; }
QLabel#PlaceTitle { font-size: 14px; font-weight: bold; }
QLabel#PlaceMeta { font-size: 11px; color: @muted@; }
QLabel#VoteCount { font-size: 11px; color: @muted@; }
QLabel#Price { font-size: 14px; font-weight: bold; color: @success@; }
QLabel#Badge { background: @chip-bg@; color: @chip-text@; border: 1px solid @border@; border-radius: 2px; padding: 2px 7px; font-size: 10px; font-weight: bold; }
QLabel#DemoPill { background: @accent@; color: #FFFFFF; border-radius: 2px; padding: 2px 7px; font-size: 10px; font-weight: bold; }
QLabel#UpsTitle { font-size: 38px; font-weight: bold; color: @danger@; letter-spacing: 1px; }
QLabel#UnreadBadge { background: @accent@; color: #FFFFFF; border-radius: 8px; padding: 1px 5px; font-size: 9px; font-weight: bold; }
QLabel#ThreadName { font-size: 13px; font-weight: bold; }
QLabel#BubbleTime { font-size: 10px; color: @muted@; }
QLabel#HeroTitle { color: #FFFFFF; font-size: 25px; font-weight: bold; }
QLabel#HeroSub { color: #E8F2FB; font-size: 13px; }
QLabel#StatValue { font-size: 20px; font-weight: bold; }

QPushButton {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @surface-light@, stop:0.52 @surface@, stop:1 @surface-dark@);
    color: @text@;
    border: 1px solid @border@;
    border-top-color: @surface-light@;
    border-radius: 3px;
    padding: 7px 14px;
    font-size: 13px;
}
QPushButton:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @surface@, stop:1 @surface-alt@); border-color: @primary@; }
QPushButton:pressed { background: @surface-alt@; border-top-color: @border@; border-bottom-color: @surface-light@; }
QPushButton:disabled { color: @muted@; background: @surface-alt@; border-color: @border@; }

QPushButton[variant="primary"] {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @primary-light@, stop:0.48 @primary@, stop:1 @primary-dark@);
    color: #FFFFFF; border: 1px solid @primary-dark@; border-top-color: @primary-light@;
}
QPushButton[variant="primary"]:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @primary-light@, stop:0.55 @primary-hover@, stop:1 @primary@); }
QPushButton[variant="primary"]:pressed { background: @primary-dark@; border-top-color: @primary-dark@; border-bottom-color: @primary-light@; }

QPushButton[variant="green"] {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @success-light@, stop:0.48 @success@, stop:1 @success-dark@);
    color: #FFFFFF; border: 1px solid @success-dark@; border-top-color: @success-light@;
}
QPushButton[variant="green"]:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @success-light@, stop:0.55 @success-hover@, stop:1 @success@); }
QPushButton[variant="green"]:pressed { background: @success-dark@; border-top-color: @success-dark@; border-bottom-color: @success-light@; }

QPushButton[variant="danger"] {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @danger-light@, stop:0.5 @danger@, stop:1 @danger-dark@);
    color: #FFFFFF; border: 1px solid @danger-dark@; border-top-color: @danger-light@;
}
QPushButton[variant="danger"]:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @danger-light@, stop:0.55 @danger-hover@, stop:1 @danger@); }
QPushButton[variant="danger"]:pressed { background: @danger-dark@; }

QPushButton[variant="ghost"] { background: transparent; border: 1px solid @border@; }
QPushButton[variant="ghost"]:hover { background: @surface-alt@; border-color: @primary@; }
QPushButton[variant="link"] { background: transparent; border: none; color: @primary@; padding: 2px 2px; text-align: left; }
QPushButton[variant="link"]:hover { color: @primary-hover@; text-decoration: underline; }
QPushButton[variant="chip"] {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @surface-light@, stop:1 @surface-dark@);
    border: 1px solid @border@; border-radius: 13px; padding: 5px 13px; color: @text@;
}
QPushButton[variant="chip"]:hover { border-color: @primary@; }
QPushButton[variant="chip"]:checked {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @primary-light@, stop:1 @primary-dark@);
    border-color: @primary-dark@; color: #FFFFFF;
}
QPushButton[variant="vote"] { background: transparent; border: 1px solid transparent; padding: 3px 6px; color: @muted@; }
QPushButton[variant="vote"]:hover { background: @surface-alt@; border-color: @border@; }
QPushButton[variant="vote"]:checked { background: @chip-bg@; border-color: @primary@; color: @primary@; }
QPushButton[size="large"] { padding: 10px 22px; font-size: 15px; }
QPushButton[size="small"] { padding: 4px 10px; font-size: 12px; }

QPushButton#NavLink { background: transparent; color: @nav-text@; border: none; border-radius: 0; padding: 0 13px; font-size: 14px; font-weight: bold; }
QPushButton#NavLink:hover { background: @nav-alt@; }
QPushButton#NavLink:checked { background: @primary-dark@; border-bottom: 3px solid @accent@; }
QPushButton#IconButton { background: transparent; border: none; padding: 4px; border-radius: 3px; }
QPushButton#IconButton:hover { background: @surface-alt@; }
QPushButton#IconButton[nav="true"]:hover { background: @nav-alt@; }
QPushButton#NavUser { background: transparent; color: @nav-text@; border: none; padding: 0 6px; text-align: left; }
QPushButton#NavUser:hover { background: @nav-alt@; }
QPushButton#NavRobux { background: transparent; color: #FFD5D1; border: none; padding: 0 8px; font-weight: bold; }
QPushButton#NavRobux:hover { background: @nav-alt@; }
QPushButton#ThemeTile { background: @surface@; border: 1px solid @border@; border-radius: 3px; padding: 8px; text-align: left; }
QPushButton#ThemeTile:hover { border-color: @primary@; }
QPushButton#ThemeTile:checked { border: 2px solid @primary@; background: @surface-alt@; }
QPushButton#SettingsTab { background: transparent; border: none; border-radius: 0; padding: 9px 12px; text-align: left; color: @text@; }
QPushButton#SettingsTab:hover { background: @surface-alt@; }
QPushButton#SettingsTab:checked { background: @surface-alt@; border-left: 3px solid @primary@; font-weight: bold; }

QLineEdit, QTextEdit { background: @input@; color: @text@; border: 1px solid @input-border@; border-radius: 3px; padding: 7px 9px; selection-background-color: @primary@; }
QLineEdit:focus, QTextEdit:focus { border: 1px solid @primary@; }
QLineEdit#Search { background: @surface@; color: @text@; border: 1px solid @input-border@; border-radius: 3px; padding: 4px 9px; }
QComboBox { background: @input@; color: @text@; border: 1px solid @input-border@; border-radius: 3px; padding: 6px 9px; min-height: 20px; }
QComboBox:hover { border-color: @primary@; }
QComboBox::drop-down { border: none; width: 24px; }
QComboBox::down-arrow { image: url(:/assets/images/@arrow@.png); width: 10px; height: 6px; }
QComboBox QAbstractItemView { background: @surface@; color: @text@; border: 1px solid @border@; selection-background-color: @primary@; selection-color: #FFFFFF; outline: none; }
QCheckBox { background: transparent; spacing: 8px; }
QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid @input-border@; border-radius: 3px; background: @input@; }
QCheckBox::indicator:checked { background: @success@; border-color: @success-dark@; image: url(:/assets/images/check.png); }

QScrollArea { background: transparent; border: none; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar::handle:vertical { background: @border-strong@; min-height: 30px; border-radius: 5px; }
QScrollBar::handle:vertical:hover { background: @muted@; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QScrollBar:horizontal { background: transparent; height: 10px; }
QScrollBar::handle:horizontal { background: @border-strong@; min-width: 30px; border-radius: 5px; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }

QMenu { background: @surface@; color: @text@; border: 1px solid @border@; padding: 4px; }
QMenu::item { padding: 7px 18px; border-radius: 2px; }
QMenu::item:selected { background: @primary@; color: #FFFFFF; }
QMenu::separator { height: 1px; background: @border@; margin: 4px 6px; }
)QSS");

    const QString arrow = p.text.lightness() < 128 ? QStringLiteral("chevron-light") : QStringLiteral("chevron-dark");

    auto put = [&css](const QString &token, const QColor &color) {
        css.replace(token, color.name(QColor::HexRgb));
    };
    auto putText = [&css](const QString &token, const QString &value) {
        css.replace(token, value);
    };

    put(QStringLiteral("@bg@"), p.bg);
    put(QStringLiteral("@surface@"), p.surface);
    put(QStringLiteral("@surface-alt@"), p.surfaceAlt);
    put(QStringLiteral("@surface-light@"), p.surface.lighter(104));
    put(QStringLiteral("@surface-dark@"), p.surface.darker(104));
    put(QStringLiteral("@border@"), p.border);
    put(QStringLiteral("@border-strong@"), p.borderStrong);
    put(QStringLiteral("@text@"), p.text);
    put(QStringLiteral("@muted@"), p.muted);
    put(QStringLiteral("@nav@"), p.nav);
    put(QStringLiteral("@nav-alt@"), p.navAlt);
    put(QStringLiteral("@nav-light@"), p.nav.lighter(112));
    put(QStringLiteral("@nav-dark@"), p.nav.darker(112));
    put(QStringLiteral("@nav-text@"), p.navText);
    put(QStringLiteral("@primary@"), p.primary);
    put(QStringLiteral("@primary-hover@"), p.primaryHover);
    put(QStringLiteral("@primary-dark@"), p.primary.darker(118));
    put(QStringLiteral("@primary-light@"), p.primary.lighter(122));
    put(QStringLiteral("@success@"), p.success);
    put(QStringLiteral("@success-hover@"), p.successHover);
    put(QStringLiteral("@success-dark@"), p.success.darker(120));
    put(QStringLiteral("@success-light@"), p.success.lighter(122));
    put(QStringLiteral("@danger@"), p.danger);
    put(QStringLiteral("@danger-hover@"), p.dangerHover);
    put(QStringLiteral("@danger-dark@"), p.danger.darker(118));
    put(QStringLiteral("@danger-light@"), p.danger.lighter(120));
    put(QStringLiteral("@accent@"), p.accent);
    put(QStringLiteral("@input@"), p.input);
    put(QStringLiteral("@input-border@"), p.inputBorder);
    put(QStringLiteral("@chip-bg@"), p.chipBg);
    put(QStringLiteral("@chip-text@"), p.chipText);
    put(QStringLiteral("@banner@"), p.banner);
    putText(QStringLiteral("@arrow@"), arrow);
    return css;
}

QString authStyleSheet()
{
    return QString::fromLatin1(R"QSS(
QWidget#AuthRoot { background: #101A24; }
QFrame#AuthNav { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2A3B4C, stop:1 #1B2A38); border: none; border-bottom: 1px solid #101A24; }
QLabel#AuthBrand { color: #FFFFFF; font-size: 20px; font-weight: bold; letter-spacing: 1px; }
QLabel#AuthVersion { color: #9FB4C6; font-size: 10px; letter-spacing: 1px; }
QPushButton#AuthNavLink { background: transparent; color: #FFFFFF; border: none; padding: 0 13px; font-size: 13px; }
QPushButton#AuthNavLink:hover { background: #2A3B4C; }
QLineEdit#AuthNavField { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FFFFFF, stop:1 #F2F5F8); color: #1F2A36; border: 1px solid #B7C2CC; border-radius: 3px; padding: 4px 8px; min-height: 22px; }
QPushButton#AuthNavLogin { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #4CD582, stop:0.48 #00A651, stop:1 #008C44); color: #FFFFFF; border: 1px solid #007A3B; border-top-color: #8BE0A8; border-radius: 3px; padding: 5px 14px; font-weight: bold; }
QPushButton#AuthNavLogin:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #62E095, stop:0.5 #0BB85C, stop:1 #00A651); }
QLabel#AuthHeroTitle { color: #FFFFFF; font-size: 46px; font-weight: bold; letter-spacing: 3px; }
QLabel#AuthHeroSub { color: #E2ECF5; font-size: 18px; }
QLabel#AuthHeroSmall { color: #9FB4C6; font-size: 12px; }
QFrame#AuthCard { background: #FFFFFF; border: 1px solid #C9D0D6; border-top: 3px solid #2F7EC4; border-radius: 4px; }
QFrame#AuthCard QLabel { color: #1F2A36; }
QLabel#AuthCardTitle { color: #1F2A36; font-size: 17px; font-weight: bold; }
QLabel#AuthCardSub { color: #6B7A88; font-size: 12px; }
QLabel#AuthFieldHint { color: #8A99A6; font-size: 10px; }
QLabel#AuthError { color: #C9433E; font-size: 12px; }
QLineEdit#AuthField, QComboBox#AuthCombo { background: #FFFFFF; color: #1F2A36; border: 1px solid #B7C2CC; border-radius: 3px; padding: 6px 9px; min-height: 22px; }
QLineEdit#AuthField:focus, QComboBox#AuthCombo:focus { border: 1px solid #2F7EC4; }
QComboBox#AuthCombo::drop-down { border: none; width: 20px; }
QComboBox#AuthCombo::down-arrow { image: url(:/assets/images/chevron-dark.png); width: 10px; height: 6px; }
QComboBox#AuthCombo QAbstractItemView { background: #FFFFFF; color: #1F2A36; selection-background-color: #2F7EC4; selection-color: #FFFFFF; }
QPushButton#AuthTab { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #F7F9FB, stop:1 #E8EEF4); color: #5B6E7E; border: 1px solid #C9D0D6; padding: 6px 12px; font-size: 12px; }
QPushButton#AuthTab:checked { background: #FFFFFF; color: #24639C; font-weight: bold; border-bottom: 2px solid #2F7EC4; }
QPushButton#AuthGreen { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #4CD582, stop:0.48 #00A651, stop:1 #008C44); color: #FFFFFF; border: 1px solid #007A3B; border-top-color: #8BE0A8; border-radius: 3px; padding: 9px 16px; font-size: 14px; font-weight: bold; }
QPushButton#AuthGreen:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #62E095, stop:0.5 #0BB85C, stop:1 #00A651); }
QPushButton#AuthLinkDark { background: transparent; color: #2F7EC4; border: none; padding: 2px; font-size: 12px; }
QPushButton#AuthLinkDark:hover { color: #24639C; text-decoration: underline; }
QPushButton#AuthGhost { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FFFFFF, stop:1 #EDF2F6); color: #3B5266; border: 1px solid #B7C2CC; border-radius: 3px; padding: 6px 10px; font-size: 12px; }
QPushButton#AuthGhost:hover { background: #F2F5F8; }
QPushButton#AuthGender { background: #FFFFFF; color: #5B6E7E; border: 1px solid #B7C2CC; border-radius: 3px; padding: 4px 12px; }
QPushButton#AuthGender:checked { background: #E8F0F8; color: #24639C; border-color: #2F7EC4; }
QLabel#AuthDivider { color: #A8B5C0; font-size: 11px; }
QToolTip { background: #1B2A38; color: #FFFFFF; border: 1px solid #101A24; padding: 4px 7px; }
)QSS");
}

} // namespace Theme
