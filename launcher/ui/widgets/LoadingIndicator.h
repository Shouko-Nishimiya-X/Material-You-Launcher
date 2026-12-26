// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QElapsedTimer>
#include <QIcon>
#include <QTimer>
#include <QWidget>

/** Material 3 Expressive loading indicator: a rotating shape that morphs into the next one. */
class LoadingIndicator : public QWidget {
    Q_OBJECT
   public:
    explicit LoadingIndicator(QWidget* parent = nullptr);
    void setIcon(const QIcon& icon);
    QSize sizeHint() const override { return { 48, 48 }; }
    QSize minimumSizeHint() const override { return { 24, 24 }; }

   protected:
    void paintEvent(QPaintEvent*) override;
    void showEvent(QShowEvent*) override;
    void hideEvent(QHideEvent*) override;

   private:
    QTimer m_timer;
    QElapsedTimer m_clock;
    QIcon m_icon;
};
