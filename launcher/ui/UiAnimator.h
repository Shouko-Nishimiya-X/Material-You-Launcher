// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QObject>

class QWidget;

/** Application-wide motion: menus, submenus, dialogs, combo popups and tooltips fade and slide in. */
class UiAnimator : public QObject {
   public:
    explicit UiAnimator(QObject* parent) : QObject(parent) {}
    bool eventFilter(QObject* watched, QEvent* event) override;
    /** Reveals new content inside a window without moving any of its widgets. */
    static void reveal(QWidget* parent, const QRect& area);
};
