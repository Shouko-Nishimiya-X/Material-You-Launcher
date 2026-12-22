// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QColor>
#include <QString>

/** Material You colours taken from the Windows desktop wallpaper. */
namespace Monet {
/** Moves a colour of the purple base palette to the wallpaper hue, keeping its lightness and alpha. */
QColor tint(const QColor& color);
/** Same for every #rrggbb found in a style sheet. */
QString tintSheet(QString sheet);
}  // namespace Monet
