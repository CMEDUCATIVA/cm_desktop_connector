/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QColor>
#include <QList>
#include <QWidget>

namespace OCC
{

/**
 * @brief The thin bar of the statistics column (UI-87): coloured segments over a light track.
 *
 * Each segment takes the share @c value / @c total of the width; what remains is the track (free space). Segments are
 * separated by a small gap so that neighbours of similar colour stay apart. A segment that is not empty is at least
 * one gap wide, so a tiny share (163 MB on a 477 GB disk) is still visible.
 */
class SegmentedBar : public QWidget
{
    Q_OBJECT

public:
    struct Segment {
        double value = 0;
        QColor color;
        QString toolTip;
    };

    explicit SegmentedBar(QWidget *parent = nullptr);

    void setSegments(const QList<Segment> &segments, double total);

    /** Where each segment is drawn in a bar of @p width pixels; empty segments get a zero width. */
    [[nodiscard]] static QList<QRectF> layout(const QList<Segment> &segments, double total, double width, double height);

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    bool event(QEvent *event) override;

private:
    QList<Segment> _segments;
    double _total = 0;
};

} // namespace OCC
