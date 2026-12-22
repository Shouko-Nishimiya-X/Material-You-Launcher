// SPDX-License-Identifier: GPL-3.0-only
#include "Monet.h"

#include <QImage>
#include <QImageReader>
#include <QRegularExpression>
#include <QtMath>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
struct Lch {
    double l, c, h;
};

double toLinear(double v)
{
    return v <= 0.04045 ? v / 12.92 : qPow((v + 0.055) / 1.055, 2.4);
}

double fromLinear(double v)
{
    v = qBound(0.0, v, 1.0);
    return v <= 0.0031308 ? v * 12.92 : 1.055 * qPow(v, 1 / 2.4) - 0.055;
}

// OKLab keeps the perceived lightness when the hue changes, so text stays readable
Lch toLch(const QColor& color)
{
    const double r = toLinear(color.redF()), g = toLinear(color.greenF()), b = toLinear(color.blueF());
    const double l = std::cbrt(0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b);
    const double m = std::cbrt(0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b);
    const double s = std::cbrt(0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b);
    const double a = 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s;
    const double bb = 0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s;
    return { 0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s, std::hypot(a, bb), std::atan2(bb, a) };
}

QColor fromLch(const Lch& lch, double alpha)
{
    const double a = lch.c * std::cos(lch.h), b = lch.c * std::sin(lch.h);
    const double l = std::pow(lch.l + 0.3963377774 * a + 0.2158037573 * b, 3);
    const double m = std::pow(lch.l - 0.1055613458 * a - 0.0638541728 * b, 3);
    const double s = std::pow(lch.l - 0.0894841775 * a - 1.2914855480 * b, 3);
    return QColor::fromRgbF(fromLinear(4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s),
                            fromLinear(-1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s),
                            fromLinear(-0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s), alpha);
}

QImage wallpaper()
{
#ifdef Q_OS_WIN
    wchar_t path[MAX_PATH] = {};
    if (SystemParametersInfoW(SPI_GETDESKWALLPAPER, MAX_PATH, path, 0)) {
        QImageReader reader(QString::fromWCharArray(path));
        reader.setDecideFormatFromContent(true);
        return reader.read();
    }
#endif
    return {};
}

// Hue shift from the base purple to the most colourful hue of the wallpaper
double computeShift()
{
    const QImage source = wallpaper();
    if (source.isNull())
        return 0;
    const QImage image = source.scaled(64, 64);
    double bins[36] = {};
    double x[36] = {}, y[36] = {};
    for (int row = 0; row < image.height(); ++row) {
        for (int col = 0; col < image.width(); ++col) {
            const Lch p = toLch(image.pixelColor(col, row));
            if (p.c < 0.04 || p.l < 0.2 || p.l > 0.95)
                continue;  // greys, black and white have no useful hue
            const int bin = qBound(0, int((p.h + M_PI) / (2 * M_PI) * 36), 35);
            bins[bin] += p.c;
            x[bin] += p.c * std::cos(p.h);
            y[bin] += p.c * std::sin(p.h);
        }
    }
    int best = 0;
    for (int i = 1; i < 36; ++i)
        if (bins[i] > bins[best])
            best = i;
    if (bins[best] <= 0)
        return 0;  // no wallpaper or a grey one: keep the base colours
    return std::atan2(y[best], x[best]) - toLch(QColor("#6750a4")).h;
}
}  // namespace

namespace Monet {
QColor tint(const QColor& color)
{
    static const double shift = computeShift();
    if (shift == 0)
        return color;
    Lch lch = toLch(color);
    lch.h += shift;
    return fromLch(lch, color.alphaF());
}

QString tintSheet(QString sheet)
{
    static const QRegularExpression hex("#[0-9a-fA-F]{6}");
    qsizetype from = 0;
    for (auto match = hex.match(sheet, from); match.hasMatch(); match = hex.match(sheet, from)) {
        sheet.replace(match.capturedStart(), 7, tint(QColor(match.captured())).name());
        from = match.capturedStart() + 7;
    }
    return sheet;
}
}  // namespace Monet
