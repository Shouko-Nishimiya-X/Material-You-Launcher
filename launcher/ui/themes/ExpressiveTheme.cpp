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
    p.setColor(QPalette::ToolTipBase, QColor(50, 47, 53));
    p.setColor(QPalette::ToolTipText, QColor(230, 224, 233));
    p.setColor(QPalette::Text, QColor(230, 224, 233));
    p.setColor(QPalette::Button, QColor(43, 41, 48));
    p.setColor(QPalette::ButtonText, QColor(230, 224, 233));
    p.setColor(QPalette::BrightText, Qt::white);
    p.setColor(QPalette::Link, QColor(208, 188, 255));
    p.setColor(QPalette::Highlight, QColor(79, 55, 139));
    p.setColor(QPalette::HighlightedText, QColor(232, 222, 248));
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
QDialog, QWizard { background: #141218; color: #e6e0e9; }
QLabel { background: transparent; color: #e6e0e9; }
QLabel:disabled { color: #938f99; }
QScrollArea, QAbstractScrollArea { background: transparent; border: none; }
QPushButton { background-color: #4a4458; color: #e8def8; border: 1px solid transparent; border-radius: 14px; padding: 6px 18px; min-height: 20px; }
QPushButton:hover { background-color: #554e64; }
QPushButton:pressed { border-radius: 8px; }
QPushButton:default { background-color: #d0bcff; color: #381e72; border-color: transparent; }
QPushButton:default:hover { background-color: #e8def8; }
QPushButton:disabled { background-color: #2b2930; color: #79747e; }
QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateTimeEdit { background-color: #36343b; color: #e6e0e9; border: 2px solid transparent; border-radius: 12px; padding: 5px 12px; min-height: 20px; }
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus, QDateTimeEdit:focus { border-color: #d0bcff; }
QLineEdit:disabled, QComboBox:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QDateTimeEdit:disabled { background-color: #2b2930; color: #79747e; }
QTextEdit, QPlainTextEdit { background-color: #211f26; color: #e6e0e9; border: 2px solid transparent; border-radius: 14px; padding: 8px 10px; }
QTextEdit:focus, QPlainTextEdit:focus { border-color: #d0bcff; }
QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 24px; border: none; background: transparent; }
QComboBox QAbstractItemView { background-color: #2b2930; color: #e6e0e9; border: 1px solid #49454f; border-radius: 12px; padding: 4px; outline: none; selection-background-color: #4f378b; selection-color: #e8def8; }
QComboBox QAbstractItemView::item { min-height: 28px; padding: 4px 10px; border-radius: 8px; }
QComboBox QAbstractItemView::item:selected { background-color: #4f378b; color: #e8def8; }
QToolButton { border: 1px solid transparent; border-radius: 12px; padding: 5px; color: #e6e0e9; }
QToolButton:hover { background-color: #36343b; }
QToolButton:pressed, QToolButton:checked { background-color: #4a4458; border-radius: 7px; }
QCheckBox, QRadioButton { spacing: 8px; padding: 3px 2px; color: #e6e0e9; background: transparent; }
QCheckBox:disabled, QRadioButton:disabled { color: #79747e; }
QGroupBox { border: 1px solid #49454f; border-radius: 14px; margin-top: 20px; padding-top: 8px; color: #e6e0e9; }
QGroupBox::title { subcontrol-origin: margin; left: 12px; }
QMenu { background-color: #211f26; color: #e6e0e9; border: 1px solid #49454f; border-radius: 14px; padding: 6px; }
QMenu::item { padding: 6px 20px; border-radius: 10px; }
QMenu::item:selected { background-color: #4f378b; color: #e8def8; }
QTabWidget::pane { border: 1px solid #49454f; border-radius: 14px; background-color: #1d1b20; padding: 4px; }
QTabBar::tab { border: 1px solid transparent; padding: 7px 18px; border-radius: 14px; margin: 2px; color: #cac4d0; }
QTabBar::tab:selected { background-color: #4a4458; color: #e8def8; }
QScrollBar:vertical { width: 10px; background: transparent; }
QScrollBar:horizontal { height: 10px; background: transparent; }
QScrollBar::handle { background-color: #49454f; border-radius: 5px; min-height: 30px; min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
WideBar { border: none; spacing: 4px; padding: 4px; background: transparent; }
WideBar QToolButton { background-color: #2b2930; color: #e6e0e9; border: 1px solid transparent; border-radius: 14px; padding: 6px 14px; min-height: 24px; min-width: 130px; text-align: left; }
WideBar QToolButton:hover { background-color: #4a4458; }
WideBar QToolButton:pressed { background-color: #4f378b; border-radius: 8px; }
WideBar QToolButton:disabled { color: #79747e; background-color: #211f26; }
QTreeView, QTableView, QListView { border: 1px solid #2b2930; border-radius: 14px; background-color: #211f26; color: #e6e0e9; padding: 4px; outline: none; }
QTreeView::item, QTableView::item, QListView::item { min-height: 32px; border-radius: 10px; }
QTreeView::item:hover, QTableView::item:hover, QListView::item:hover { background-color: #36343b; }
QTreeView::item:selected, QTableView::item:selected, QListView::item:selected { background-color: #4f378b; color: #e8def8; }
QHeaderView::section { background-color: #2b2930; color: #cac4d0; border: none; padding: 7px 10px; }
QProgressBar { background-color: #36343b; color: #e6e0e9; border: none; border-radius: 6px; text-align: center; min-height: 12px; }
QProgressBar::chunk { background-color: #d0bcff; border-radius: 6px; }
QSlider::groove:horizontal { background-color: #36343b; height: 14px; border-radius: 7px; }
QSlider::sub-page:horizontal { background-color: #4f378b; height: 14px; border-radius: 7px; margin-right: 4px; }
QSlider::add-page:horizontal { background-color: #36343b; height: 14px; border-radius: 7px; margin-left: 4px; }
QSlider::handle:horizontal { background-color: #d0bcff; width: 6px; height: 28px; margin: -7px 3px; border-radius: 3px; }
QSlider::handle:horizontal:hover { background-color: #e8def8; }
QSlider::handle:horizontal:pressed { background-color: #ffffff; width: 4px; }
QSlider::groove:vertical { background-color: #36343b; width: 14px; border-radius: 7px; }
QSlider::sub-page:vertical { background-color: #4f378b; width: 14px; border-radius: 7px; margin-bottom: 4px; }
QSlider::add-page:vertical { background-color: #36343b; width: 14px; border-radius: 7px; margin-top: 4px; }
QSlider::handle:vertical { background-color: #d0bcff; width: 28px; height: 6px; margin: 3px -7px; border-radius: 3px; }
QSlider::handle:vertical:hover { background-color: #e8def8; }
QSlider::handle:vertical:pressed { background-color: #ffffff; height: 4px; }
QStatusBar { background-color: #1d1b20; color: #cac4d0; border-top: 1px solid #49454f; padding: 2px 8px; }
QToolTip { background-color: #322f35; color: #e6e0e9; border: 1px solid #49454f; border-radius: 10px; padding: 6px 12px; }
QSplitter::handle { background-color: #49454f; border-radius: 2px; }
QSplitter::handle:hover { background-color: #d0bcff; }
QDockWidget { background-color: #1d1b20; color: #e6e0e9; }
QDockWidget::title { background-color: #2b2930; padding: 6px 10px; border-radius: 10px; }
QAbstractSpinBox { padding-right: 34px; min-height: 22px; }
QAbstractSpinBox::up-button, QAbstractSpinBox::down-button { subcontrol-origin: border; width: 26px; height: 14px; border: none; background-color: #4a4458; right: 4px; }
QAbstractSpinBox::up-button { subcontrol-position: top right; top: 3px; border-top-left-radius: 9px; border-top-right-radius: 9px; }
QAbstractSpinBox::down-button { subcontrol-position: bottom right; bottom: 3px; border-bottom-left-radius: 9px; border-bottom-right-radius: 9px; }
QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover { background-color: #625b71; }
QAbstractSpinBox::up-arrow, QComboBox::down-arrow, QHeaderView::up-arrow { width: 12px; height: 12px; }
QAbstractSpinBox::up-arrow { image: url(:/icons/fluent_dark/spin-up.svg); }
QAbstractSpinBox::down-arrow { image: url(:/icons/fluent_dark/spin-down.svg); width: 12px; height: 12px; }
QComboBox::down-arrow, QHeaderView::down-arrow { image: url(:/icons/fluent_dark/spin-down.svg); width: 12px; height: 12px; }
QHeaderView::up-arrow { image: url(:/icons/fluent_dark/spin-up.svg); }
QTabBar QToolButton { background-color: #4a4458; border-radius: 10px; margin: 2px; padding: 2px; }
QToolBarExtension { background-color: #4a4458; border-radius: 10px; }
)");
}
