/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QStyledItemDelegate>

namespace OCC
{

/**
 * @brief Paints the «Synced» column of the «Projects» tab (UI-87): a banner across the cell with the project's state.
 *
 * Synced, paused and with errors are filled (green, amber, red) with white text; syncing fills blue as far as the
 * percentage goes; «does not sync» is white with dark text, and a checked choice not applied yet is outlined.
 */
class SyncedBarDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};

} // namespace OCC
