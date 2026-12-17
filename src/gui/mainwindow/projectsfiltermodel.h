/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QSortFilterProxyModel>

namespace OCC
{

/**
 * @brief The search and the filter of the «Projects» tab (UI-87) over ProjectsModel.
 *
 * A project shows when its name contains the search text and it passes the filter; its parents show too, as context
 * (recursive filtering). Sorting uses ProjectsModel::SortRole.
 */
class ProjectsFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    enum class Filter {
        All,
        InFolder,
        Pending,
        Downloaded,
    };
    Q_ENUM(Filter)

    explicit ProjectsFilterModel(QObject *parent = nullptr);

    void setSearch(const QString &text);
    void setFilter(Filter filter);
    [[nodiscard]] Filter filter() const;
    /** The ids of every project that passes the search and the filter, also those not added to the list yet. */
    [[nodiscard]] QList<qint64> matchingIds() const;
    /** How many projects pass the search and the filter (their parents shown as context do not count). */
    [[nodiscard]] int matchingCount() const;

protected:
    [[nodiscard]] bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    [[nodiscard]] bool matches(const QModelIndex &sourceIndex) const;

    QString _search;
    Filter _filter = Filter::All;
};

} // namespace OCC
