#pragma once

#include <QFrame>
#include <QIcon>
#include <QLabel>
#include <QLayout>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QWidget>

#include <functional>

#include "Store.h"

class QLineEdit;
class QMouseEvent;
class QResizeEvent;
class QTimer;

enum class Glyph
{
    Search,
    Gear,
    Bell,
    Friends,
    Play,
    ThumbUp,
    ThumbDown,
    Plus,
    Close,
    ChevronLeft,
    Coin,
    User,
    Check,
    Trash,
    External,
    Palette,
    Shield,
    Info,
    Grid,
    Code,
    Heart,
    Star,
    Logout,
    Camera,
    Moon
};

QPixmap glyphPixmap(Glyph glyph, const QColor &color, int size);
QIcon glyphIcon(Glyph glyph, const QColor &color, int size);
QPixmap avatarPixmap(const QColor &color, const QString &face, int size);
void paintAvatar(QPainter &painter, const QRectF &rect, const QColor &color, const QString &face, bool online);
QString formatCount(int value);
QString formatPrice(int value);

class Thumbnail : public QWidget
{
public:
    explicit Thumbnail(const QString &imagePath, QWidget *parent = nullptr);

    void setImage(const QString &imagePath);
    void setCornerRadius(int radius);
    void setBadge(const QString &badge, const QColor &color = QColor("#DA291C"));
    void setOverlayText(const QString &text);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_path;
    QString m_badge;
    QString m_overlay;
    QPixmap m_source;
    int m_radius = 4;
};

class AvatarWidget : public QWidget
{
public:
    explicit AvatarWidget(const QColor &color, const QString &face, int diameter = 40, QWidget *parent = nullptr);

    void setIdentity(const QColor &color, const QString &face);
    void setOnline(bool online);
    void setDiameter(int diameter);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QColor m_color;
    QString m_face;
    int m_diameter = 40;
    bool m_online = false;
};

class PlaceCard : public QFrame
{
    Q_OBJECT
public:
    explicit PlaceCard(const Place &place, bool compact = false, QWidget *parent = nullptr);

    QString placeId() const;

signals:
    void opened(const QString &placeId);

protected:
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void refreshVotes();

    Place m_place;
    QPushButton *m_likeButton = nullptr;
    QPushButton *m_dislikeButton = nullptr;
};

class CatalogCard : public QFrame
{
    Q_OBJECT
public:
    explicit CatalogCard(const CatalogItem &item, QWidget *parent = nullptr);

signals:
    void buyRequested(const QString &itemId);

private:
    CatalogItem m_item;
};

class FriendTile : public QFrame
{
    Q_OBJECT
public:
    explicit FriendTile(const Person &person, QWidget *parent = nullptr);

signals:
    void clicked(const QString &personId);

protected:
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    Person m_person;
};

class FlowLayout : public QLayout
{
public:
    explicit FlowLayout(QWidget *parent = nullptr, int margin = 0, int horizontalSpacing = -1, int verticalSpacing = -1);
    ~FlowLayout() override;

    void addItem(QLayoutItem *item) override;
    int count() const override;
    QLayoutItem *itemAt(int index) const override;
    QLayoutItem *takeAt(int index) override;
    Qt::Orientations expandingDirections() const override;
    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;
    QSize minimumSize() const override;
    void setGeometry(const QRect &rect) override;
    QSize sizeHint() const override;

    int horizontalSpacing() const;
    int verticalSpacing() const;

private:
    int doLayout(const QRect &rect, bool testOnly) const;
    int smartSpacing(QStyle::PixelMetric metric) const;

    QList<QLayoutItem *> m_items;
    int m_hSpacing;
    int m_vSpacing;
};

class PageBase : public QScrollArea
{
public:
    explicit PageBase(QWidget *parent = nullptr);

    void refreshPage();
    void scheduleRefresh();
    void setMaxContentWidth(int width);

protected:
    QVBoxLayout *body() const;
    QWidget *bodyWidget() const;
    virtual void rebuild();

private:
    QWidget *m_center = nullptr;
    QVBoxLayout *m_body = nullptr;
};

class NavBar : public QFrame
{
    Q_OBJECT
public:
    explicit NavBar(QWidget *parent = nullptr);

    void setProfile(const QString &name, const QColor &color, const QString &face);
    void setActive(const QString &route);
    void setUnread(bool unread);
    void focusSearch();

protected:
    void resizeEvent(QResizeEvent *event) override;

signals:
    void homeClicked();
    void sectionClicked(const QString &route);
    void searchChanged(const QString &text);
    void profileClicked();
    void settingsClicked();
    void friendsClicked();
    void robuxClicked();
    void notificationsClicked();

private:
    QLineEdit *m_search = nullptr;
    QLabel *m_versionLabel = nullptr;
    QPushButton *m_userButton = nullptr;
    QPushButton *m_bellButton = nullptr;
    QHash<QString, QPushButton *> m_links;
    QTimer *m_searchTimer = nullptr;
};

QFrame *makeCard(QWidget *parent = nullptr);
QWidget *makeSectionHeader(const QString &title, const QString &actionText, QWidget *parent,
                           const std::function<void()> &onClick = {});
QWidget *makePageHeader(const QString &title, const QString &subtitle, QWidget *parent);
QWidget *makeFooter(QWidget *parent);
QWidget *makeDivider(QWidget *parent);
QPushButton *makeButton(const QString &text, const QString &variant, QWidget *parent = nullptr);
QPushButton *makeLink(const QString &text, QWidget *parent = nullptr);
QLabel *makeLabel(const QString &text, const QString &objectName, QWidget *parent = nullptr);
void clearLayout(QLayout *layout);
