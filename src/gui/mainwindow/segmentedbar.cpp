/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "segmentedbar.h"
#include "mainwindowmetrics.h"

#include <QHelpEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>

namespace OCC
{

namespace Metrics = MainWindowMetrics;

SegmentedBar::SegmentedBar(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void SegmentedBar::setSegments(const QList<Segment> &segments, double total)
{
    _segments = segments;
    _total = total;
    update();
}

QList<QRectF> SegmentedBar::layout(const QList<Segment> &segments, double total, double width, double height)
{
    QList<QRectF> rects;
    auto x = 0.0;
    for (const auto &segment : segments) {
        if (total <= 0 || segment.value <= 0 || x >= width) {
            rects.append(QRectF(x, 0, 0, height));
            continue;
        }
        const auto share = std::max(segment.value / total * width, double(Metrics::barGap));
        const auto w = std::min(share, width - x);
        rects.append(QRectF(x, 0, w, height));
        x += w + Metrics::barGap;
    }
    return rects;
}

QSize SegmentedBar::sizeHint() const
{
    return {200, Metrics::barHeight};
}

QSize SegmentedBar::minimumSizeHint() const
{
    return {Metrics::barGap * 4, Metrics::barHeight};
}

void SegmentedBar::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto radius = Metrics::barHeight / 2.0;

    QPainterPath track;
    track.addRoundedRect(QRectF(rect()), radius, radius);
    painter.setClipPath(track);
    painter.fillRect(rect(), Metrics::colorFree);

    const auto rects = layout(_segments, _total, width(), height());
    for (auto i = 0; i < rects.size(); ++i) {
        if (rects.at(i).width() > 0) {
            painter.fillRect(rects.at(i), _segments.at(i).color);
        }
    }
}

bool SegmentedBar::event(QEvent *event)
{
    if (const auto *help = dynamic_cast<QHelpEvent *>(event); help && event->type() == QEvent::ToolTip) {
        const auto rects = layout(_segments, _total, width(), height());
        for (auto i = 0; i < rects.size(); ++i) {
            if (rects.at(i).width() > 0 && help->pos().x() >= rects.at(i).left() && help->pos().x() <= rects.at(i).right()) {
                QToolTip::showText(help->globalPos(), _segments.at(i).toolTip, this);
                return true;
            }
        }
        QToolTip::hideText();
        event->ignore();
        return true;
    }
    return QWidget::event(event);
}

} // namespace OCC
