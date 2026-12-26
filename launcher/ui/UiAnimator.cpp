// SPDX-License-Identifier: GPL-3.0-only
#include "UiAnimator.h"

#include <QAbstractButton>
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
#include <cmath>

namespace {
// Material 3 Expressive "Fast Spatial" underdamped harmonic spring:
// fast launch, crisp elastic overshoot, smooth damped settle.
qreal m3SpatialSpringFn(qreal t)
{
    if (t <= 0.0)
        return 0.0;
    if (t >= 1.0)
        return 1.0;
    constexpr qreal zeta = 0.62;
    constexpr qreal omega = 18.0;
    const qreal wd = omega * std::sqrt(1.0 - zeta * zeta);
    const qreal decay = std::exp(-zeta * omega * t);
    const qreal value = 1.0 - decay * (std::cos(wd * t) + (zeta * omega / wd) * std::sin(wd * t));
    return value + (1.0 - value) * std::pow(t, 6);
}

// Material 3 Expressive "Effects" curve: strictly [0, 1] for opacity & reveals.
qreal m3EffectsFn(qreal t)
{
    const qreal inv = 1.0 - qBound(0.0, t, 1.0);
    return 1.0 - inv * inv * inv;
}

QEasingCurve expressiveSpring()
{
    QEasingCurve curve;
    curve.setCustomType(m3SpatialSpringFn);
    return curve;
}

QEasingCurve expressiveEffects()
{
    QEasingCurve curve;
    curve.setCustomType(m3EffectsFn);
    return curve;
}

void animate(QWidget* target, const QByteArray& property, const QVariant& from, const QVariant& to, int duration, const QEasingCurve& curve)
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

// Material You corners for menus, submenus and tooltips (combo popups stay opaque & anchored)
void roundPopup(QWidget* popup)
{
    const bool menu = qobject_cast<QMenu*>(popup);
    const bool tip = popup->inherits("QTipLabel");
    if (!menu && !tip)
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
        sheet = QString("QMenu { background-color: %1; color: %2; border: 1px solid %3; border-radius: 14px; padding: 6px; }"
                        "QMenu::item { padding: 7px 28px 7px 32px; border-radius: 10px; }"
                        "QMenu::item:selected { background-color: %4; color: %5; }"
                        "QMenu::item:disabled { color: %6; }"
                        "QMenu::icon { left: 10px; }"
                        "QMenu::separator { height: 1px; background-color: %3; margin: 4px 10px; }")
                    .arg(back, text, border, hi, hiText, dis);
    } else {
        sheet = QString("QTipLabel { background-color: %1; color: %2; border: 1px solid %3; border-radius: 10px; padding: 6px 12px; }")
                    .arg(colors.color(QPalette::ToolTipBase).name(), colors.color(QPalette::ToolTipText).name(), border);
    }
    if (popup->styleSheet() != sheet)
        popup->setStyleSheet(sheet);
}

// Smooth reveal transition whenever tabs or stacked pages switch anywhere in the UI
void bindTransitions(QWidget* widget)
{
    if (widget->isWindow() || widget->inherits("QComboBoxPrivateContainer"))
        return;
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

// Subtle spring rebound when releasing buttons for tactile Material 3 Expressive feedback
void bounceButton(QAbstractButton* btn)
{
    if (!btn || !btn->isVisible() || !btn->isEnabled())
        return;
    if (btn->property("m3Bouncing").toBool())
        return;
    const QPoint rest = btn->pos();
    btn->setProperty("m3Bouncing", true);
    auto* anim = new QPropertyAnimation(btn, "pos", btn);
    anim->setDuration(320);
    anim->setEasingCurve(expressiveSpring());
    anim->setStartValue(rest + QPoint(0, 2));
    anim->setEndValue(rest);
    QObject::connect(anim, &QPropertyAnimation::finished, btn, [btn] { btn->setProperty("m3Bouncing", false); });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}
}  // namespace

bool UiAnimator::eventFilter(QObject* watched, QEvent* event)
{
    if (!watched->isWidgetType())
        return false;
    auto* widget = static_cast<QWidget*>(watched);
    if (event->type() == QEvent::MouseButtonRelease) {
        if (auto* btn = qobject_cast<QAbstractButton*>(widget))
            bounceButton(btn);
        return false;
    }
    if (event->type() != QEvent::Show && event->type() != QEvent::Polish)
        return false;
    if (event->type() == QEvent::Polish)
        bindTransitions(widget);
    if (!widget->isWindow())
        return false;
    roundPopup(widget);
    if (event->type() == QEvent::Polish)
        return false;
    const bool menu = qobject_cast<QMenu*>(widget);
    const bool tip = widget->inherits("QTipLabel");
    const bool popup = menu || tip;
    const bool dialog = qobject_cast<QDialog*>(widget) != nullptr;
    if (!popup && !dialog)
        return false;
    widget->setWindowOpacity(0);
    animate(widget, "windowOpacity", 0.0, 1.0, tip ? 150 : (popup ? 170 : 210), expressiveEffects());
    if (!widget->pos().isNull()) {
        if (menu)
            animate(widget, "pos", widget->pos() - QPoint(0, 12), widget->pos(), 380, expressiveSpring());
        else if (tip)
            animate(widget, "pos", widget->pos() + QPoint(0, 8), widget->pos(), 320, expressiveSpring());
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
    fade->setDuration(240);
    fade->setEasingCurve(expressiveEffects());
    fade->setStartValue(1.0);
    fade->setEndValue(0.0);
    QObject::connect(fade, &QVariantAnimation::valueChanged, veil, [veil](const QVariant& value) {
        veil->strength = value.toReal();
        veil->update();
    });
    QObject::connect(fade, &QVariantAnimation::finished, veil, &QObject::deleteLater);
    fade->start();
}
