// SPDX-License-Identifier: GPL-3.0-only
#include "WavyProgressBar.h"

#include <QPainter>
#include <QPainterPath>
#include <QtMath>

WavyProgressBar::WavyProgressBar(QWidget* parent) : QProgressBar(parent)
{
    m_timer.setInterval(16);
    connect(&m_timer, &QTimer::timeout, this, qOverload<>(&QWidget::update));
    m_clock.start();
}

void WavyProgressBar::showEvent(QShowEvent* event)
{
    m_timer.start();
    QProgressBar::showEvent(event);
}

void WavyProgressBar::hideEvent(QHideEvent* event)
{
    m_timer.stop();
    QProgressBar::hideEvent(event);
}

void WavyProgressBar::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const bool busy = minimum() == 0 && maximum() == 0;
    const double range = double(maximum()) - minimum();
    const double fraction = (busy || range <= 0) ? 0.0 : qBound(0.0, (double(value()) - minimum()) / range, 1.0);

    double right = width() - 3.0;
    const QString label = (isTextVisible() && !busy) ? text() : QString();
    if (!label.isEmpty()) {
        const int textWidth = fontMetrics().horizontalAdvance(label);
        painter.setPen(palette().color(QPalette::WindowText));
        painter.drawText(QRectF(width() - textWidth, 0, textWidth, height()), Qt::AlignCenter, label);
        right -= textWidth + 8;
    }

    const double left = 3.0;
    const double mid = height() / 2.0;
    const double length = qMax(0.0, right - left);
    const double time = m_clock.elapsed() / 1000.0;

    double start = left;
    double end = left + length * fraction;
    if (busy) {
        const double head = std::fmod(time / 1.6, 1.0) * 1.4;
        start = left + length * qBound(0.0, head - 0.4, 1.0);
        end = left + length * qBound(0.0, head, 1.0);
    }

    const QColor active = palette().color(QPalette::Highlight);
    QColor track = active;
    track.setAlpha(60);

    // straight track before and after the active part, with a small gap
    constexpr double gap = 8.0;
    painter.setPen(QPen(track, 4, Qt::SolidLine, Qt::RoundCap));
    if (busy && start - gap > left)
        painter.drawLine(QPointF(left, mid), QPointF(start - gap, mid));
    const double trackStart = (end > left) ? end + gap : left;
    if (trackStart < right)
        painter.drawLine(QPointF(trackStart, mid), QPointF(right, mid));

    if (end > start) {
        // the wave flattens once the task is done
        const double amplitude = fraction >= 1.0 ? 0.0 : qMin(3.0, height() / 2.0 - 3.0);
        auto waveY = [&](double x) { return mid + qMax(0.0, amplitude) * qSin((x / 32.0 - time) * 2 * M_PI); };
        QPainterPath wave(QPointF(start, waveY(start)));
        for (double x = start + 1; x < end; x += 1)
            wave.lineTo(x, waveY(x));
        wave.lineTo(end, waveY(end));
        painter.setPen(QPen(active, 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawPath(wave);
    }

    // stop indicator
    if (!busy && fraction < 1.0) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(active);
        painter.drawEllipse(QPointF(right, mid), 2, 2);
    }
}
