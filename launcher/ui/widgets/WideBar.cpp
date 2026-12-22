#include "WideBar.h"

#include <QContextMenuEvent>
#include <QCryptographicHash>
#include <QToolButton>
#include <QToolTip>
#include <QFontMetrics>
#include <QEvent>
#include <QEnterEvent>
#include <QPainter>
#include <QStyleOptionToolButton>
#include <QStylePainter>
#include <QVariantAnimation>
#include <QEasingCurve>

#include <algorithm>

class ActionButton : public QToolButton {
    Q_OBJECT
   public:
    ActionButton(QAction* action, QWidget* parent = nullptr, bool use_default_action = false)
        : QToolButton(parent), m_action(action), m_use_default_action(use_default_action)
    {
        setMinimumWidth(0);
        setMinimumHeight(32);
        setMaximumHeight(38);
        // Keep the natural width of the label in vertical toolbars. Expanding
        // with a zero minimum width allowed QMainWindow to compress actions
        // until their text (and icon-only actions) became effectively hidden.
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        setAutoRaise(true);
        setAttribute(Qt::WA_Hover);
        setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        m_hoverAnimation = new QVariantAnimation(this);
        m_hoverAnimation->setDuration(145);
        m_hoverAnimation->setEasingCurve(QEasingCurve::OutCubic);
        connect(m_hoverAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
            m_hoverProgress = value.toReal();
            update();
        });
        // workaround for breeze and breeze forks
        setProperty("_kde_toolButton_alignment", Qt::AlignLeft);

        if (m_use_default_action) {
            setDefaultAction(action);
        } else {
            connect(this, &ActionButton::clicked, action, &QAction::trigger);
        }
        connect(action, &QAction::changed, this, &ActionButton::actionChanged);

        actionChanged();
    };
   public slots:
    void actionChanged()
    {
        setEnabled(m_action->isEnabled());
        // better pop up mode
        if (m_action->menu()) {
            setPopupMode(QToolButton::MenuButtonPopup);
        }
        if (!m_use_default_action) {
            setMenu(m_action->menu());
            setChecked(m_action->isChecked());
            setCheckable(m_action->isCheckable());
            setText(m_action->text());
            setIcon(m_action->icon());
            setToolTip(m_action->toolTip());
            setHidden(!m_action->isVisible());
        }
        // Recompute the minimum width after the action text and icon are applied.
        // This also runs after language changes, so translated labels remain visible.
        setMinimumWidth(sizeHint().width());
        setFocusPolicy(Qt::NoFocus);
    }

   protected:
    bool event(QEvent* event) override
    {
        if (event->type() == QEvent::ToolTip && !toolTip().isEmpty()) {
            const QFontMetrics metrics(QToolTip::font());
            const int tooltipWidth = metrics.horizontalAdvance(toolTip()) + 24;
            QPoint position = mapToGlobal(QPoint(0, height() / 2));
            position.rx() -= tooltipWidth + 8;
            position.ry() -= metrics.height() / 2;
            QToolTip::showText(position, toolTip(), this, rect(), 3000);
            return true;
        }
        return QToolButton::event(event);
    }

    void enterEvent(QEnterEvent* event) override
    {
        animateHover(1.0);
        QToolButton::enterEvent(event);
    }

    void leaveEvent(QEvent* event) override
    {
        animateHover(0.0);
        QToolButton::leaveEvent(event);
    }

    void paintEvent(QPaintEvent*) override
    {
        QStylePainter painter(this);
        QStyleOptionToolButton option;
        initStyleOption(&option);
        const bool pressed = option.state & QStyle::State_Sunken;
        option.state &= ~QStyle::State_MouseOver;
        // hovered buttons rise above the rest
        option.rect.adjust(1, 3, -1, -2);
        const qreal lift = isEnabled() && !pressed ? m_hoverProgress : 0.0;
        if (lift > 0.01) {
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(0, 0, 0, qRound(140 * lift)));
            painter.drawRoundedRect(option.rect.translated(0, 2), 14, 14);
            painter.translate(0, -3 * lift);
        }
        if (m_hoverProgress > 0.01 || pressed) {
            QColor tint = palette().color(QPalette::Highlight);
            tint.setAlpha(qBound(0, qRound(42 * m_hoverProgress) + (pressed ? 38 : 0), 88));
            painter.setPen(Qt::NoPen);
            painter.setBrush(tint);
            painter.drawRoundedRect(rect().adjusted(2, 1, -2, -1), 9, 9);
        }
        painter.drawComplexControl(QStyle::CC_ToolButton, option);
    }

   private:
    void animateHover(qreal target)
    {
        m_hoverAnimation->stop();
        m_hoverAnimation->setStartValue(m_hoverProgress);
        m_hoverAnimation->setEndValue(target);
        m_hoverAnimation->start();
    }

    QAction* m_action;
    bool m_use_default_action;
    QVariantAnimation* m_hoverAnimation = nullptr;
    qreal m_hoverProgress = 0.0;
};

WideBar::WideBar(const QString& title, QWidget* parent) : QToolBar(title, parent)
{
    setFloatable(false);
    setMovable(false);
}

WideBar::WideBar(QWidget* parent) : QToolBar(parent)
{
    setFloatable(false);
    setMovable(false);
}

void WideBar::addAction(QAction* action)
{
    BarEntry entry;
    entry.bar_action = addWidget(new ActionButton(action, this, m_use_default_action));
    entry.menu_action = action;
    entry.type = BarEntry::Type::Action;

    m_entries.push_back(entry);
}

void WideBar::addSeparator()
{
    BarEntry entry;
    entry.bar_action = QToolBar::addSeparator();
    entry.type = BarEntry::Type::Separator;

    m_entries.push_back(entry);
}

auto WideBar::getMatching(QAction* act) -> QList<BarEntry>::iterator
{
    auto iter = std::ranges::find_if(m_entries, [act](const BarEntry& entry) { return entry.menu_action == act; });

    return iter;
}

void WideBar::insertActionBefore(QAction* before, QAction* action)
{
    auto iter = getMatching(before);
    if (iter == m_entries.end())
        return;

    BarEntry entry;
    entry.bar_action = insertWidget(iter->bar_action, new ActionButton(action, this, m_use_default_action));
    entry.menu_action = action;
    entry.type = BarEntry::Type::Action;

    m_entries.insert(iter, entry);
}

void WideBar::insertActionAfter(QAction* after, QAction* action)
{
    auto iter = getMatching(after);
    if (iter == m_entries.end())
        return;

    iter++;
    // the action to insert after is present
    // however, the element after it isn't valid
    if (iter == m_entries.end()) {
        // append the action instead of inserting it
        addAction(action);
        return;
    }

    BarEntry entry;
    entry.bar_action = insertWidget(iter->bar_action, new ActionButton(action, this, m_use_default_action));
    entry.menu_action = action;
    entry.type = BarEntry::Type::Action;

    m_entries.insert(iter, entry);
}

QAction* WideBar::insertWidgetBefore(QAction* before, QWidget* widget)
{
    auto iter = getMatching(before);
    if (iter == m_entries.end())
        return nullptr;

    return insertWidget(iter->bar_action, widget);
}

void WideBar::insertSpacer(QAction* action)
{
    auto iter = getMatching(action);
    if (iter == m_entries.end())
        return;

    auto* spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    BarEntry entry;
    entry.bar_action = insertWidget(iter->bar_action, spacer);
    entry.type = BarEntry::Type::Spacer;
    m_entries.insert(iter, entry);
}

QAction* WideBar::insertSeparator(QAction* before)
{
    auto iter = getMatching(before);
    if (iter == m_entries.end())
        return nullptr;

    BarEntry entry;
    entry.bar_action = QToolBar::insertSeparator(iter->bar_action);
    entry.menu_action = entry.bar_action;
    entry.type = BarEntry::Type::Separator;

    m_entries.insert(iter, entry);
    return entry.bar_action;
}

QMenu* WideBar::createContextMenu(QWidget* parent, const QString& title)
{
    auto* contextMenu = new QMenu(title, parent);
    for (auto& item : m_entries) {
        switch (item.type) {
            default:
            case BarEntry::Type::None:
                break;
            case BarEntry::Type::Separator:
            case BarEntry::Type::Spacer:
                contextMenu->addSeparator();
                break;
            case BarEntry::Type::Action:
                contextMenu->addAction(item.menu_action);
                break;
        }
    }
    return contextMenu;
}

void WideBar::removeAction(QAction* action)
{
    auto iter = getMatching(action);
    if (iter == m_entries.end())
        return;

    iter->bar_action->setVisible(false);
    removeAction(iter->bar_action);
    m_entries.erase(iter);
}

#include "WideBar.moc"
