// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "FusionTheme.h"

class ExpressiveTheme : public FusionTheme {
   public:
    QString id() override { return "m3-expressive"; }
    QString name() override;
    QString tooltip() override { return ""; }
    bool hasStyleSheet() override { return true; }
    QString appStyleSheet() override;
    QPalette colorScheme() override;
    double fadeAmount() override { return 0.5; }
    QColor fadeColor() override { return QColor(73, 69, 79); }
};
