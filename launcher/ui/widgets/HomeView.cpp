// SPDX-License-Identifier: GPL-3.0-only
#include "HomeView.h"
#include "LoadingIndicator.h"
#include "WavyProgressBar.h"

#include <QApplication>
#include <QLabel>
#include <QTimer>

#include <QIcon>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace {
const QColor kBg("#141218"), kPanel("#1d1b20"), kCard("#2b2930"), kTonal("#4a4458"), kContainer("#4f378b"), kPrimary("#d0bcff"),
    kOnPrimary("#381e72"), kText("#e6e0e9"), kMuted("#cac4d0");
const QStringList kChips{ "Todas", "Fabric", "Forge", "Vanilla" };
const QStringList kNav{ "Inicio", "Mods", "Cuentas", "Noticias", "Ajustes", "Más" };
constexpr int kW = 254, kH = 224, kGap = 20;

void blob(QPainter& p, QPointF c, double radius, int lobes, const QColor& color)
{
    QPolygonF poly;
    for (int i = 0; i < 120; ++i) {
        const double a = 2 * M_PI * i / 120;
        const double r = radius * (1 + 0.12 * qCos(lobes * a)) / 1.12;
        poly << c + QPointF(r * qCos(a), r * qSin(a));
    }
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPolygon(poly);
}

void box(QPainter& p, const QRect& r, int radius, const QColor& color)
{
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawRoundedRect(r, radius, radius);
}

void text(QPainter& p, const QRect& r, const QString& s, int px, const QColor& color, int flags = Qt::AlignCenter, bool bold = false)
{
    QFont f = p.font();
    f.setPixelSize(px);
    f.setBold(bold);
    p.setFont(f);
    p.setPen(color);
    p.drawText(r, flags, p.fontMetrics().elidedText(s, Qt::ElideRight, r.width()));
}
}  // namespace

HomeView::HomeView(QItemSelectionModel* selection, std::function<QString(const QModelIndex&)> subtitle, QWidget* parent)
    : QWidget(parent), m_selection(selection), m_subtitle(std::move(subtitle)), m_search(new QLineEdit(this))
    , m_indicator(new LoadingIndicator(this))
    , m_bar(new WavyProgressBar(this))
{
    setMinimumSize(940, 520);
    m_indicator->hide();
    m_bar->setTextVisible(false);
    m_bar->setValue(0);
    auto* poll = new QTimer(this);
    connect(poll, &QTimer::timeout, this, &HomeView::pollDownload);
    poll->start(150);
    setFocusPolicy(Qt::StrongFocus);
    m_search->setPlaceholderText(tr("Buscar instancias…"));
    m_search->setStyleSheet("background:#36343b;color:#e6e0e9;border:none;border-radius:24px;padding:0 24px;");
    connect(m_search, &QLineEdit::textChanged, this, [this] {
        m_scroll = 0;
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

void HomeView::setPlayerName(const QString& name)
{
    m_player = name;
    update();
}

// Mirrors whatever progress dialog is open into the bottom bar
void HomeView::pollDownload()
{
    QWidget* dialog = nullptr;
    for (auto* widget : QApplication::topLevelWidgets())
        if (widget->isVisible() && widget->inherits("ProgressDialog"))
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
        if (m_filter && !sub.startsWith(kChips[m_filter]))
            continue;
        if (index.data().toString().contains(m_search->text(), Qt::CaseInsensitive))
            out << index;
    }
    return out;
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
    m_search->setGeometry(qMax(670, width() - 410), 42, qMin(360, width() - 700), 48);
    const QRect d = downloadRect();
    m_indicator->setGeometry(d.x() + 16, d.y() + 12, 48, 48);
    m_bar->setGeometry(d.x() + 78, d.y() + 42, d.width() - 100, 18);
    m_scroll = 0;
}

void HomeView::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    p.fillRect(rect(), kBg);
    box(p, { 112, 16, width() - 128, height() - 32 }, 28, kPanel);

    box(p, { 24, 24, 64, 56 }, 18, kContainer);
    text(p, { 24, 20, 64, 56 }, "+", 34, kText);
    const int lobes[] = { 4, 9, 8, 5, 10, 3 };
    for (int i = 0; i < kNav.size(); ++i) {
        const QRect r = navRect(i);
        if (i == 0)
            box(p, { r.x() + 16, r.y() + 4, 64, 36 }, 18, kTonal);
        blob(p, { r.x() + 48.0, r.y() + 22.0 }, 11, lobes[i], i == 0 ? kText : kMuted);
        text(p, { r.x(), r.y() + 46, r.width(), 20 }, kNav[i], 13, kText, Qt::AlignCenter, i == 0);
    }

    text(p, { 148, 42, 250, 48 }, tr("Tus instancias"), 34, kText, Qt::AlignLeft | Qt::AlignVCenter, true);
    for (int i = 0; i < kChips.size(); ++i) {
        const bool on = i == m_filter;
        box(p, chipRect(i), on ? 12 : 18, on ? kPrimary : kCard);
        text(p, chipRect(i), kChips[i], 14, on ? kOnPrimary : kMuted);
    }

    const QColor colors[] = { kPrimary, QColor("#efb8c8"), QColor("#a8dab5"), QColor("#f2c98a"), QColor("#9ecaff") };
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
        box(p, r, selected ? 44 : 24, selected ? kContainer : kCard);
        const QPoint center(r.center().x(), r.y() + 88);
        blob(p, center, 58, shapes[i % 5], colors[i % 5]);
        index.data(Qt::DecorationRole).value<QIcon>().paint(&p, QRect(center - QPoint(32, 32), QSize(64, 64)));
        text(p, { r.x() + 12, r.y() + 162, r.width() - 24, 26 }, index.data().toString(), 19, kText, Qt::AlignCenter, true);
        text(p, { r.x() + 12, r.y() + 192, r.width() - 24, 20 }, m_cache.value(index), 13, kMuted);
    }
    p.restore();
    if (items.isEmpty())
        text(p, gridRect(), tr("No hay instancias. Pulsa + para crear una."), 16, kMuted);

    const QRect a = accountRect();
    box(p, a, 36, kCard);
    blob(p, { a.x() + 40.0, a.y() + 36.0 }, 24, 9, kPrimary);
    text(p, { a.x() + 16, a.y() + 12, 48, 48 }, m_player.left(1).toUpper(), 20, kOnPrimary, Qt::AlignCenter, true);
    text(p, { a.x() + 78, a.y() + 14, 146, 24 }, m_player.isEmpty() ? tr("Sin cuenta") : m_player, 18, kText,
         Qt::AlignLeft | Qt::AlignVCenter, true);
    text(p, { a.x() + 78, a.y() + 40, 146, 20 }, m_player.isEmpty() ? tr("Toca para iniciar sesión") : tr("Jugador"), 13, kMuted,
         Qt::AlignLeft | Qt::AlignVCenter);

    const QRect d = downloadRect();
    box(p, d, 36, kCard);
    text(p, { d.x() + 78, d.y() + 12, d.width() - 100, 24 }, m_status.isEmpty() ? tr("Sin descargas activas") : m_status, 15, kText,
         Qt::AlignLeft | Qt::AlignVCenter);

    const QRect play = playRect();
    const bool ready = m_selection->currentIndex().isValid();
    box(p, play, 30, ready ? kPrimary : kCard);
    const QColor ink = ready ? kOnPrimary : kMuted;
    p.setPen(Qt::NoPen);
    p.setBrush(ink);
    p.drawPolygon(QPolygonF({ QPointF(play.x() + 50, play.y() + 26), QPointF(play.x() + 50, play.y() + 62),
                              QPointF(play.x() + 80, play.y() + 44) }));
    text(p, play.adjusted(70, 0, 0, 0), tr("Jugar"), 30, ink, Qt::AlignCenter, true);
}

void HomeView::mousePressEvent(QMouseEvent* event)
{
    setFocus();
    const QPoint pos = event->position().toPoint();
    const QPoint global = event->globalPosition().toPoint();
    const int card = cardAt(pos);
    if (card >= 0) {
        m_selection->setCurrentIndex(visibleItems()[card], QItemSelectionModel::ClearAndSelect);
        if (event->button() == Qt::RightButton)
            emit menuRequested(global);
        return;
    }
    if (event->button() != Qt::LeftButton)
        return;
    if (QRect(24, 24, 64, 56).contains(pos))
        emit addRequested();
    else if (playRect().contains(pos) && m_selection->currentIndex().isValid())
        emit playRequested();
    else if (accountRect().contains(pos))
        emit navRequested(2, global);
    for (int i = 1; i < kNav.size(); ++i)
        if (navRect(i).contains(pos))
            emit navRequested(i, global);
    for (int i = 0; i < kChips.size(); ++i)
        if (chipRect(i).contains(pos)) {
            m_filter = i;
            m_scroll = 0;
            update();
        }
}

void HomeView::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && cardAt(event->position().toPoint()) >= 0)
        emit playRequested();
}

void HomeView::wheelEvent(QWheelEvent* event)
{
    const int count = visibleItems().size();
    const int bottom = count ? cardRect(count - 1).bottom() + m_scroll : 0;
    m_scroll = qBound(0, m_scroll - event->angleDelta().y() / 2, qMax(0, bottom - gridRect().bottom()));
    update();
}

void HomeView::keyPressEvent(QKeyEvent* event)
{
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && m_selection->currentIndex().isValid())
        emit playRequested();
    else
        QWidget::keyPressEvent(event);
}
