/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "projectsfiltermodel.h"
#include "projectsmodel.h"

namespace OCC
{

ProjectsFilterModel::ProjectsFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setRecursiveFilteringEnabled(true);
    setSortRole(ProjectsModel::SortRole);
    setSortCaseSensitivity(Qt::CaseInsensitive);
}

void ProjectsFilterModel::setSearch(const QString &text)
{
    const auto search = text.trimmed();
    if (search == _search) {
        return;
    }
    beginFilterChange();
    _search = search;
    endFilterChange(Direction::Rows);
}

void ProjectsFilterModel::setFilter(Filter filter)
{
    if (filter == _filter) {
        return;
    }
    beginFilterChange();
    _filter = filter;
    endFilterChange(Direction::Rows);
}

ProjectsFilterModel::Filter ProjectsFilterModel::filter() const
{
    return _filter;
}

bool ProjectsFilterModel::matches(const QModelIndex &sourceIndex) const
{
    const auto *model = qobject_cast<const ProjectsModel *>(sourceModel());
    if (!model) {
        return true;
    }
    const auto id = sourceIndex.data(ProjectsModel::IdRole).toLongLong();
    const auto *p = model->project(id);
    if (!p || (!_search.isEmpty() && !p->name.contains(_search, Qt::CaseInsensitive))) {
        return false;
    }
    switch (_filter) {
    case Filter::All:
        return true;
    case Filter::InFolder:
        return model->isChosen(id);
    case Filter::Pending: {
        const auto t = model->transfer(id);
        return t.upBytes + t.downBytes > 0 || t.itemsLeft > 0 || t.errors > 0 || t.notSynced > 0;
    }
    case Filter::Downloaded:
        return model->localUsage(id).bytes > 0;
    }
    return true;
}

bool ProjectsFilterModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    return matches(sourceModel()->index(sourceRow, 0, sourceParent));
}

QList<qint64> ProjectsFilterModel::matchingIds() const
{
    QList<qint64> ids;
    const auto *model = qobject_cast<const ProjectsModel *>(sourceModel());
    if (!model) {
        return ids;
    }
    // From the whole list of the model: the view only has the pages added so far.
    for (const auto id : model->allIds()) {
        if (matches(model->indexOf(id))) {
            ids.append(id);
        }
    }
    return ids;
}

int ProjectsFilterModel::matchingCount() const
{
    return static_cast<int>(matchingIds().size());
}

} // namespace OCC
