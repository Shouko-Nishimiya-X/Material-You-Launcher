// SPDX-License-Identifier: GPL-3.0-only
#include "HomeView.h"
#include "Application.h"
#include "InstanceList.h"
#include "LaunchController.h"
#include "minecraft/MinecraftInstance.h"
#include "settings/SettingsObject.h"
#include "LoadingIndicator.h"
#include "ui/themes/Monet.h"
#include "WavyProgressBar.h"
#include "ui/themes/CatPainter.h"
#include "ui/themes/ThemeManager.h"

#include <QApplication>
#include <QLabel>
#include <QTimer>

#include <QIcon>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <QtMath>

namespace {
QColor kBg("#141218"), kPanel("#1d1b20"), kCard("#2b2930"), kTonal("#4a4458"), kContainer("#4f378b"), kPrimary("#d0bcff"),
    kOnPrimary("#381e72"), kText("#e6e0e9"), kMuted("#cac4d0");
constexpr int kChipCount = 4;
constexpr int kNavCount = 6;
QString homeText(const char* source, const char* spanish)
{
    const QString language = APPLICATION->settings()->get("Language").toString();
    if (language.startsWith("es", Qt::CaseInsensitive))
        return QString::fromUtf8(spanish);
    return QCoreApplication::translate("HomeView", source);
}
const QStringList chipLabels() { return { homeText("All", "Todos"), homeText("Fabric", "Fabric"), homeText("Forge", "Forge"), homeText("Vanilla", "Vanilla") }; }
const QStringList navigationLabels() { return { homeText("Home", "Inicio"), homeText("Mods", "Mods"), homeText("Accounts", "Cuentas"), homeText("News", "Noticias"), homeText("Settings", "Ajustes"), homeText("More", "Más") }; }
const QStringList kFilterKeys{ QString(), "Fabric", "Forge", "Vanilla" };
constexpr int kW = 181, kH = 161, kGap = 16;
// cards are drawn on a 218x194 design and shrunk to fit kW x kH
constexpr double kCardZoom = kW / 218.0;
// The layout is designed in logical pixels and drawn at this scale
enum Hit { Add = 0, Nav = 10, Chip = 20, Play = 30, Account = 31, CardMenu = 32, Card = 100 };

QRect scaled(const QRect& r, double scale) { return { qRound(r.x() * scale), qRound(r.y() * scale), qRound(r.width() * scale), qRound(r.height() * scale) }; }

// Rotating shape that slowly morphs between two lobe counts
void blob(QPainter& p, QPointF c, double radius, int lobes, const QColor& color, double time = 0, double speed = 0)
{
    const double phase = 0.5 + 0.5 * qSin(time * 0.72);
    const double t = phase * phase * (3.0 - 2.0 * phase);
    const double spin = time * speed;
    const int other = lobes > 6 ? lobes - 4 : lobes + 4;
    QPolygonF poly;
    for (int i = 0; i < 120; ++i) {
        const double a = 2 * M_PI * i / 120;
        const double r = radius * (1 + 0.12 * ((1 - t) * qCos(lobes * a) + t * qCos(other * a))) / 1.12;
        poly << c + QPointF(r * qCos(a + spin), r * qSin(a + spin));
    }
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPolygon(poly);
}

// Navigation icons on a 24x24 grid: home, mods, accounts, news, settings, more
void icon(QPainter& p, int kind, QPointF c, const QColor& color)
{
    QPainterPath path;
    path.setFillRule(Qt::WindingFill);
    switch (kind) {
        case 0:
            path.addPolygon(QPolygonF({ { -10, -1 }, { 0, -10 }, { 10, -1 }, { 7, -1 }, { 7, 9 }, { 2, 9 }, { 2, 3 }, { -2, 3 },
                                        { -2, 9 }, { -7, 9 }, { -7, -1 } }));
            break;
        case 1: {  // puzzle piece
            path.addRoundedRect(QRectF(-9, -5, 14, 14), 2, 2);
            path.addEllipse(QPointF(-2, -6), 3.5, 3.5);
            path.addEllipse(QPointF(6, 2), 3.5, 3.5);
            break;
        }
        case 2:
            path.addEllipse(QPointF(0, -5), 4.5, 4.5);
            path.moveTo(-9, 9);
            path.cubicTo(-9, -1, 9, -1, 9, 9);
            path.closeSubpath();
            break;
        case 3:  // newspaper, lines are cut out
            path.setFillRule(Qt::OddEvenFill);
            path.addRoundedRect(QRectF(-10, -8, 20, 16), 2, 2);
            path.addRect(-7, -5, 14, 3);
            path.addRect(-7, 0, 6, 5);
            path.addRect(1, 0, 6, 1.6);
            path.addRect(1, 3.4, 6, 1.6);
            break;
        case 4: {  // gear
            QPolygonF teeth;
            for (int i = 0; i < 32; ++i) {
                const double a = 2 * M_PI * (i - 0.5) / 32;
                const double r = (i % 4 < 2) ? 10.5 : 7.5;
                teeth << QPointF(r * qCos(a), r * qSin(a));
            }
            path.setFillRule(Qt::OddEvenFill);
            path.addPolygon(teeth);
            path.closeSubpath();
            path.addEllipse(QPointF(0, 0), 3.5, 3.5);
            break;
        }
        default:
            for (int x : { -7, 0, 7 })
                path.addEllipse(QPointF(x, 0), 2.6, 2.6);
    }
    p.fillPath(path.translated(c), color);
}

// 0 not running, 1 starting, 2 game open
int runState(const QModelIndex& index)
{
    if (!index.isValid())
        return 0;
    auto* instance = APPLICATION->instances()->getInstanceById(index.data(InstanceList::InstanceIDRole).toString());
    if (!instance || !instance->isRunning())
        return 0;
    const auto* controller = instance->launchController();
    return controller && !controller->isGameOpen() ? 1 : 2;
}

void box(QPainter& p, const QRectF& r, int radius, const QColor& color)
{
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawRoundedRect(r, radius, radius);
}

void focusOutline(QPainter& p, const QRectF& r, int radius = 12)
{
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(kPrimary, 2));
    p.drawRoundedRect(r.adjusted(2, 2, -2, -2), radius, radius);
}

void text(QPainter& p, const QRectF& r, const QString& s, int px, const QColor& color, int flags = Qt::AlignCenter, bool bold = false)
{
    QFont f = p.font();
    f.setPixelSize(px);
    f.setBold(bold);
    p.setFont(f);
    p.setPen(color);
    p.drawText(r, flags, p.fontMetrics().elidedText(s, Qt::ElideRight, qFloor(r.width())));
}
}  // namespace

HomeView::HomeView(QItemSelectionModel* selection, std::function<QString(const QModelIndex&)> subtitle, QWidget* parent)
    : QWidget(parent), m_selection(selection), m_subtitle(std::move(subtitle)), m_search(new QLineEdit(this))
    , m_indicator(new LoadingIndicator(this))
    , m_bar(new WavyProgressBar(this))
{
    // done here and not at load time: reading the wallpaper needs the application to exist
    static const bool tinted = [] {
        for (QColor* color : { &kBg, &kPanel, &kCard, &kTonal, &kContainer, &kPrimary, &kOnPrimary, &kText, &kMuted })
            *color = Monet::tint(*color);
        return true;
    }();
    Q_UNUSED(tinted)
    setMinimumSize(qRound(940 * 0.8), qRound(520 * 0.8));
    setAccessibleName(homeText("Home", "Inicio"));
    setAccessibleDescription(homeText("Launcher home. Use Tab and arrow keys to navigate controls.", "Pantalla principal del launcher. Usa Tab y las flechas para navegar."));
    setMouseTracking(true);
    m_clock.start();
    if (window())
        window()->installEventFilter(this);
    m_frameTimer = new QTimer(this);
    m_frameTimer->setTimerType(Qt::CoarseTimer);
    connect(m_frameTimer, &QTimer::timeout, this, &HomeView::animate);
    if (isVisible() && window()->isActiveWindow()) m_frameTimer->start(30);
    m_indicator->hide();
    m_bar->setTextVisible(false);
    m_bar->setValue(0);
    m_snowTimer = new QTimer(this);
    m_snowTimer->setTimerType(Qt::CoarseTimer);
    m_snowTimer->setInterval(33);
    connect(m_snowTimer, &QTimer::timeout, this, &HomeView::updateSnowflakes);
    m_pollTimer = new QTimer(this);
    m_pollTimer->setTimerType(Qt::CoarseTimer);
    connect(m_pollTimer, &QTimer::timeout, this, &HomeView::pollDownload);
    m_pollTimer->setInterval(500);
    if (isVisible())
        m_pollTimer->start();
    setFocusPolicy(Qt::StrongFocus);
    m_search->setPlaceholderText(homeText("Search instances…", "Buscar instancias…"));
    m_search->setAccessibleName(homeText("Search instances", "Buscar instancias"));
    m_search->setAccessibleDescription(homeText("Filter instances by name.", "Filtrar instancias por nombre."));
    m_search->setStyleSheet(Monet::tintSheet("background:#36343b;color:#e6e0e9;border:none;border-radius:19px;padding:0 18px;"));
    connect(m_search, &QLineEdit::textChanged, this, [this] {
        m_scroll = m_scrollTarget = 0;
        update();
    });
    connect(m_selection, &QItemSelectionModel::currentChanged, this, [this] { update(); });
    auto* model = m_selection->model();
    connect(model, &QAbstractItemModel::dataChanged, this, [this] { refresh(); });
    connect(model, &QAbstractItemModel::rowsInserted, this, [this] { refresh(); });
    connect(model, &QAbstractItemModel::rowsRemoved, this, [this] { refresh(); });
    connect(model, &QAbstractItemModel::modelReset, this, [this] { refresh(); });
    connect(model, &QAbstractItemModel::layoutChanged, this, [this] { refresh(); });
}

void HomeView::setBackground(const QString& path)
{
    m_photo = QPixmap(path);
    update();
}

void HomeView::setCatVisible(bool visible)
{
    if (m_catVisible == visible && (!visible || m_catPainter))
        return;

    m_catVisible = visible;
    delete m_catPainter;
    m_catPainter = nullptr;
    if (m_catVisible) {
        const QString path = APPLICATION->themeManager()->getCatPack();
        if (!path.isEmpty()) {
            m_catPainter = new CatPainter(path, this);
            connect(m_catPainter, &CatPainter::updateFrame, this, [this] { update(); });
            m_catPainter->setRunning(isVisible() && window() && window()->isActiveWindow());
        }
    }
    update();
}

void HomeView::reloadCatPack()
{
    if (!m_catVisible)
        return;
    delete m_catPainter;
    m_catPainter = nullptr;
    const QString path = APPLICATION->themeManager()->getCatPack();
    if (!path.isEmpty()) {
        m_catPainter = new CatPainter(path, this);
        connect(m_catPainter, &CatPainter::updateFrame, this, [this] { update(); });
        m_catPainter->setRunning(isVisible() && window() && window()->isActiveWindow());
    }
    update();
}

void HomeView::setSnowEnabled(bool enabled)
{
    if (m_snowEnabled == enabled) {
        syncSnowTimer();
        return;
    }

    m_snowEnabled = enabled;
    if (!enabled) {
        if (m_snowTimer)
            m_snowTimer->stop();
        m_snowflakes.clear();
    } else {
        updateSnowflakes();
        syncSnowTimer();
    }
    update();
}

void HomeView::syncSnowTimer()
{
    if (!m_snowTimer)
        return;

    const bool shouldRun = m_snowEnabled && isVisible() && window() && window()->isActiveWindow();
    if (shouldRun) {
        if (!m_snowTimer->isActive())
            m_snowTimer->start();
    } else {
        m_snowTimer->stop();
    }
}

void HomeView::updateSnowflakes()
{
    if (!m_snowEnabled || !isVisible())
        return;

    const int width = viewW();
    const int height = viewH();
    if (width <= 0 || height <= 0)
        return;

    const int targetCount = qBound(18, width * height / 16000, 150);
    while (m_snowflakes.size() < targetCount) {
        Snowflake flake;
        const int panelWidth = qMax(1, width - 128);
        const int panelHeight = qMax(1, height - 32);
        flake.position = QPointF(112 + QRandomGenerator::global()->bounded(panelWidth),
                                 16 + QRandomGenerator::global()->bounded(panelHeight));
        flake.radius = QRandomGenerator::global()->bounded(12, 34) / 10.0;
        flake.opacity = QRandomGenerator::global()->bounded(35, 76) / 100.0;
        flake.speedX = QRandomGenerator::global()->bounded(-12, 13) / 100.0;
        flake.speedY = QRandomGenerator::global()->bounded(8, 24) / 10.0;
        flake.phase = QRandomGenerator::global()->bounded(0, 628) / 100.0;
        flake.amplitude = QRandomGenerator::global()->bounded(20, 100) / 100.0;
        m_snowflakes.append(flake);
    }
    while (m_snowflakes.size() > targetCount)
        m_snowflakes.removeLast();

    for (auto& flake : m_snowflakes) {
        flake.phase += 0.035;
        flake.position.rx() += flake.speedX + qSin(flake.phase) * flake.amplitude;
        flake.position.ry() += flake.speedY;
        const int panelRight = width - 16;
        const int panelBottom = height - 16;
        if (flake.position.y() > panelBottom + 5) {
            flake.position.setY(11);
            flake.position.setX(112 + QRandomGenerator::global()->bounded(qMax(1, width - 128)));
        }
        if (flake.position.x() < 107)
            flake.position.setX(panelRight + 5);
        else if (flake.position.x() > panelRight + 5)
            flake.position.setX(107);
    }
    update();
}

void HomeView::setPlayer(const QString& name, const QPixmap& face)
{
    m_player = name;
    m_face = face;
    update();
}

// Mirrors whatever progress dialog is open into the bottom bar
void HomeView::pollDownload()
{
    QWidget* dialog = nullptr;
    for (auto* widget : QApplication::topLevelWidgets())
        if (widget->isVisible() && (widget->inherits("ProgressDialog") || widget->inherits("LaunchScreen")))
            dialog = widget;

    const auto* source = dialog ? dialog->findChild<QProgressBar*>("globalProgressBar") : nullptr;
    const auto* label = dialog ? dialog->findChild<QLabel*>("globalStatusLabel") : nullptr;

    m_indicator->setVisible(source);
    if (source) {
        m_bar->setRange(source->minimum(), source->maximum());
        m_bar->setValue(source->value());
    } else {
        m_bar->setRange(0, 100);
        m_bar->setValue(0);
    }
    const QString status = label ? label->text() : QString();
    if (status != m_status) {
        m_status = status;
        update();
    }
}

void HomeView::refresh()
{
    m_cache.clear();
    update();
}

QList<QPersistentModelIndex> HomeView::visibleItems() const
{
    QList<QPersistentModelIndex> out;
    const auto* model = m_selection->model();
    for (int row = 0; row < model->rowCount(); ++row) {
        const QPersistentModelIndex index = model->index(row, 0);
        if (!m_cache.contains(index))
            m_cache.insert(index, m_subtitle(index));
        const QString sub = m_cache.value(index);
        // "Forge" must not match "NeoForge"
        if (m_filter && !sub.startsWith(kFilterKeys[m_filter]))
            continue;
        if (index.data().toString().contains(m_search->text(), Qt::CaseInsensitive))
            out << index;
    }
    return out;
}

int HomeView::viewW() const
{
    return qRound(width() / m_scale);
}

int HomeView::viewH() const
{
    return qRound(height() / m_scale);
}

void HomeView::animate()
{
    if (!isVisible() || window()->isMinimized() || !window()->isActiveWindow())
        return;
    // decorative motion pauses in the background to save CPU
    m_time = m_clock.elapsed() / 1000.0;
    if (m_hover >= 0 && !m_glow.contains(m_hover))
        m_glow.insert(m_hover, 0);
    for (auto it = m_glow.begin(); it != m_glow.end(); ++it)
        it.value() += ((it.key() == m_hover ? 1.0 : 0.0) - it.value()) * 0.25;
    m_press += ((m_pressed == Play ? 1.0 : 0.0) - m_press) * 0.42;
    m_filterPosition += (m_filter - m_filterPosition) * 0.40;
    if (qAbs(m_filter - m_filterPosition) < 0.01)
        m_filterPosition = m_filter;
    m_filterBounce *= 0.70;
    m_enter += (1.0 - m_enter) * 0.23;
    const int delta = m_scrollTarget - m_scroll;
    m_scroll += qAbs(delta) < 4 ? delta : delta / 4;
    update();
}

int HomeView::hitTest(const QPoint& p) const
{
    const int card = cardAt(p);
    if (card >= 0) {
        const auto items = visibleItems();
        const bool selected = items[card] == m_selection->currentIndex();
        const bool hovered = m_hoverCard == card;
        return (selected || hovered) && menuRect(cardRect(card)).contains(p) ? int(CardMenu) : Card + card;
    }
    if (QRect(24, 24, 64, 56).contains(p))
        return Add;
    if (playRect().contains(p))
        return Play;
    if (accountRect().contains(p))
        return Account;
    for (int i = 0; i < kNavCount; ++i)
        if (navRect(i).contains(p))
            return Nav + i;
    for (int i = 0; i < kChipCount; ++i)
        if (chipRect(i).contains(p))
            return Chip + i;
    return -1;
}

QRect HomeView::cardRect(int i) const
{
    const int columns = qMax(1, (gridRect().width() + kGap) / (kW + kGap));
    return { 148 + (i % columns) * (kW + kGap), 172 + (i / columns) * (kH + kGap) - m_scroll, kW, kH };
}

int HomeView::cardAt(const QPoint& p) const
{
    if (!gridRect().contains(p))
        return -1;
    const int count = visibleItems().size();
    for (int i = 0; i < count; ++i)
        if (cardRect(i).contains(p))
            return i;
    return -1;
}

void HomeView::resizeEvent(QResizeEvent*)
{
    m_scale = qBound(0.8, qMin(width() / 940.0, height() / 520.0), 1.0);
    m_search->setGeometry(scaled({ qMax(670, viewW() - 410), 42, qMax(160, qMin(360, viewW() - 700)), 48 }, m_scale));
    const QRect d = downloadRect();
    m_indicator->setGeometry(scaled({ d.x() + 16, d.y() + 12, 48, 48 }, m_scale));
    m_bar->setGeometry(scaled({ d.x() + 78, d.y() + 42, qMax(80, d.width() - 100), 18 }, m_scale));
    m_scroll = m_scrollTarget = 0;
}

void HomeView::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    p.fillRect(rect(), kBg);
    p.scale(m_scale, m_scale);
    box(p, QRectF(112.0, 16.0, static_cast<qreal>(viewW() - 128), static_cast<qreal>(viewH() - 32)), 28, kPanel);
    {
        const QRect panel(112, 16, viewW() - 128, viewH() - 32);
        QPainterPath clip;
        clip.addRoundedRect(panel, 28, 28);
        p.save();
        p.setClipPath(clip);
        if (!m_photo.isNull()) {
            QRectF target(QPointF(), QSizeF(m_photo.size()).scaled(panel.size(), Qt::KeepAspectRatioByExpanding));
            target.moveCenter(QRectF(panel).center());
            p.drawPixmap(target, m_photo, m_photo.rect());
            p.fillRect(panel, Monet::tint(QColor(20, 18, 24, 140)));  // keeps the text readable
        }
        // Draw the selected illustration inside the clipped panel, beneath the Material controls.
        if (m_catPainter) {
            p.save();
            p.setOpacity(0.46);
            m_catPainter->paint(&p, panel);
            p.restore();
        }
        const auto at = [&panel](double x, double y) { return QPointF(panel.x() + panel.width() * x, panel.y() + panel.height() * y); };
        const double t = m_time;
        blob(p, at(0.92, 0.12) + QPointF(30 * qSin(t * 0.5), 20 * qCos(t * 0.4)), 120, 8, Monet::tint(QColor(208, 188, 255, 30)), t, 0.25);
        blob(p, at(0.62, 0.62) + QPointF(45 * qCos(t * 0.3), 30 * qSin(t * 0.45)), 90, 4, Monet::tint(QColor(239, 184, 200, 28)), t, -0.35);
        blob(p, at(0.10, 0.85) + QPointF(25 * qSin(t * 0.6), 25 * qSin(t * 0.35)), 110, 9, Monet::tint(QColor(79, 55, 139, 90)), t, 0.3);
        blob(p, at(0.38, 0.28) + QPointF(35 * qCos(t * 0.45), 22 * qCos(t * 0.6)), 56, 5, Monet::tint(QColor(255, 255, 255, 14)), t, -0.5);
        blob(p, at(0.84, 0.70) + QPointF(28 * qSin(t * 0.35), 35 * qCos(t * 0.5)), 64, 10, Monet::tint(QColor(208, 188, 255, 24)), t, 0.45);
        p.restore();
    }
    const auto glow = [this](int id) { return m_glow.value(id); };

    box(p, { 24, 24, 64, 56 }, qRound(18 + 10 * glow(Add)), kContainer);
    if (m_keyboardFocus == Add) focusOutline(p, { 24, 24, 64, 56 }, 18);
    p.save();
    p.translate(56, 52);
    p.rotate(90 * glow(Add));
    box(p, { -11, -2, 22, 4 }, 2, kText);
    box(p, { -2, -11, 4, 22 }, 2, kText);
    p.restore();
    const QStringList navLabels = navigationLabels();
    const QStringList chips = chipLabels();
    for (int i = 0; i < kNavCount; ++i) {
        const QRect r = navRect(i);
        // Restore the rotating, morphing expressive forms on the navigation rail.
        const double lift = glow(Nav + i);
        const QPointF c(r.x() + 48.0, r.y() + 22.0 - 4 * lift);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, qRound(110 * lift)));
        p.drawEllipse(c + QPointF(0, 7 * lift + 2), 20, 19);
        const int lobes[] = { 9, 4, 8, 5, 10, 6 };
        const bool current = i == 0;
        const double h = glow(Nav + i);
        const QColor navPalette[] = { QColor("#d0bcff"), QColor("#b4befe"), QColor("#efb8c8"), QColor("#f2c98a"), QColor("#9ecaff"), QColor("#a8dab5") };
        const QColor navTint = Monet::tint(navPalette[i % 6]);
        QColor base = navTint;
        base.setAlpha(current ? 255 : 58);
        QColor target = navTint;
        target.setAlpha(current ? 255 : 108);
        const QColor navColor = QColor::fromRgbF(
            base.redF() + (target.redF() - base.redF()) * h,
            base.greenF() + (target.greenF() - base.greenF()) * h,
            base.blueF() + (target.blueF() - base.blueF()) * h,
            base.alphaF() + (target.alphaF() - base.alphaF()) * h);
        blob(p, c, 21 + 3 * h, lobes[i], navColor, m_time,
             (i % 2 ? -1.0 : 1.0) * (current ? 1.05 : 0.55 + 0.75 * h));
        p.save();
        p.translate(c);
        p.scale(1 + 0.07 * h, 1 + 0.07 * h);
        icon(p, i, { 0, 0 }, current ? kOnPrimary : navTint);
        p.restore();
        text(p, QRectF(static_cast<qreal>(r.x()), static_cast<qreal>(r.y() + 46), static_cast<qreal>(r.width()), 20.0), navLabels[i], 13, kText, Qt::AlignCenter, i == 0);
        if (m_keyboardFocus == Nav + i) focusOutline(p, r, 18);
    }

    text(p, { 148, 42, 250, 48 }, homeText("Your instances", "Tus instancias"), 34, kText, Qt::AlignLeft | Qt::AlignVCenter, true);
    // bubble with floating shapes behind the filters
    {
        const QRect row = chipRect(0).united(chipRect(kChipCount - 1)).adjusted(-22, -6, 22, 6);
        const QPointF o = row.topLeft();
        QPainterPath bubble;
        bubble.addRoundedRect(row, 24, 24);
        p.fillPath(bubble, Monet::tint(QColor("#36343b")));
        p.save();
        p.setClipPath(bubble);
        blob(p, o + QPointF(14 + 8 * qSin(m_time * 0.7), 10 + 6 * qCos(m_time * 0.9)), 24, 9, Monet::tint(QColor(208, 188, 255, 120)), m_time, 0.7);
        blob(p, o + QPointF(row.width() * 0.5 + 40 * qSin(m_time * 0.4), 44 + 4 * qSin(m_time)), 22, 4, Monet::tint(QColor(239, 184, 200, 110)), m_time, -0.9);
        blob(p, o + QPointF(row.width() - 16 + 8 * qCos(m_time * 0.6), 34 + 8 * qSin(m_time * 0.8)), 28, 8, Monet::tint(QColor(255, 255, 255, 60)), m_time, 0.5);
        p.restore();
    }
    // The selected filter slides between chips while its silhouette smoothly
    // changes from a soft capsule into a slightly squarer expressive shape.
    const int left = qBound(0, int(qFloor(m_filterPosition)), kChipCount - 1);
    const int right = qMin(left + 1, kChipCount - 1);
    const double blend = m_filterPosition - left;
    const QRectF startRect = chipRect(left);
    const QRectF endRect = chipRect(right);
    QRectF selectedRect(startRect.x() + (endRect.x() - startRect.x()) * blend,
                        startRect.y() + (endRect.y() - startRect.y()) * blend,
                        startRect.width() + (endRect.width() - startRect.width()) * blend,
                        startRect.height() + (endRect.height() - startRect.height()) * blend);
    selectedRect.adjust(-m_filterBounce * 2.0, -m_filterBounce * 1.5,
                         m_filterBounce * 2.0, m_filterBounce * 1.5);
    const double morph = qAbs(m_filterPosition - qRound(m_filterPosition));
    const double radius = 18.0 - 6.0 * (1.0 - qAbs(0.5 - morph) * 2.0);
    QPainterPath activeChip;
    activeChip.addRoundedRect(selectedRect, radius, radius);
    p.fillPath(activeChip, kPrimary);
    for (int i = 0; i < kChipCount; ++i) {
        const double distance = qAbs(m_filterPosition - i);
        const double selected = qBound(0.0, 1.0 - distance, 1.0);
        const QColor labelColor = QColor::fromRgbF(
            kMuted.redF() + (kOnPrimary.redF() - kMuted.redF()) * selected,
            kMuted.greenF() + (kOnPrimary.greenF() - kMuted.greenF()) * selected,
            kMuted.blueF() + (kOnPrimary.blueF() - kMuted.blueF()) * selected);
        text(p, chipRect(i), chips[i], qRound(14 + 1.5 * selected), labelColor);
        if (m_keyboardFocus == Chip + i) focusOutline(p, chipRect(i), 14);
    }

    const QColor colors[] = { kPrimary, Monet::tint(QColor("#efb8c8")), Monet::tint(QColor("#a8dab5")), Monet::tint(QColor("#f2c98a")), Monet::tint(QColor("#9ecaff")) };
    const int shapes[] = { 9, 4, 8, 5, 10 };
    const auto items = visibleItems();
    p.save();
    p.setClipRect(gridRect());
    for (int i = 0; i < items.size(); ++i) {
        const QRect r = cardRect(i);
        if (!r.intersects(gridRect()))
            continue;
        const auto& index = items[i];
        const bool selected = index == m_selection->currentIndex();
        const double g = glow(Card + i);
        p.save();
        p.setOpacity(m_enter);
        p.translate(0, (1 - m_enter) * 24 - 5 * g);
        p.translate(r.topLeft());
        p.scale(kCardZoom, kCardZoom);
        const QRect d(0, 0, 218, 194);
        box(p, d, selected ? 44 : qRound(24 + 12 * g), selected ? kContainer : kCard);
        if (m_keyboardFocus == Card + i) focusOutline(p, d, 24);
        // same floating shapes as the play button, clipped to the card
        QPainterPath clip;
        clip.addRoundedRect(d, selected ? 44 : 24, selected ? 44 : 24);
        p.save();
        p.setClipPath(clip, Qt::IntersectClip);
        const double t = m_time * (1 + g) + i * 1.7;
        const QPointF o = d.topLeft();
        blob(p, o + QPointF(188 + 10 * qSin(t * 0.8), 34 + 8 * qCos(t * 0.6)), 36, 8, QColor(255, 255, 255, selected ? 45 : 18), m_time, 0.6);
        blob(p, o + QPointF(198 + 8 * qCos(t * 0.5), 194 + 5 * qSin(t)), 26, 4, Monet::tint(QColor(239, 184, 200, selected ? 90 : 45)), m_time, -0.9);
        blob(p, o + QPointF(20 + 7 * qSin(t * 0.7), 24 + 7 * qSin(t * 0.9)), 24, 5, Monet::tint(QColor(208, 188, 255, selected ? 70 : 35)), m_time, 0.8);
        p.restore();
        const QPoint center(d.center().x(), d.y() + 74);
        blob(p, center, 48 + 5 * g, shapes[i % 5], colors[i % 5], m_time, selected ? 0.7 : 0.25);
        index.data(Qt::DecorationRole).value<QIcon>().paint(&p, QRect(center - QPoint(27, 27), QSize(54, 54)));
        text(p, QRectF(static_cast<qreal>(d.x() + 12), static_cast<qreal>(d.y() + 136), static_cast<qreal>(d.width() - 24), 26.0), index.data().toString(), 20, kText, Qt::AlignCenter, true);
        text(p, QRectF(static_cast<qreal>(d.x() + 12), static_cast<qreal>(d.y() + 164), static_cast<qreal>(d.width() - 24), 20.0), m_cache.value(index), 15, kMuted);
        if (runState(index) != 0) {
            // green dot on the cards of running instances
            p.setPen(QPen(kCard, 3));
            p.setBrush(QColor("#7ddc8a"));
            p.drawEllipse(QPointF(d.x() + 24.0, d.y() + 24.0), 10, 10);
        }
        if (selected || m_hoverCard == i) {
            const QRect menu = QRect(d.right() - 46, 10, 36, 36);
            box(p, menu, 18, m_hover == CardMenu ? kTonal : kContainer);
            p.translate(menu.center());
            p.rotate(90);
            icon(p, 5, { 0, 0 }, kText);
        }
        p.restore();
    }
    p.restore();
    if (items.isEmpty())
        text(p, gridRect(), homeText("No instances yet. Press + to create one.", "Aún no hay instancias. Pulsa + para crear una."), 16, kMuted);

    const QRect a = accountRect();
    box(p, a, 36, kCard);
    if (m_keyboardFocus == Account) focusOutline(p, a, 36);
    blob(p, { a.x() + 40.0, a.y() + 36.0 }, 24 + 3 * glow(Account), 9, kPrimary, m_time, 0.4);
    const QRect avatar(a.x() + 20, a.y() + 16, 40, 40);
    if (m_face.isNull()) {
        // no skin yet: fall back to the initial
        text(p, avatar, m_player.left(1).toUpper(), 20, kOnPrimary, Qt::AlignCenter, true);
    } else {
        p.save();
        QPainterPath clip;
        clip.addRoundedRect(avatar, 10, 10);
        p.setClipPath(clip);
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);  // keep skin pixels sharp
        p.drawPixmap(avatar, m_face);
        p.restore();
    }
    text(p, QRectF(static_cast<qreal>(a.x() + 78), static_cast<qreal>(a.y() + 14), 146.0, 24.0), m_player.isEmpty() ? homeText("No account", "Sin cuenta") : m_player, 18, kText,
         Qt::AlignLeft | Qt::AlignVCenter, true);
    text(p, QRectF(static_cast<qreal>(a.x() + 78), static_cast<qreal>(a.y() + 40), 146.0, 20.0), m_player.isEmpty() ? homeText("Click to sign in", "Pulsa para iniciar sesión") : homeText("Player", "Jugador"), 13, kMuted,
         Qt::AlignLeft | Qt::AlignVCenter);

    const QRect d = downloadRect();
    box(p, d, 36, kCard);
    text(p, QRectF(static_cast<qreal>(d.x() + 78), static_cast<qreal>(d.y() + 12), static_cast<qreal>(d.width() - 100), 24.0), m_status.isEmpty() ? homeText("No active downloads", "No hay descargas activas") : m_status, 15, kText,
         Qt::AlignLeft | Qt::AlignVCenter);

    // drawn on a 250x88 design and shrunk to playRect()
    p.save();
    p.translate(playRect().topLeft());
    p.scale(playRect().width() / 250.0, playRect().width() / 250.0);
    const QRect play(0, 0, 250, 88);
    const int state = runState(m_selection->currentIndex());
    const bool ready = m_selection->currentIndex().isValid() && state == 0;
    const double g = ready ? glow(Play) : 0;
    const double zoom = 1 + 0.03 * g - 0.06 * m_press;
    p.translate(play.center());
    p.scale(zoom, zoom);
    p.translate(-play.center());

    // the bubble stays put, the shapes float inside it
    QPainterPath bubble;
    bubble.addRoundedRect(play, 30, 30);
    p.fillPath(bubble, ready ? kPrimary : (state ? kContainer : kCard));
    if (m_keyboardFocus == Play) focusOutline(p, play, 30);
    if (ready) {
        p.save();
        p.setClipPath(bubble);
        const double t = m_time * (1 + g);
        const QPointF o = play.topLeft();
        blob(p, o + QPointF(215 + 14 * qSin(t * 0.8), 20 + 10 * qCos(t * 0.6)), 46, 8, Monet::tint(QColor(255, 255, 255, 95)), m_time, 0.6);
        blob(p, o + QPointF(170 + 18 * qCos(t * 0.5), 86 + 6 * qSin(t)), 30, 4, Monet::tint(QColor(239, 184, 200, 190)), m_time, -0.9);
        blob(p, o + QPointF(22 + 8 * qSin(t * 0.7), 14 + 8 * qSin(t * 0.9)), 26, 5, Monet::tint(QColor(79, 55, 139, 60)), m_time, 0.8);
        p.restore();
    }
    const QPointF badge(play.x() + 58, play.y() + 44);
    if (state != 0) {
        blob(p, badge, 31, 9, kPrimary, m_time, state == 1 ? 1.8 : 0.4);
        p.setPen(Qt::NoPen);
        p.setBrush(kOnPrimary);
        // three bouncing bars while the game is up
        for (int i = 0; i < 3; ++i) {
            const double h = 8 + 7 * qAbs(qSin(m_time * 3 + i * 1.1));
            p.drawRoundedRect(QRectF(badge.x() - 11 + i * 8, badge.y() - h / 2, 5, h), 2.5, 2.5);
        }
        const QString label = state == 1 ? homeText("Starting…", "Iniciando…") : homeText("Running", "En Ejecución");
        text(p, play.adjusted(94, 0, -8, 0), label, 23, kText, Qt::AlignCenter, true);
        p.restore();
    } else {
    blob(p, badge, 31 + 3 * g, 9, ready ? kOnPrimary : kTonal, m_time, ready ? 0.9 : 0);
    p.setPen(Qt::NoPen);
    p.setBrush(ready ? kPrimary : kMuted);
    p.drawPolygon(QPolygonF({ badge + QPointF(-7, -11), badge + QPointF(-7, 11), badge + QPointF(12, 0) }));
    text(p, play.adjusted(90, 0, -10, 0), homeText("Play", "Jugar"), 30, ready ? kOnPrimary : kMuted, Qt::AlignCenter, true);
    p.restore();
    }

    // Keep the overlay clipped to the main surface and paint it above controls.
    if (m_snowEnabled && !m_snowflakes.isEmpty()) {
        p.save();
        QPainterPath snowClip;
        snowClip.addRoundedRect(QRectF(112, 16, viewW() - 128, viewH() - 32), 28, 28);
        p.setClipPath(snowClip);
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::white);
        for (const auto& flake : m_snowflakes) {
            p.setOpacity(flake.opacity);
            p.drawEllipse(flake.position, flake.radius, flake.radius);
        }
        p.restore();
    }
}

void HomeView::mouseMoveEvent(QMouseEvent* event)
{
    const QPoint pos = (event->position() / m_scale).toPoint();
    m_hoverCard = cardAt(pos);
    m_hover = hitTest(pos);
    setCursor(m_hover >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

void HomeView::leaveEvent(QEvent*)
{
    m_hover = m_pressed = -1;
    m_hoverCard = -1;
}

void HomeView::mousePressEvent(QMouseEvent* event)
{
    setFocus();
    const QPoint pos = (event->position() / m_scale).toPoint();
    const QPoint global = event->globalPosition().toPoint();
    const int card = cardAt(pos);
    const int hit = hitTest(pos);
    if (card >= 0) {
        m_selection->setCurrentIndex(visibleItems()[card], QItemSelectionModel::ClearAndSelect);
        if (event->button() == Qt::RightButton || hit == CardMenu)
            emit menuRequested(global);
        return;
    }
    if (event->button() == Qt::LeftButton)
        m_pressed = hit;
}

// Buttons act on release, so the press animation is visible and dragging away cancels
void HomeView::mouseReleaseEvent(QMouseEvent* event)
{
    const int hit = m_pressed;
    m_pressed = -1;
    if (event->button() != Qt::LeftButton || hit < 0 || hitTest((event->position() / m_scale).toPoint()) != hit)
        return;
    const QPoint global = event->globalPosition().toPoint();
    if (hit == Add)
        emit addRequested();
    else if (hit == Play && m_selection->currentIndex().isValid() && runState(m_selection->currentIndex()) == 0)
        emit playRequested();
    else if (hit == Account)
        emit navRequested(2, global);
    else if (hit > Nav && hit < Nav + kNavCount)
        emit navRequested(hit - Nav, global);
    else if (hit >= Chip && hit < Chip + kChipCount) {
        m_filter = hit - Chip;
        m_filterBounce = 3.0;
        m_scroll = m_scrollTarget = 0;
        update();
    }
}

void HomeView::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && cardAt((event->position() / m_scale).toPoint()) >= 0)
        emit playRequested();
}

void HomeView::wheelEvent(QWheelEvent* event)
{
    const int count = visibleItems().size();
    const int bottom = count ? cardRect(count - 1).bottom() + m_scroll : 0;
    m_scrollTarget = qBound(0, m_scrollTarget - event->angleDelta().y() / 2, qMax(0, bottom - gridRect().bottom()));
}

bool HomeView::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == window()) {
        if (event->type() == QEvent::WindowDeactivate) {
            if (m_frameTimer) m_frameTimer->stop();
            if (m_pollTimer) m_pollTimer->stop();
            if (m_catPainter) m_catPainter->setRunning(false);
            syncSnowTimer();
        } else if (event->type() == QEvent::WindowActivate && isVisible()) {
            if (m_frameTimer) m_frameTimer->start(30);
            if (m_pollTimer) m_pollTimer->start();
            if (m_catPainter) m_catPainter->setRunning(true);
            syncSnowTimer();
        }
    }
    return QWidget::eventFilter(watched, event);
}

bool HomeView::event(QEvent* event)
{
    const QEvent::Type type = event->type();
    const bool result = QWidget::event(event);
    if (m_frameTimer) {
        if (type == QEvent::Hide || type == QEvent::WindowDeactivate) {
            m_frameTimer->stop();
            if (m_pollTimer)
                m_pollTimer->stop();
            if (m_catPainter) m_catPainter->setRunning(false);
            syncSnowTimer();
        } else if (type == QEvent::Show || type == QEvent::WindowActivate) {
            if (isVisible() && window()->isActiveWindow()) {
                m_frameTimer->start(30);
                if (m_pollTimer)
                    m_pollTimer->start();
            }
            if (m_catPainter)
                m_catPainter->setRunning(isVisible() && window() && window()->isActiveWindow());
            syncSnowTimer();
        }
    }
    return result;
}

void HomeView::keyPressEvent(QKeyEvent* event)
{
    const auto items = visibleItems();
    if (event->key() == Qt::Key_Tab || event->key() == Qt::Key_Backtab) {
        QList<int> targets{ Add };
        for (int i = 1; i < kNavCount; ++i)
            targets << Nav + i;
        for (int i = 0; i < kChipCount; ++i)
            targets << Chip + i;
        targets << Account;
        for (int i = 0; i < items.size(); ++i)
            targets << Card + i;
        targets << Play;
        int current = targets.indexOf(m_keyboardFocus);
        const int step = event->key() == Qt::Key_Backtab ? -1 : 1;
        current = (current + step + targets.size()) % targets.size();
        m_keyboardFocus = targets[current];
        if (m_keyboardFocus >= Card && m_keyboardFocus < Card + items.size())
            m_selection->setCurrentIndex(items[m_keyboardFocus - Card], QItemSelectionModel::ClearAndSelect);
        update();
        event->accept();
        return;
    }

    if (m_keyboardFocus >= Card && m_keyboardFocus < Card + items.size()
        && (event->key() == Qt::Key_Left || event->key() == Qt::Key_Right
            || event->key() == Qt::Key_Up || event->key() == Qt::Key_Down)) {
        const int current = m_keyboardFocus - Card;
        const int columns = qMax(1, (gridRect().width() + kGap) / (kW + kGap));
        int next = current;
        if (event->key() == Qt::Key_Left) next = qMax(0, current - 1);
        if (event->key() == Qt::Key_Right) next = qMin(items.size() - 1, current + 1);
        if (event->key() == Qt::Key_Up) next = qMax(0, current - columns);
        if (event->key() == Qt::Key_Down) next = qMin(items.size() - 1, current + columns);
        m_keyboardFocus = Card + next;
        m_selection->setCurrentIndex(items[next], QItemSelectionModel::ClearAndSelect);
        update();
        event->accept();
        return;
    }

    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Space) {
        const int hit = m_keyboardFocus;
        if (hit == Add) emit addRequested();
        else if (hit == Account) emit navRequested(2, mapToGlobal(accountRect().center()));
        else if (hit == Play && m_selection->currentIndex().isValid() && runState(m_selection->currentIndex()) == 0) emit playRequested();
        else if (hit > Nav && hit < Nav + kNavCount)
            emit navRequested(hit - Nav, mapToGlobal(navRect(hit - Nav).center()));
        else if (hit >= Chip && hit < Chip + kChipCount) {
            m_filter = hit - Chip;
            m_filterBounce = 3.0;
            m_scroll = m_scrollTarget = 0;
            update();
        } else if (hit >= Card && hit < Card + items.size()) {
            m_selection->setCurrentIndex(items[hit - Card], QItemSelectionModel::ClearAndSelect);
            emit playRequested();
        } else if (m_selection->currentIndex().isValid()) {
            emit playRequested();
        }
        event->accept();
        return;
    }

    if (event->key() == Qt::Key_Escape) {
        m_keyboardFocus = -1;
        update();
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}
