// SPDX-License-Identifier: GPL-3.0-only
#include "UiAnimator.h"

#include <QApplication>
#include <QDialog>
#include <QEasingCurve>
#include <QEvent>
#include <QMenu>
#include <QPainter>
#include <QPropertyAnimation>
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

// Material You corners for menus, submenus and drop-down lists
void roundPopup(QWidget* popup)
{
    const bool menu = qobject_cast<QMenu*>(popup);
    if (!menu && !popup->inherits("QComboBoxPrivateContainer"))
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
    line.setAlpha(40);
    const QString border = line.name(QColor::HexArgb);
    const QString back = colors.color(QPalette::Button).name();
    const QString text = colors.color(QPalette::ButtonText).name();
    QString sheet;
    if (menu) {
        sheet = QString("QMenu { background: %1; color: %2; border: 1px solid %3; border-radius: 16px; padding: 6px; }"
                        "QMenu::item { padding: 7px 28px 7px 32px; border-radius: 10px; }"
                        "QMenu::item:selected { background: %4; color: %5; }"
                        "QMenu::item:disabled { color: %6; }"
                        "QMenu::icon { left: 10px; }"
                        "QMenu::separator { height: 1px; background: %3; margin: 4px 10px; }")
                    .arg(back, text, border, colors.color(QPalette::Highlight).name(), colors.color(QPalette::HighlightedText).name(),
                         colors.color(QPalette::Disabled, QPalette::ButtonText).name());
    } else {
        sheet = QString("QComboBoxPrivateContainer { background: %1; border: 1px solid %2; border-radius: 14px; padding: 6px; }"
                        "QAbstractItemView { background: transparent; border: none; }")
                    .arg(back, border);
    }
    if (popup->styleSheet() != sheet)
        popup->setStyleSheet(sheet);
}
}  // namespace

bool UiAnimator::eventFilter(QObject* watched, QEvent* event)
{
    if ((event->type() != QEvent::Show && event->type() != QEvent::Polish) || !watched->isWidgetType())
        return false;
    auto* widget = static_cast<QWidget*>(watched);
    if (!widget->isWindow())
        return false;
    roundPopup(widget);
    if (event->type() == QEvent::Polish)
        return false;
    const bool menu = qobject_cast<QMenu*>(widget);
    const bool popup = menu || widget->inherits("QComboBoxPrivateContainer") || widget->inherits("QTipLabel");
    if (!popup && !qobject_cast<QDialog*>(widget))
        return false;
    widget->setWindowOpacity(0);
    animate(widget, "windowOpacity", 0.0, 1.0, popup ? 150 : 220);
    if (menu)
        animate(widget, "pos", widget->pos() - QPoint(0, 10), widget->pos(), 220, expressiveSpring());
    return false;
}

void UiAnimator::reveal(QWidget* parent, const QRect& area)
{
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
