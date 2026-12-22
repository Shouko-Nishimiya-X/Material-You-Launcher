// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QElapsedTimer>
#include <QProgressBar>
#include <QTimer>

/** QProgressBar drawn as the Material 3 Expressive wavy linear indicator. */
class WavyProgressBar : public QProgressBar {
    Q_OBJECT
   public:
    explicit WavyProgressBar(QWidget* parent = nullptr);
    // tall enough for the wave to be visible in every dialog
    QSize sizeHint() const override { return QProgressBar::sizeHint().expandedTo({ 0, 18 }); }
    QSize minimumSizeHint() const override { return QProgressBar::minimumSizeHint().expandedTo({ 0, 16 }); }
    QSize sizeHint() const override { return { 200, 20 }; }
    QSize minimumSizeHint() const override { return { 60, 16 }; }

   protected:
    void paintEvent(QPaintEvent*) override;
    void showEvent(QShowEvent*) override;
    void hideEvent(QHideEvent*) override;

   private:
    QTimer m_timer;
    QElapsedTimer m_clock;
};
