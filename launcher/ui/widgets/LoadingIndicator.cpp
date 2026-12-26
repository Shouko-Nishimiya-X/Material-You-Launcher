// SPDX-License-Identifier: GPL-3.0-only
#include "LoadingIndicator.h"

#include <QEasingCurve>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace {
constexpr int kShapes = 7;
constexpr int kPoints = 120;
constexpr int kMorphMs = 650;

double lobes(double a, int n, double depth)
{
    return (1.0 + depth * qCos(n * a)) / (1.0 + depth);
}

double ellipse(double a, double rx, double ry)
{
    return (rx * ry) / std::hypot(ry * qCos(a), rx * qSin(a));
}

// Radius (0..1) of each shape at angle a, in the order used by Material 3
double radius(int shape, double a)
{
    switch (shape) {
        case 0:
            return lobes(a, 10, 0.10);  // soft burst
        case 1:
            return lobes(a, 9, 0.06);  // 9-sided cookie
        case 2:
            return lobes(a, 5, 0.07);  // pentagon
        case 3:
            return ellipse(a + M_PI / 4, 1.0, 0.62);  // pill
        case 4:
            return lobes(a, 8, 0.08);  // sunny
        case 5:
            return lobes(a, 4, 0.15);  // 4-sided cookie
        default:
            return ellipse(a - M_PI / 4, 1.0, 0.74);  // oval
    }
}
}  // namespace

LoadingIndicator::LoadingIndicator(QWidget* parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_timer.setInterval(16);
    connect(&m_timer, &QTimer::timeout, this, qOverload<>(&QWidget::update));
    m_clock.start();
}

void LoadingIndicator::setIcon(const QIcon& icon)
{
    m_icon = icon;
    update();
}

void LoadingIndicator::showEvent(QShowEvent* event)
{
    m_timer.start();
    QWidget::showEvent(event);
}

void LoadingIndicator::hideEvent(QHideEvent* event)
{
    m_timer.stop();
    QWidget::hideEvent(event);
}

void LoadingIndicator::paintEvent(QPaintEvent*)
{
    const qint64 now = m_clock.elapsed();
    const qint64 step = now / kMorphMs;
    const double local = double(now % kMorphMs) / kMorphMs;

    QEasingCurve spring(QEasingCurve::OutBack);
    spring.setOvershoot(1.4);
    const double t = spring.valueForProgress(local);

    const int from = step % kShapes;
    const int to = (step + 1) % kShapes;
    const double scale = qMin(width(), height()) / 2.0 * 0.90;

    QPainterPath path;
    for (int i = 0; i < kPoints; ++i) {
        const double a = 2 * M_PI * i / kPoints;
        const double r = scale * (radius(from, a) * (1 - t) + radius(to, a) * t);
        const QPointF p(r * qCos(a), r * qSin(a));
        if (i == 0)
            path.moveTo(p);
        else
            path.lineTo(p);
    }
    path.closeSubpath();

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.save();
    painter.translate(rect().center());
    // slow constant spin plus a quarter turn on every morph
    painter.rotate(std::fmod(now * 0.05 + 90.0 * (step + t), 360.0));
    painter.fillPath(path, palette().color(QPalette::Highlight));
    painter.restore();

    if (!m_icon.isNull()) {
        const int iconPx = qRound(qMin(width(), height()) * 0.50);
        const QRect iconRect((width() - iconPx) / 2, (height() - iconPx) / 2, iconPx, iconPx);
        m_icon.paint(&painter, iconRect);
    }
}
