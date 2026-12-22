// SPDX-License-Identifier: GPL-3.0-only
#include "ExpressiveTheme.h"

#include <QObject>

#include "Monet.h"

QString ExpressiveTheme::name()
{
    return QObject::tr("Material 3 Expressive");
}

QPalette ExpressiveTheme::colorScheme()
{
    QPalette p;
    p.setColor(QPalette::Window, QColor(20, 18, 24));
    p.setColor(QPalette::WindowText, QColor(230, 224, 233));
    p.setColor(QPalette::Base, QColor(29, 27, 32));
    p.setColor(QPalette::AlternateBase, QColor(33, 31, 38));
    p.setColor(QPalette::ToolTipBase, QColor(230, 224, 233));
    p.setColor(QPalette::ToolTipText, QColor(50, 47, 53));
    p.setColor(QPalette::Text, QColor(230, 224, 233));
    p.setColor(QPalette::Button, QColor(43, 41, 48));
    p.setColor(QPalette::ButtonText, QColor(230, 224, 233));
    p.setColor(QPalette::BrightText, Qt::white);
    p.setColor(QPalette::Link, QColor(208, 188, 255));
    p.setColor(QPalette::Highlight, QColor(208, 188, 255));
    p.setColor(QPalette::HighlightedText, QColor(56, 30, 114));
    p.setColor(QPalette::PlaceholderText, QColor(147, 143, 153));
    for (auto group : { QPalette::Active, QPalette::Inactive, QPalette::Disabled })
        for (int role = 0; role < QPalette::NColorRoles; ++role) {
            const auto colorRole = static_cast<QPalette::ColorRole>(role);
            p.setColor(group, colorRole, Monet::tint(p.color(group, colorRole)));
        }
    return fadeInactive(p, fadeAmount(), fadeColor());
}

QString ExpressiveTheme::appStyleSheet()
{
    return Monet::tintSheet(R"(
QPushButton { background: #4a4458; color: #e8def8; border: none; border-radius: 16px; padding: 7px 20px; min-height: 18px; }
QPushButton:hover { background: #554e64; }
QPushButton:pressed { border-radius: 8px; }
QPushButton:default { background: #d0bcff; color: #381e72; }
QPushButton:disabled { background: #2b2930; color: #79747e; }
QLineEdit, QComboBox, QSpinBox { background: #36343b; border: 2px solid transparent; border-radius: 12px; padding: 5px 10px; }
QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border-color: #d0bcff; }
QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 24px; border: none; background: transparent; }
QToolButton { border: none; border-radius: 14px; padding: 5px; }
QToolButton:hover { background: #36343b; }
QToolButton:pressed, QToolButton:checked { background: #4a4458; border-radius: 8px; }
QGroupBox { border: 1px solid #49454f; border-radius: 16px; margin-top: 20px; padding-top: 8px; }
QGroupBox::title { subcontrol-origin: margin; left: 12px; }
QMenu { background: #211f26; border: 1px solid #49454f; padding: 6px; }
QMenu::item { padding: 6px 20px; border-radius: 10px; border-bottom: 3px solid transparent; }
QMenu::item:selected { background: #554e64; border-bottom: 3px solid #0b0a0d; }
QTabBar::tab { padding: 8px 18px; border-radius: 16px; margin: 2px; }
QTabBar::tab:selected { background: #4a4458; }
QScrollBar:vertical { width: 10px; background: transparent; }
QScrollBar:horizontal { height: 10px; background: transparent; }
QScrollBar::handle { background: #49454f; border-radius: 5px; min-height: 30px; min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
WideBar { border: none; spacing: 4px; padding: 4px; }
WideBar QToolButton { background: #2b2930; border-radius: 16px; padding: 5px 14px; min-height: 22px; min-width: 130px; text-align: left; }
WideBar QToolButton:hover { background: #4a4458; }
WideBar QToolButton:pressed { background: #4f378b; border-radius: 8px; }
WideBar QToolButton:disabled { color: #79747e; background: #211f26; }
QTreeView, QTableView { border: none; border-radius: 16px; background: #211f26; padding: 4px; }
QTreeView::item { min-height: 32px; }
QTreeView::item:hover { background: #36343b; }
QTreeView::item:selected { background: #4f378b; color: #e6e0e9; }
QHeaderView::section { background: #2b2930; border: none; padding: 7px 10px; }
QAbstractSpinBox { padding-right: 34px; min-height: 22px; }
QAbstractSpinBox::up-button, QAbstractSpinBox::down-button { subcontrol-origin: border; width: 26px; height: 14px; border: none; background: #4a4458; right: 4px; }
QAbstractSpinBox::up-button { subcontrol-position: top right; top: 3px; border-top-left-radius: 9px; border-top-right-radius: 9px; }
QAbstractSpinBox::down-button { subcontrol-position: bottom right; bottom: 3px; border-bottom-left-radius: 9px; border-bottom-right-radius: 9px; }
QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover { background: #625b71; }
QAbstractSpinBox::up-arrow, QComboBox::down-arrow, QHeaderView::up-arrow { width: 12px; height: 12px; }
QAbstractSpinBox::up-arrow { image: url(:/icons/fluent_dark/spin-up.svg); }
QAbstractSpinBox::down-arrow { image: url(:/icons/fluent_dark/spin-down.svg); width: 12px; height: 12px; }
QComboBox::down-arrow, QHeaderView::down-arrow { image: url(:/icons/fluent_dark/spin-down.svg); width: 12px; height: 12px; }
QHeaderView::up-arrow { image: url(:/icons/fluent_dark/spin-up.svg); }
QTabBar QToolButton { background: #4a4458; border-radius: 10px; margin: 2px; padding: 2px; }
QToolBarExtension { background: #4a4458; border-radius: 10px; }
)");
}
