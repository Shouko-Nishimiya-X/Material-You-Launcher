// SPDX-License-Identifier: GPL-3.0-only
#include "UiAnimator.h"

#include <QDialog>
#include <QEvent>
#include <QMenu>
#include <QPainter>
#include <QPropertyAnimation>
#include <QVariantAnimation>
#include <QWidget>

namespace {
void animate(QWidget* target, const QByteArray& property, const QVariant& from, const QVariant& to, int duration)
{
    auto* animation = new QPropertyAnimation(target, property, target);
    animation->setDuration(duration);
    animation->setEasingCurve(QEasingCurve::OutCubic);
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
}  // namespace

bool UiAnimator::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() != QEvent::Show || !watched->isWidgetType())
        return false;
    auto* widget = static_cast<QWidget*>(watched);
    if (!widget->isWindow())
        return false;
    const bool menu = qobject_cast<QMenu*>(widget);
    const bool popup = menu || widget->inherits("QComboBoxPrivateContainer") || widget->inherits("QTipLabel");
    if (!popup && !qobject_cast<QDialog*>(widget))
        return false;
    widget->setWindowOpacity(0);
    animate(widget, "windowOpacity", 0.0, 1.0, popup ? 150 : 220);
    if (menu)
        animate(widget, "pos", widget->pos() - QPoint(0, 10), widget->pos(), 180);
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
    fade->setStartValue(1.0);
    fade->setEndValue(0.0);
    QObject::connect(fade, &QVariantAnimation::valueChanged, veil, [veil](const QVariant& value) {
        veil->strength = value.toReal();
        veil->update();
    });
    QObject::connect(fade, &QVariantAnimation::finished, veil, &QObject::deleteLater);
    fade->start();
}
