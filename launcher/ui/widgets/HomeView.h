// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QItemSelectionModel>
#include <QWidget>
#include <QTimer>
#include <QPointF>
#include <QVector>
#include <functional>

class QLineEdit;
class LoadingIndicator;
class WavyProgressBar;
class CatPainter;

/** Material 3 Expressive home screen: navigation rail, instance cards and a big play button. */
class HomeView : public QWidget {
    Q_OBJECT
   public:
    HomeView(QItemSelectionModel* selection, std::function<QString(const QModelIndex&)> subtitle, QWidget* parent = nullptr);
    void setPlayer(const QString& name, const QPixmap& face);
    void refresh();
    /** Photo drawn behind the floating shapes; empty removes it. */
    void setBackground(const QString& path);
    void setCatVisible(bool visible);
    void reloadCatPack();
    void setSnowEnabled(bool enabled);

   signals:
    void addRequested();
    void playRequested();
    void navRequested(int item, QPoint globalPos);  // 1 mods, 2 accounts, 3 news, 4 settings, 5 more
    void menuRequested(QPoint globalPos);

   protected:
    void paintEvent(QPaintEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void leaveEvent(QEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseDoubleClickEvent(QMouseEvent*) override;
    void wheelEvent(QWheelEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    bool event(QEvent*) override;
    bool eventFilter(QObject*, QEvent*) override;

   private:
    QList<QPersistentModelIndex> visibleItems() const;
    QRect cardRect(int i) const;
    QRect gridRect() const { return { 148, 164, viewW() - 180, viewH() - 280 }; }
    // four chips, 404 px in total, centred on the main panel
    QRect chipRect(int i) const { return { viewW() / 2 + 48 - 202 + i * 104, 114, 92, 36 }; }
    QRect navRect(int i) const { return { 8, 100 + i * 80, 96, 72 }; }
    QRect playRect() const { return { viewW() - 250, viewH() - 109, 200, 70 }; }
    QRect accountRect() const { return { 410, 30, 240, 72 }; }
    QRect downloadRect() const { return { 148, viewH() - 110, qMin(640, viewW() - 480), 72 }; }
    struct Snowflake {
        QPointF position;
        qreal radius = 2.0;
        qreal opacity = 0.5;
        qreal speedX = 0.0;
        qreal speedY = 1.0;
        qreal phase = 0.0;
        qreal amplitude = 0.5;
    };
    void pollDownload();
    void syncSnowTimer();
    void updateSnowflakes();
    int cardAt(const QPoint& p) const;
    int hitTest(const QPoint& p) const;
    void animate();
    int viewW() const;
    int viewH() const;
    QRect menuRect(const QRect& card) const { return { card.right() - 38, card.y() + 8, 30, 30 }; }

    QItemSelectionModel* m_selection;
    std::function<QString(const QModelIndex&)> m_subtitle;
    mutable QHash<QPersistentModelIndex, QString> m_cache;
    QLineEdit* m_search;
    LoadingIndicator* m_indicator;
    WavyProgressBar* m_bar;
    QString m_status;
    QString m_player;
    QPixmap m_face;
    QPixmap m_photo;
    CatPainter* m_catPainter = nullptr;
    QVector<Snowflake> m_snowflakes;
    QTimer* m_snowTimer = nullptr;
    bool m_catVisible = false;
    bool m_snowEnabled = false;
    int m_filter = 0;
    double m_filterPosition = 0;
    double m_filterBounce = 0;
    int m_scroll = 0;
    int m_scrollTarget = 0;
    int m_hover = -1;
    int m_hoverCard = -1;
    int m_pressed = -1;
    QHash<int, double> m_glow;  // eased hover amount per hit target
    double m_press = 0;
    double m_enter = 0;
    double m_time = 0;
    QElapsedTimer m_clock;
    QTimer* m_frameTimer = nullptr;
    QTimer* m_pollTimer = nullptr;
    int m_keyboardFocus = -1;
    double m_scale = 0.8;
};
