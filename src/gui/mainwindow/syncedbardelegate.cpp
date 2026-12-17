/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "syncedbardelegate.h"
#include "mainwindowmetrics.h"
#include "projectsmodel.h"

#include <algorithm>

#include <QApplication>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QTime>

namespace OCC
{

namespace Metrics = MainWindowMetrics;

void SyncedBarDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    // The row background (selection, hover, alternate colour), without the text.
    auto background = option;
    initStyleOption(&background, index);
    background.text.clear();
    const auto *style = background.widget ? background.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &background, painter, background.widget);

    const auto state = index.data(ProjectsModel::StateRole).value<ProjectsModel::State>();
    // Banner: border, background, fill (as far as the fraction goes) and text over the fill and over the rest.
    auto border = Metrics::colorBarBorder;
    QColor track = Qt::white;
    auto fill = track;
    auto fraction = 0.0;
    auto text = Metrics::colorText;
    auto dashed = false;
    switch (state) {
    case ProjectsModel::State::NotSynced:
        break;
    case ProjectsModel::State::AddedOnSave:
        border = text = fill = Metrics::colorSync;
        dashed = true;
        break;
    case ProjectsModel::State::RemovedOnSave:
        border = text = fill = Metrics::colorMuted;
        dashed = true;
        break;
    case ProjectsModel::State::Removing:
        border = fill = Metrics::colorMuted;
        fraction = std::clamp(index.data(ProjectsModel::ProgressRole).toDouble() / Metrics::percentFull, 0.0, 1.0);
        break;
    case ProjectsModel::State::Ok:
        border = fill = Metrics::colorOk;
        fraction = 1.0;
        break;
    case ProjectsModel::State::Checking:
        // Grey: what the last sync left is being checked, nothing is transferred yet.
        border = fill = Metrics::colorMuted;
        fraction = std::clamp(index.data(ProjectsModel::ProgressRole).toDouble() / Metrics::percentFull, 0.0, 1.0);
        break;
    case ProjectsModel::State::Syncing:
        border = fill = Metrics::colorSync;
        fraction = std::clamp(index.data(ProjectsModel::ProgressRole).toDouble() / Metrics::percentFull, 0.0, 1.0);
        break;
    case ProjectsModel::State::Paused:
        border = fill = Metrics::colorBarPaused;
        fraction = 1.0;
        break;
    case ProjectsModel::State::NotAllSynced:
        border = fill = Metrics::colorBarPaused;
        fraction = 1.0;
        break;
    case ProjectsModel::State::Error:
        border = fill = Metrics::colorError;
        fraction = 1.0;
        break;
    }

    const auto margin = (option.rect.height() - Metrics::syncedBarHeight) / 2;
    const QRectF bar = QRectF(option.rect.adjusted(Metrics::panelSpacing, margin, -Metrics::panelSpacing, -margin)).adjusted(0.5, 0.5, -0.5, -0.5);
    QPainterPath shape;
    shape.addRoundedRect(bar, Metrics::syncedBarRadius, Metrics::syncedBarRadius);
    auto filled = QRectF(bar.left(), bar.top(), bar.width() * fraction, bar.height());
    if (index.data(ProjectsModel::BusyRole).toBool()) {
        // No percentage yet: a stripe crosses the banner (the list repaints it while something is under way).
        const auto period = Metrics::busyStripePeriod.count();
        const auto phase = double(QTime::currentTime().msecsSinceStartOfDay() % period) / double(period);
        const auto width = bar.width() * Metrics::busyStripeWidth;
        filled = QRectF(bar.left() - width + (bar.width() + width) * phase, bar.top(), width, bar.height());
    }

    auto font = option.font;
    font.setPointSizeF(font.pointSizeF() * Metrics::syncedBarFontScale);
    const auto label = index.data().toString();
    const auto textRect = bar.adjusted(Metrics::panelSpacing, 0, -Metrics::panelSpacing, 0);
    const auto drawLabel = [&](const QColor &color) {
        painter->setPen(color);
        painter->drawText(textRect, Qt::AlignCenter, QFontMetrics(font).elidedText(label, Qt::ElideRight, int(textRect.width())));
    };

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setFont(font);
    painter->fillPath(shape, track);
    painter->setClipPath(shape);
    painter->fillRect(filled, fill);
    // The text is white over the fill and dark over the rest, so a half-filled banner stays readable.
    painter->setClipRect(filled);
    painter->setClipPath(shape, Qt::IntersectClip);
    drawLabel(Qt::white);
    painter->setClipping(false);
    QPainterPath covered;
    covered.addRect(filled);
    painter->setClipPath(shape.subtracted(covered));
    drawLabel(text);
    painter->setClipping(false);
    QPen pen(border);
    pen.setStyle(dashed ? Qt::DashLine : Qt::SolidLine);
    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(shape);
    painter->restore();
}

} // namespace OCC
