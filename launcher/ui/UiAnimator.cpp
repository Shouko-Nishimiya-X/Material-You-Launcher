// SPDX-License-Identifier: GPL-3.0-only
#include "UiAnimator.h"

#include <QApplication>
#include <QDialog>
#include <QEasingCurve>
#include <QEvent>
#include <QMenu>
#include <QPainter>
#include <QPropertyAnimation>
#include <QStackedWidget>
#include <QTabWidget>
#include <QVariantAnimation>
#include <QWidget>

namespace {
QEasingCurve expressiveSpring()
{
    QEasingCurve curve(QEasingCurve::OutBack);
    curve.setOvershoot(0.65);
    return curve;
}

void animate(QWidget* target, const QByteArray& property, const QVariant& from, const QVariant& to, int duration, const QEasingCurve& curve = QEasingCurve::OutCubic)
{
    auto* animation = new QPropertyAnimation(target, property, target);
    animation->setDuration(duration);
    animation->setEasingCurve(curve);
    animation->setStartValue(from);
    animation->setEndValue(to);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

class Veil : public QWidget {
   public:
    explicit Veil(QWidget* parent) : QWidget(parent) { setAttribute(Qt::WA_TransparentForMouseEvents); }
    qreal strength = 1;

   protected:
    void paintEvent(QPaintEvent*) override
    {
        QColor color = palette().color(QPalette::Window);
        color.setAlphaF(strength);
        QPainter(this).fillRect(rect(), color);
    }
};

// Material You corners for menus, submenus, drop-down lists and tooltips/toasts
void roundPopup(QWidget* popup)
{
    const bool menu = qobject_cast<QMenu*>(popup);
    const bool combo = popup->inherits("QComboBoxPrivateContainer");
    const bool tip = popup->inherits("QTipLabel");
    if (!menu && !combo && !tip)
        return;
    if (!popup->testAttribute(Qt::WA_TranslucentBackground)) {
        // only possible before the native window exists
        if (popup->testAttribute(Qt::WA_WState_Created))
            return;
        popup->setWindowFlags(popup->windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
        popup->setAttribute(Qt::WA_TranslucentBackground);
    }
    const QPalette colors = QApplication::palette();
    QColor line = colors.color(QPalette::WindowText);
    line.setAlpha(45);
    const QString border = line.name(QColor::HexArgb);
    const QString back = colors.color(QPalette::Button).name();
    const QString text = colors.color(QPalette::ButtonText).name();
    const QString hi = colors.color(QPalette::Highlight).name();
    const QString hiText = colors.color(QPalette::HighlightedText).name();
    const QString dis = colors.color(QPalette::Disabled, QPalette::ButtonText).name();
    QString sheet;
    if (menu) {
        sheet = QString("QMenu { background: %1; color: %2; border: 1px solid %3; border-radius: 18px; padding: 6px; }"
                        "QMenu::item { padding: 7px 28px 7px 32px; border-radius: 12px; }"
                        "QMenu::item:selected { background: %4; color: %5; }"
                        "QMenu::item:disabled { color: %6; }"
                        "QMenu::icon { left: 10px; }"
                        "QMenu::separator { height: 1px; background: %3; margin: 4px 10px; }")
                    .arg(back, text, border, hi, hiText, dis);
    } else if (combo) {
        sheet = QString("QComboBoxPrivateContainer { background: %1; border: 1px solid %2; border-radius: 16px; padding: 6px; }"
                        "QAbstractItemView { background: transparent; border: none; outline: none; }"
                        "QAbstractItemView::item { padding: 6px 12px; border-radius: 10px; color: %3; }"
                        "QAbstractItemView::item:selected { background: %4; color: %5; }")
                    .arg(back, border, text, hi, hiText);
    } else {
        sheet = QString("QTipLabel { background: %1; color: %2; border: 1px solid %3; border-radius: 12px; padding: 6px 12px; }")
                    .arg(colors.color(QPalette::AlternateBase).name(), text, border);
    }
    if (popup->styleSheet() != sheet)
        popup->setStyleSheet(sheet);
}

// Smooth reveal transition whenever tabs or stacked pages switch anywhere in the UI
void bindTransitions(QWidget* widget)
{
    if (widget->property("m3TransitionBound").toBool())
        return;
    if (auto* tabs = qobject_cast<QTabWidget*>(widget)) {
        widget->setProperty("m3TransitionBound", true);
        QObject::connect(tabs, &QTabWidget::currentChanged, tabs, [tabs](int) {
            if (!tabs->isVisible())
                return;
            if (auto* page = tabs->currentWidget())
                UiAnimator::reveal(tabs, page->geometry());
        });
    } else if (auto* stack = qobject_cast<QStackedWidget*>(widget)) {
        widget->setProperty("m3TransitionBound", true);
        QObject::connect(stack, &QStackedWidget::currentChanged, stack, [stack](int) {
            if (!stack->isVisible())
                return;
            UiAnimator::reveal(stack, stack->rect());
        });
    }
}
}  // namespace

bool UiAnimator::eventFilter(QObject* watched, QEvent* event)
{
    if ((event->type() != QEvent::Show && event->type() != QEvent::Polish) || !watched->isWidgetType())
        return false;
    auto* widget = static_cast<QWidget*>(watched);
    if (event->type() == QEvent::Polish)
        bindTransitions(widget);
    if (!widget->isWindow())
        return false;
    roundPopup(widget);
    if (event->type() == QEvent::Polish)
        return false;
    const bool menu = qobject_cast<QMenu*>(widget);
    const bool combo = widget->inherits("QComboBoxPrivateContainer");
    const bool tip = widget->inherits("QTipLabel");
    const bool popup = menu || combo || tip;
    const bool dialog = qobject_cast<QDialog*>(widget) != nullptr;
    if (!popup && !dialog)
        return false;
    widget->setWindowOpacity(0);
    animate(widget, "windowOpacity", 0.0, 1.0, tip ? 140 : (popup ? 160 : 210));
    if (!widget->pos().isNull()) {
        if (menu)
            animate(widget, "pos", widget->pos() - QPoint(0, 10), widget->pos(), 220, expressiveSpring());
        else if (combo)
            animate(widget, "pos", widget->pos() - QPoint(0, 8), widget->pos(), 200, expressiveSpring());
        else if (tip)
            animate(widget, "pos", widget->pos() + QPoint(0, 6), widget->pos(), 180, expressiveSpring());
        else if (dialog)
            animate(widget, "pos", widget->pos() + QPoint(0, 12), widget->pos(), 240, expressiveSpring());
    }
    return false;
}

void UiAnimator::reveal(QWidget* parent, const QRect& area)
{
    if (!parent || area.isEmpty())
        return;
    auto* veil = new Veil(parent);
    veil->setGeometry(area);
    veil->show();
    veil->raise();
    auto* fade = new QVariantAnimation(veil);
    fade->setDuration(220);
    fade->setEasingCurve(QEasingCurve::OutCubic);
    fade->setStartValue(1.0);
    fade->setEndValue(0.0);
    QObject::connect(fade, &QVariantAnimation::valueChanged, veil, [veil](const QVariant& value) {
        veil->strength = value.toReal();
        veil->update();
    });
    QObject::connect(fade, &QVariantAnimation::finished, veil, &QObject::deleteLater);
    fade->start();
}
