// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2024 TheKodeToad <TheKodeToad@proton.me>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "HintOverrideProxyStyle.h"
#include "Monet.h"

#include <QPainter>
#include <QPainterPath>
#include <QSlider>
#include <QStyleOptionButton>
#include <QStyleOptionProgressBar>
#include <QStyleOptionSlider>
#include <QStyleOptionTab>
#include <algorithm>
#include <cmath>

namespace {

struct M3Palette {
    QColor primary;
    QColor onPrimary;
    QColor inactive;
    QColor outline;
    QColor container;
    bool isDark;
};

M3Palette m3Colors(const QStyleOption* opt)
{
    const bool isDark = !opt || opt->palette.color(QPalette::Window).lightness() < 128;
    M3Palette c;
    c.isDark = isDark;
    c.primary = isDark ? Monet::tint(QColor("#d0bcff")) : Monet::tint(QColor("#6750a4"));
    c.onPrimary = isDark ? Monet::tint(QColor("#381e72")) : QColor("#ffffff");
    c.container = isDark ? Monet::tint(QColor("#4f378b")) : Monet::tint(QColor("#eaddff"));
    c.outline = isDark ? Monet::tint(QColor("#938f99")) : Monet::tint(QColor("#79747e"));
    c.inactive = c.primary;
    c.inactive.setAlpha(isDark ? 68 : 58);

    if (opt && !(opt->state & QStyle::State_Enabled)) {
        c.primary.setAlpha(96);
        c.onPrimary.setAlpha(96);
        c.inactive.setAlpha(32);
        c.outline.setAlpha(80);
    }
    return c;
}

// Asymmetric rounded rectangle matching Material 3 Expressive slider & progress tracks
QPainterPath m3TrackPath(const QRectF& r, qreal rTL, qreal rTR, qreal rBR, qreal rBL)
{
    QPainterPath p;
    if (r.width() <= 0.5 || r.height() <= 0.5)
        return p;

    const qreal maxR = std::min(r.width(), r.height()) * 0.5;
    rTL = std::clamp(rTL, 0.0, maxR);
    rTR = std::clamp(rTR, 0.0, maxR);
    rBR = std::clamp(rBR, 0.0, maxR);
    rBL = std::clamp(rBL, 0.0, maxR);

    p.moveTo(r.left() + rTL, r.top());
    p.lineTo(r.right() - rTR, r.top());
    if (rTR > 0)
        p.quadTo(r.right(), r.top(), r.right(), r.top() + rTR);
    p.lineTo(r.right(), r.bottom() - rBR);
    if (rBR > 0)
        p.quadTo(r.right(), r.bottom(), r.right() - rBR, r.bottom());
    p.lineTo(r.left() + rBL, r.bottom());
    if (rBL > 0)
        p.quadTo(r.left(), r.bottom(), r.left(), r.bottom() - rBL);
    p.lineTo(r.left(), r.top() + rTL);
    if (rTL > 0)
        p.quadTo(r.left(), r.top(), r.left() + rTL, r.top());
    p.closeSubpath();
    return p;
}

}  // namespace

HintOverrideProxyStyle::HintOverrideProxyStyle(QStyle* style) : QProxyStyle(style)
{
    setObjectName(baseStyle()->objectName());
}

int HintOverrideProxyStyle::styleHint(QStyle::StyleHint hint,
                                      const QStyleOption* option,
                                      const QWidget* widget,
                                      QStyleHintReturn* returnData) const
{
    // Prevent instances from being activated on single click
    if (hint == QStyle::SH_ItemView_ActivateItemOnSingleClick)
        return 0;

    // Make clicks on sliders directly set absolute position
    if (hint == QStyle::SH_Slider_AbsoluteSetButtons)
        return Qt::LeftButton | Qt::MiddleButton;
    if (hint == QStyle::SH_Slider_PageSetButtons)
        return Qt::RightButton;

    // Disable popups, they ignore QComboBox#maxVisibleItems
    if (hint == QStyle::SH_ComboBox_Popup)
        return 0;

    return QProxyStyle::styleHint(hint, option, widget, returnData);
}

int HintOverrideProxyStyle::pixelMetric(PixelMetric metric,
                                        const QStyleOption* option,
                                        const QWidget* widget) const
{
    switch (metric) {
        case QStyle::PM_SliderThickness:
        case QStyle::PM_SliderControlThickness:
            return 44;
        case QStyle::PM_SliderLength:
            return 16;
        case QStyle::PM_IndicatorWidth:
        case QStyle::PM_IndicatorHeight:
        case QStyle::PM_ExclusiveIndicatorWidth:
        case QStyle::PM_ExclusiveIndicatorHeight:
            return 22;
        case QStyle::PM_ScrollBarExtent:
            return 10;
        case QStyle::PM_ScrollBarSliderMin:
            return 28;
        default:
            return QProxyStyle::pixelMetric(metric, option, widget);
    }
}

void HintOverrideProxyStyle::drawPrimitive(PrimitiveElement element,
                                           const QStyleOption* option,
                                           QPainter* painter,
                                           const QWidget* widget) const
{
    if (!option || !painter) {
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    }

    if (element == QStyle::PE_IndicatorCheckBox) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const auto c = m3Colors(option);
        const bool hovered = (option->state & QStyle::State_MouseOver);
        const bool checked = (option->state & QStyle::State_On);
        const bool partial = (option->state & QStyle::State_NoChange);

        const QRectF r = QRectF(option->rect).adjusted(2, 2, -2, -2);
        if (hovered && (option->state & QStyle::State_Enabled)) {
            QColor halo = c.primary;
            halo.setAlpha(38);
            painter->setPen(Qt::NoPen);
            painter->setBrush(halo);
            painter->drawEllipse(r.center(), r.width() * 0.72, r.height() * 0.72);
        }

        if (checked || partial) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(c.primary);
            painter->drawRoundedRect(r, 5.5, 5.5);

            QPen markPen(c.onPrimary, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            painter->setPen(markPen);
            if (partial) {
                painter->drawLine(QPointF(r.left() + 4.5, r.center().y()),
                                  QPointF(r.right() - 4.5, r.center().y()));
            } else {
                QPainterPath tick;
                tick.moveTo(r.left() + r.width() * 0.22, r.top() + r.height() * 0.52);
                tick.lineTo(r.left() + r.width() * 0.43, r.top() + r.height() * 0.74);
                tick.lineTo(r.left() + r.width() * 0.79, r.top() + r.height() * 0.28);
                painter->drawPath(tick);
            }
        } else {
            painter->setPen(QPen(hovered ? c.primary : c.outline, 2.0));
            painter->setBrush(Qt::NoBrush);
            painter->drawRoundedRect(r, 5.5, 5.5);
        }
        painter->restore();
        return;
    }

    if (element == QStyle::PE_IndicatorRadioButton) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const auto c = m3Colors(option);
        const bool hovered = (option->state & QStyle::State_MouseOver);
        const bool checked = (option->state & QStyle::State_On);

        const QRectF r = QRectF(option->rect).adjusted(2, 2, -2, -2);
        if (hovered && (option->state & QStyle::State_Enabled)) {
            QColor halo = c.primary;
            halo.setAlpha(38);
            painter->setPen(Qt::NoPen);
            painter->setBrush(halo);
            painter->drawEllipse(r.center(), r.width() * 0.72, r.height() * 0.72);
        }

        painter->setPen(QPen(checked || hovered ? c.primary : c.outline, 2.0));
        painter->setBrush(Qt::NoBrush);
        painter->drawEllipse(r);

        if (checked) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(c.primary);
            painter->drawEllipse(r.center(), r.width() * 0.26, r.height() * 0.26);
        }
        painter->restore();
        return;
    }

    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void HintOverrideProxyStyle::drawControl(ControlElement element,
                                         const QStyleOption* option,
                                         QPainter* painter,
                                         const QWidget* widget) const
{
    if (!option || !painter) {
        QProxyStyle::drawControl(element, option, painter, widget);
        return;
    }

    // Material 3 Expressive linear progress bar (matching slider style)
    if (element == QStyle::CE_ProgressBarGroove || element == QStyle::CE_ProgressBarContents) {
        const auto* pb = qstyleoption_cast<const QStyleOptionProgressBar*>(option);
        if (!pb) {
            QProxyStyle::drawControl(element, option, painter, widget);
            return;
        }
        if (element == QStyle::CE_ProgressBarContents)
            return;  // Drawn together with groove for seamless gap & stop dot

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const auto c = m3Colors(option);
        const QRectF full = QRectF(pb->rect);
        const qreal cy = full.center().y();
        const qreal h = 8.0;
        const qreal rOuter = h * 0.5;
        const qreal gap = 4.0;

        const bool indeterminate = (pb->minimum == 0 && pb->maximum == 0);
        const qreal frac = indeterminate
                               ? 0.35
                               : std::clamp(qreal(pb->progress - pb->minimum) /
                                                qreal(std::max(1, pb->maximum - pb->minimum)),
                                            0.0, 1.0);
        const qreal activeW = full.width() * frac;
        if (activeW > 2.0) {
            const QRectF activeRect(full.left(), cy - h * 0.5, activeW, h);
            painter->setPen(Qt::NoPen);
            painter->setBrush(c.primary);
            painter->drawPath(m3TrackPath(activeRect, rOuter, rOuter, rOuter, rOuter));
        }

        const qreal inactLeft = full.left() + (activeW > 2.0 ? activeW + gap : 0.0);
        if (inactLeft < full.right() - 2.0) {
            const QRectF inactiveRect(inactLeft, cy - h * 0.5, full.right() - inactLeft, h);
            painter->setPen(Qt::NoPen);
            painter->setBrush(c.inactive);
            painter->drawPath(m3TrackPath(inactiveRect, rOuter, rOuter, rOuter, rOuter));

            if (inactiveRect.width() > 10.0) {
                painter->setBrush(c.primary);
                painter->drawEllipse(QPointF(full.right() - 4.0, cy), 2.0, 2.0);
            }
        }
        painter->restore();
        return;
    }

    // Material 3 Expressive rounded tab pill indicator
    if (element == QStyle::CE_TabBarTabShape) {
        const auto* tab = qstyleoption_cast<const QStyleOptionTab*>(option);
        if (!tab) {
            QProxyStyle::drawControl(element, option, painter, widget);
            return;
        }
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const auto c = m3Colors(option);
        const bool selected = (tab->state & QStyle::State_Selected);
        const bool hovered = (tab->state & QStyle::State_MouseOver);
        const QRectF r = QRectF(tab->rect).adjusted(3, 3, -3, -3);

        if (selected) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(c.container);
            painter->drawRoundedRect(r, r.height() * 0.5, r.height() * 0.5);
        } else if (hovered) {
            QColor hCol = c.primary;
            hCol.setAlpha(28);
            painter->setPen(Qt::NoPen);
            painter->setBrush(hCol);
            painter->drawRoundedRect(r, r.height() * 0.5, r.height() * 0.5);
        }
        painter->restore();
        return;
    }

    // Minimalist rounded pill scrollbar thumb
    if (element == QStyle::CE_ScrollBarSlider) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const auto c = m3Colors(option);
        const bool hovered = (option->state & QStyle::State_MouseOver) ||
                             (option->state & QStyle::State_Sunken);
        QColor thumb = hovered ? c.primary : c.outline;
        thumb.setAlpha(hovered ? 210 : 120);
        const QRectF r = QRectF(option->rect).adjusted(2, 2, -2, -2);
        const qreal rad = std::min(r.width(), r.height()) * 0.5;
        painter->setPen(Qt::NoPen);
        painter->setBrush(thumb);
        painter->drawRoundedRect(r, rad, rad);
        painter->restore();
        return;
    }

    if (element == QStyle::CE_ScrollBarAddLine || element == QStyle::CE_ScrollBarSubLine ||
        element == QStyle::CE_ScrollBarAddPage || element == QStyle::CE_ScrollBarSubPage) {
        return;
    }

    QProxyStyle::drawControl(element, option, painter, widget);
}

void HintOverrideProxyStyle::drawComplexControl(ComplexControl control,
                                                const QStyleOptionComplex* option,
                                                QPainter* painter,
                                                const QWidget* widget) const
{
    if (control != QStyle::CC_Slider) {
        QProxyStyle::drawComplexControl(control, option, painter, widget);
        return;
    }

    const auto* opt = qstyleoption_cast<const QStyleOptionSlider*>(option);
    if (!opt || !painter) {
        QProxyStyle::drawComplexControl(control, option, painter, widget);
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const auto c = m3Colors(opt);
    const bool enabled = (opt->state & QStyle::State_Enabled);
    const bool hovered = (opt->state & QStyle::State_MouseOver);
    const bool pressed = (opt->activeSubControls & QStyle::SC_SliderHandle) &&
                         (opt->state & QStyle::State_Sunken);

    QColor primary = c.primary;
    if (enabled && hovered && !pressed)
        primary = c.isDark ? primary.lighter(108) : primary.darker(108);

    const int range = std::max(1, opt->maximum - opt->minimum);
    const qreal norm = std::clamp(qreal(opt->sliderPosition - opt->minimum) / qreal(range), 0.0, 1.0);

    const qreal trackThick = 16.0;
    const qreal outerR = 8.0;
    const qreal innerR = 2.0;
    const qreal gap = 6.0;
    const qreal handleThick = pressed ? 3.0 : 4.0;
    const qreal dotR = 2.0;

    // Discrete stops (variant 2) when tickPosition is enabled
    const bool hasDiscreteTicks = opt->tickPosition != QSlider::NoTicks && opt->tickInterval > 0;
    const int numIntervals = hasDiscreteTicks
                                 ? std::max(1, range / std::max(1, opt->tickInterval))
                                 : 0;

    const QRectF full = QRectF(opt->rect);

    if (opt->orientation == Qt::Horizontal) {
        const qreal cy = full.center().y();
        const qreal left = full.left() + 2.0;
        const qreal right = full.right() - 2.0;
        const qreal usableSpan = std::max(0.0, (right - left) - handleThick);
        const qreal handleCenter = left + handleThick * 0.5 + norm * usableSpan;
        const qreal handleLen = std::min(40.0, std::max(26.0, full.height() - 4.0));

        // Active track (left: rounded outer, crisp inner corner)
        const QRectF activeRect(left,
                                cy - trackThick * 0.5,
                                std::max(0.0, (handleCenter - handleThick * 0.5 - gap) - left),
                                trackThick);
        if (activeRect.width() > 2.0) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(primary);
            painter->drawPath(m3TrackPath(activeRect, outerR, innerR, innerR, outerR));
        }

        // Inactive track (right: crisp inner corner, rounded outer)
        const qreal inactLeft = handleCenter + handleThick * 0.5 + gap;
        const QRectF inactiveRect(inactLeft,
                                  cy - trackThick * 0.5,
                                  std::max(0.0, right - inactLeft),
                                  trackThick);
        if (inactiveRect.width() > 2.0) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(c.inactive);
            painter->drawPath(m3TrackPath(inactiveRect, innerR, outerR, outerR, innerR));

            if (!hasDiscreteTicks && inactiveRect.width() > 14.0) {
                painter->setBrush(primary);
                painter->drawEllipse(QPointF(right - 8.0, cy), dotR, dotR);
            }
        }

        if (hasDiscreteTicks && numIntervals <= 24) {
            painter->setPen(Qt::NoPen);
            for (int i = 0; i <= numIntervals; ++i) {
                const qreal frac = qreal(i) / qreal(numIntervals);
                const qreal dx = (i == 0)
                                     ? (left + 8.0)
                                     : (i == numIntervals ? (right - 8.0)
                                                          : (left + handleThick * 0.5 + frac * usableSpan));
                if (std::abs(dx - handleCenter) < (handleThick * 0.5 + gap + 1.0))
                    continue;
                painter->setBrush(dx < handleCenter ? c.onPrimary : primary);
                painter->drawEllipse(QPointF(dx, cy), dotR, dotR);
            }
        }

        // Tall thin vertical pill handle
        const QRectF handleRect(handleCenter - handleThick * 0.5,
                                cy - handleLen * 0.5,
                                handleThick,
                                handleLen);
        painter->setPen(Qt::NoPen);
        painter->setBrush(primary);
        painter->drawRoundedRect(handleRect, handleThick * 0.5, handleThick * 0.5);
    } else {
        const qreal cx = full.center().x();
        const qreal top = full.top() + 2.0;
        const qreal bottom = full.bottom() - 2.0;
        const qreal usableSpan = std::max(0.0, (bottom - top) - handleThick);
        const qreal handleCenter = bottom - handleThick * 0.5 - norm * usableSpan;
        const qreal handleLen = std::min(40.0, std::max(26.0, full.width() - 4.0));

        const QRectF inactiveRect(cx - trackThick * 0.5,
                                  top,
                                  trackThick,
                                  std::max(0.0, (handleCenter - handleThick * 0.5 - gap) - top));
        if (inactiveRect.height() > 2.0) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(c.inactive);
            painter->drawPath(m3TrackPath(inactiveRect, outerR, outerR, innerR, innerR));

            if (!hasDiscreteTicks && inactiveRect.height() > 14.0) {
                painter->setBrush(primary);
                painter->drawEllipse(QPointF(cx, top + 8.0), dotR, dotR);
            }
        }

        const qreal actTop = handleCenter + handleThick * 0.5 + gap;
        const QRectF activeRect(cx - trackThick * 0.5,
                                actTop,
                                trackThick,
                                std::max(0.0, bottom - actTop));
        if (activeRect.height() > 2.0) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(primary);
            painter->drawPath(m3TrackPath(activeRect, innerR, innerR, outerR, outerR));
        }

        const QRectF handleRect(cx - handleLen * 0.5,
                                handleCenter - handleThick * 0.5,
                                handleLen,
                                handleThick);
        painter->setPen(Qt::NoPen);
        painter->setBrush(primary);
        painter->drawRoundedRect(handleRect, handleThick * 0.5, handleThick * 0.5);
    }

    painter->restore();
}
