/* Copyright 2013-2021 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include "ui/themes/Monet.h"
#include <QElapsedTimer>
#include <QEvent>
#include <QHash>
#include <QPainter>
#include <QTimer>
#include <QtMath>
#include <QListView>
#include <QScrollBar>
#include <QStyledItemDelegate>

class BasePage;
const int pageIconSize = 24;

class PageViewDelegate : public QStyledItemDelegate {
   public:
    PageViewDelegate(QObject* parent) : QStyledItemDelegate(parent) { m_clock.start(); }

    static bool expressive(const QPalette& palette) { return palette.color(QPalette::Highlight) == Monet::tint(QColor("#d0bcff")); }

    // Material 3 Expressive navigation item: pill background and a rotating shape behind the icon
    void paint(QPainter* p, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        if (!expressive(option.palette)) {
            QStyledItemDelegate::paint(p, option, index);
            return;
        }
        const bool selected = option.state & QStyle::State_Selected;
        const bool hover = option.state & QStyle::State_MouseOver;
        if (selected && m_row != index.row()) {
            m_row = index.row();
            m_since = m_clock.elapsed();
        }
        const double grow = selected ? 1.0 - qPow(1.0 - qMin(1.0, (m_clock.elapsed() - m_since) / 185.0), 3) : 1.0;

        p->save();
        p->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        p->setPen(Qt::NoPen);
        // the hovered item rises and casts a shadow
        double& lift = m_lift[index.row()];
        lift += ((hover ? 1.0 : 0.0) - lift) * 0.35;
        QRectF r = QRectF(option.rect).adjusted(4, 3, -4, -3);
        if (lift > 0.02) {
            p->setBrush(QColor(0, 0, 0, qRound(130 * lift)));
            p->drawRoundedRect(r.translated(0, 2 * lift), r.height() / 2, r.height() / 2);
            r.translate(0, -2 * lift);
        }
        if (selected || hover) {
            QRectF pill = r;
            pill.setWidth(r.width() * (0.4 + 0.6 * grow));
            p->setBrush(Monet::tint(QColor(selected ? "#4f378b" : "#36343b")));
            p->drawRoundedRect(pill, pill.height() / 2, pill.height() / 2);
        }

        const QPointF center(r.x() + 22, r.center().y());
        const int lobes[] = { 9, 4, 8, 5, 10 };
        const int n = lobes[index.row() % 5];
        const double spin = (selected || hover) ? m_clock.elapsed() / (selected ? 760.0 : 1500.0) : 0.0;
        QPolygonF shape;
        for (int i = 0; i < 80; ++i) {
            const double a = 2 * M_PI * i / 80;
            const double hoverPulse = hover ? 1.0 + 0.035 * qSin(m_clock.elapsed() / 190.0) : 1.0;
            const double radius = (selected ? 17.0 : 15.0) * hoverPulse * (1 + 0.12 * qCos(n * a)) / 1.12;
            shape << center + QPointF(radius * qCos(a + spin), radius * qSin(a + spin));
        }
        p->setBrush(Monet::tint(QColor(selected ? "#d0bcff" : "#4a4458")));
        p->drawPolygon(shape);

        QPixmap icon = index.data(Qt::DecorationRole).value<QIcon>().pixmap(QSize(36, 36));
        {
            QPainter tint(&icon);
            tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
            tint.fillRect(icon.rect(), Monet::tint(QColor(selected ? "#381e72" : "#e8def8")));
        }
        p->drawPixmap(QRectF(center - QPointF(9, 9), QSizeF(18, 18)), icon, icon.rect());

        QFont font = option.font;
        font.setBold(selected);
        p->setFont(font);
        p->setPen(Monet::tint(QColor("#e6e0e9")));
        p->drawText(r.adjusted(46, 0, -6, 0), Qt::AlignVCenter | Qt::AlignLeft, index.data().toString());
        p->restore();
    }

   private:
    mutable int m_row = -1;
    mutable QHash<int, double> m_lift;
    mutable qint64 m_since = 0;
    QElapsedTimer m_clock;

   public:
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        QSize size = QStyledItemDelegate::sizeHint(option, index);
        const bool m3 = expressive(option.palette);
        size.setHeight(qMax(size.height(), m3 ? 44 : 32));
        if (m3)
            size.setWidth(size.width() + 40);
        return size;
    }
};

class PageModel : public QAbstractListModel {
   public:
    PageModel(QObject* parent = 0) : QAbstractListModel(parent)
    {
        QPixmap empty(pageIconSize, pageIconSize);
        empty.fill(Qt::transparent);
        m_emptyIcon = QIcon(empty);
    }
    virtual ~PageModel() {}

    int rowCount(const QModelIndex& parent = QModelIndex()) const { return parent.isValid() ? 0 : m_pages.size(); }
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const
    {
        switch (role) {
            case Qt::DisplayRole:
                return m_pages.at(index.row())->displayName();
            case Qt::DecorationRole: {
                QIcon icon = m_pages.at(index.row())->icon();
                if (icon.isNull())
                    icon = m_emptyIcon;
                // HACK: fixes icon stretching on windows. TODO: report Qt bug for this
                return QIcon(icon.pixmap(QSize(48, 48)));
            }
        }
        return QVariant();
    }

    void setPages(const QList<BasePage*>& pages)
    {
        beginResetModel();
        m_pages = pages;
        endResetModel();
    }
    const QList<BasePage*>& pages() const { return m_pages; }

    BasePage* findPageEntryById(QString id)
    {
        for (auto page : m_pages) {
            if (page->id() == id)
                return page;
        }
        return nullptr;
    }

    QList<BasePage*> m_pages;
    QIcon m_emptyIcon;
};

class PageView : public QListView {
   public:
    PageView(QWidget* parent = 0) : QListView(parent)
    {
        setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Expanding);
        setItemDelegate(new PageViewDelegate(this));
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        viewport()->setAttribute(Qt::WA_Hover);
        auto* frame = new QTimer(this);
        QObject::connect(frame, &QTimer::timeout, this, [this] {
            if (isVisible() && window()->isActiveWindow() && PageViewDelegate::expressive(palette()))
                viewport()->update();
        });
        frame->start(30);
    }

    QSize sizeHint() const override
    {
        int width = sizeHintForColumn(0) + frameWidth() * 2 + 5;
        if (verticalScrollBar()->isVisible())
            width += verticalScrollBar()->width();
        return QSize(width, 100);
    }

    bool eventFilter(QObject* obj, QEvent* event) override
    {
        if (obj == verticalScrollBar() && (event->type() == QEvent::Show || event->type() == QEvent::Hide))
            updateGeometry();
        return QListView::eventFilter(obj, event);
    }
};
