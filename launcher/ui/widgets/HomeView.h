// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QHash>
#include <QItemSelectionModel>
#include <QWidget>
#include <functional>

class QLineEdit;
class LoadingIndicator;
class WavyProgressBar;

/** Material 3 Expressive home screen: navigation rail, instance cards and a big play button. */
class HomeView : public QWidget {
    Q_OBJECT
   public:
    HomeView(QItemSelectionModel* selection, std::function<QString(const QModelIndex&)> subtitle, QWidget* parent = nullptr);
    void setPlayerName(const QString& name);
    void refresh();

   signals:
    void addRequested();
    void playRequested();
    void navRequested(int item, QPoint globalPos);  // 1 mods, 2 accounts, 3 news, 4 settings, 5 more
    void menuRequested(QPoint globalPos);

   protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseDoubleClickEvent(QMouseEvent*) override;
    void wheelEvent(QWheelEvent*) override;
    void keyPressEvent(QKeyEvent*) override;

   private:
    QList<QPersistentModelIndex> visibleItems() const;
    QRect cardRect(int i) const;
    QRect gridRect() const { return { 148, 164, width() - 180, height() - 280 }; }
    QRect chipRect(int i) const { return { 148 + i * 104, 108, 92, 36 }; }
    QRect navRect(int i) const { return { 8, 100 + i * 80, 96, 72 }; }
    QRect playRect() const { return { width() - 300, height() - 118, 250, 88 }; }
    QRect accountRect() const { return { 410, 30, 240, 72 }; }
    QRect downloadRect() const { return { 148, height() - 110, qMin(640, width() - 480), 72 }; }
    void pollDownload();
    int cardAt(const QPoint& p) const;

    QItemSelectionModel* m_selection;
    std::function<QString(const QModelIndex&)> m_subtitle;
    mutable QHash<QPersistentModelIndex, QString> m_cache;
    QLineEdit* m_search;
    LoadingIndicator* m_indicator;
    WavyProgressBar* m_bar;
    QString m_status;
    QString m_player;
    int m_filter = 0;
    int m_scroll = 0;
};
