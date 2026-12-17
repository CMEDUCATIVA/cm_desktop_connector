/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "fileactivitymodel.h"
#include "mainwindowmetrics.h"
#include "mainwindowutils.h"
#include "projectsmodel.h"

#include <QFileInfo>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace OCC
{

namespace Metrics = MainWindowMetrics;

FileActivityModel::FileActivityModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

void FileActivityModel::setProjects(const ProjectsModel *projects)
{
    if (_projects) {
        disconnect(_projects, nullptr, this, nullptr);
    }
    _projects = projects;
    if (_projects) {
        connect(_projects, &ProjectsModel::projectsChanged, this, &FileActivityModel::projectsChanged);
    }
    projectsChanged();
}

void FileActivityModel::projectsChanged()
{
    _projectText.clear();
    if (!_activities.isEmpty()) {
        Q_EMIT dataChanged(index(0, Project), index(rowCount() - 1, Project));
    }
}

void FileActivityModel::record(const FileActivity &activity)
{
    if (activity.path.isEmpty()) {
        return;
    }
    if (const auto it = _row.constFind(activity.path); it != _row.cend()) {
        const auto row = *it;
        _activities[row] = activity;
        Q_EMIT dataChanged(index(row, 0), index(row, ColumnCount - 1));
        Q_EMIT activitiesChanged();
        return;
    }
    if (_activities.size() >= Metrics::fileActivityLimit) {
        // The row changed longest ago makes room.
        const auto oldest = std::min_element(_activities.cbegin(), _activities.cend(), [](const auto &a, const auto &b) {
            return a.time < b.time;
        });
        const auto row = static_cast<int>(std::distance(_activities.cbegin(), oldest));
        beginRemoveRows({}, row, row);
        _activities.removeAt(row);
        endRemoveRows();
        _row.clear();
        for (auto i = 0; i < _activities.size(); ++i) {
            _row.insert(_activities.at(i).path, i);
        }
    }
    const auto row = static_cast<int>(_activities.size());
    beginInsertRows({}, row, row);
    _activities.append(activity);
    _row.insert(activity.path, row);
    endInsertRows();
    Q_EMIT activitiesChanged();
}

void FileActivityModel::dropUnfinished()
{
    const auto unfinished = std::any_of(_activities.cbegin(), _activities.cend(), [](const auto &a) {
        return a.status == FileActivity::Status::InProgress;
    });
    if (!unfinished) {
        return;
    }
    beginResetModel();
    _activities.removeIf([](const auto &a) {
        return a.status == FileActivity::Status::InProgress;
    });
    _row.clear();
    for (auto i = 0; i < _activities.size(); ++i) {
        _row.insert(_activities.at(i).path, i);
    }
    endResetModel();
    Q_EMIT activitiesChanged();
}

void FileActivityModel::clear()
{
    beginResetModel();
    _activities.clear();
    _row.clear();
    endResetModel();
}

QList<FileActivity> FileActivityModel::activities() const
{
    return _activities;
}

QJsonArray FileActivityModel::toJson() const
{
    QJsonArray array;
    for (const auto &activity : _activities) {
        if (activity.status != FileActivity::Status::InProgress) {
            array.append(activity.toJson());
        }
    }
    return array;
}

void FileActivityModel::setJson(const QJsonArray &array)
{
    beginResetModel();
    _activities.clear();
    _row.clear();
    for (const auto &value : array) {
        const auto activity = FileActivity::fromJson(value.toObject());
        if (!activity || activity->status == FileActivity::Status::InProgress || _row.contains(activity->path)
            || _activities.size() >= Metrics::fileActivityLimit) {
            continue;
        }
        _row.insert(activity->path, static_cast<int>(_activities.size()));
        _activities.append(*activity);
    }
    endResetModel();
}

QString FileActivityModel::projectText(const QString &path) const
{
    if (const auto it = _projectText.constFind(path); it != _projectText.cend()) {
        return *it;
    }
    auto text = MainWindowUtils::projectFolderOf(path);
    if (_projects) {
        const auto id = _projects->projectForPath(path);
        if (const auto *p = _projects->project(id)) {
            QStringList names{p->name};
            for (const auto *parent = _projects->project(p->parentId); parent; parent = _projects->project(parent->parentId)) {
                names.prepend(parent->name);
            }
            //: The project of a file in the «Activity» tab. %1 is its outline number, «3.1»; %2 its path, «Obra norte › Planos»
            text = tr("%1 · %2").arg(_projects->number(id), names.join(u" › "_s));
        }
    }
    _projectText.insert(path, text);
    return text;
}

int FileActivityModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(_activities.size());
}

int FileActivityModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QIcon FileActivityModel::fileIcon(const FileActivity &activity) const
{
    const auto suffix = QFileInfo(activity.path).suffix().toLower();
    const auto arrow = activity.action == FileActivity::Action::Upload || activity.action == FileActivity::Action::Change ? u"arrow-up"_s
        : activity.action == FileActivity::Action::Download                                                               ? u"arrow-down"_s
                                                                                                                          : QString();
    const auto key = QString(suffix + u'|' + arrow);
    if (const auto it = _icons.constFind(key); it != _icons.cend()) {
        return *it;
    }
    // The icon of the type, with a small arrow for what went to the CDE or came from it.
    const auto icon =
        MainWindowUtils::withBadge(MainWindowUtils::fileTypeIcon(suffix), arrow, arrow == u"arrow-down"_s ? Metrics::colorOk : Metrics::colorSync);
    _icons.insert(key, icon);
    return icon;
}

QVariant FileActivityModel::syncedData(const FileActivity &activity, int role) const
{
    auto state = ProjectsModel::State::Ok;
    auto progress = Metrics::percentFull;
    QString text;
    QString tip;
    switch (activity.status) {
    case FileActivity::Status::Done:
        if (activity.action == FileActivity::Action::Delete) {
            state = ProjectsModel::State::NotSynced;
            text = tr("Deleted");
            tip = tr("Deleted from the folder and from the CDE");
        } else {
            text = tr("100 %");
            tip = tr("Completed");
        }
        break;
    case FileActivity::Status::InProgress:
        state = ProjectsModel::State::Syncing;
        progress = activity.progress;
        //: The progress of a file being transferred, %1 is a percentage with one decimal, for example «40,3»
        text = tr("%1 %").arg(ProjectsModel::percentText(activity.progress));
        tip = activity.action == FileActivity::Action::Download ? tr("Downloading") : tr("Uploading");
        break;
    case FileActivity::Status::Error:
        state = ProjectsModel::State::Error;
        text = tr("Error");
        tip = activity.message.isEmpty() ? tr("Could not be completed") : activity.message;
        break;
    case FileActivity::Status::Conflict:
        state = ProjectsModel::State::Paused;
        text = tr("Conflict");
        tip = activity.message.isEmpty() ? tr("Changed here and in the CDE: both copies were kept") : activity.message;
        break;
    }
    switch (role) {
    case Qt::DisplayRole:
        return text;
    case Qt::ToolTipRole:
        return tip;
    case ProjectsModel::StateRole:
        return QVariant::fromValue(state);
    case ProjectsModel::ProgressRole:
        return progress;
    default:
        return {};
    }
}

QVariant FileActivityModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= _activities.size()) {
        return {};
    }
    const auto &activity = _activities.at(index.row());
    if (index.column() == Synced && role != ProjectsModel::SortRole) {
        return syncedData(activity, role);
    }
    switch (role) {
    case Qt::DisplayRole:
        switch (index.column()) {
        case Name:
            return QFileInfo(activity.path).fileName();
        case Project:
            return projectText(activity.path);
        case Size:
            return MainWindowUtils::sizeText(activity.bytes);
        case Modified:
            return MainWindowUtils::timeText(activity.time);
        default:
            return {};
        }
    case Qt::DecorationRole:
        return index.column() == Name ? QVariant(fileIcon(activity)) : QVariant();
    case Qt::ToolTipRole:
        return index.column() == Name || index.column() == Project ? QVariant(activity.path) : QVariant();
    case Qt::TextAlignmentRole:
        return index.column() == Size ? QVariant(Qt::AlignRight | Qt::AlignVCenter) : QVariant();
    case Qt::ForegroundRole:
        return index.column() == Project ? QVariant(Metrics::colorMuted) : QVariant();
    case ProjectsModel::SortRole:
        switch (index.column()) {
        case Name:
            return QFileInfo(activity.path).fileName().toLower();
        case Synced:
            return static_cast<int>(activity.status);
        case Size:
            return activity.bytes;
        case Modified:
            return activity.time;
        default:
            return data(index, Qt::DisplayRole);
        }
    default:
        return {};
    }
}

QVariant FileActivityModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return {};
    }
    switch (section) {
    case Name:
        return tr("Name");
    case Project:
        return tr("Project");
    case Synced:
        return tr("Synced");
    case Size:
        return tr("Size");
    case Modified:
        return tr("Modified");
    default:
        return {};
    }
}

} // namespace OCC
