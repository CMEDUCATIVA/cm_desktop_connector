/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "projectfilesmodel.h"
#include "mainwindowmetrics.h"
#include "mainwindowutils.h"
#include "projectsmodel.h"

#include <QFileInfo>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace OCC
{

namespace Metrics = MainWindowMetrics;

ProjectFilesModel::ProjectFilesModel(QObject *parent)
    : QAbstractItemModel(parent)
{
}

void ProjectFilesModel::setRoot(const QString &rootPath)
{
    beginResetModel();
    _nodes.clear();
    _byPath.clear();
    if (!rootPath.isEmpty()) {
        Node root;
        root.path = rootPath;
        root.entry.isFolder = true;
        _nodes.append(root);
        _byPath.insert(rootPath, 0);
    }
    endResetModel();
}

QString ProjectFilesModel::rootPath() const
{
    return _nodes.isEmpty() ? QString() : _nodes.first().path;
}

void ProjectFilesModel::setStateProvider(StateProvider provider)
{
    _provider = std::move(provider);
    refreshStates();
}

ProjectFilesModel::Status ProjectFilesModel::statusOf(const Node &node) const
{
    return _provider ? _provider(node.path, node.entry.isFolder) : Status{};
}

void ProjectFilesModel::setEntries(const QString &folderPath, const QList<Entry> &entries)
{
    const auto it = _byPath.constFind(folderPath);
    if (it == _byPath.cend() || _nodes.at(*it).loaded) {
        return;
    }
    const auto folderId = *it;
    auto sorted = entries;
    std::sort(sorted.begin(), sorted.end(), &ProjectFilesModel::lessThan);
    const auto prefix = folderId == 0 ? QString() : QString(_nodes.at(folderId).number + u'.');
    QList<int> children;
    for (const auto &entry : sorted) {
        if (entry.name.isEmpty()) {
            continue;
        }
        Node node;
        node.path = _nodes.at(folderId).path + u'/' + entry.name;
        if (_byPath.contains(node.path)) {
            continue;
        }
        node.entry = entry;
        node.parent = folderId;
        node.row = static_cast<int>(children.size());
        node.number = prefix + QString::number(node.row + 1);
        node.status = statusOf(node);
        const auto id = static_cast<int>(_nodes.size());
        _nodes.append(node);
        _byPath.insert(node.path, id);
        children.append(id);
    }
    auto &folder = _nodes[folderId];
    folder.requested = true;
    folder.loaded = true;
    folder.children = children;
    const auto first = static_cast<int>(std::min<qsizetype>(children.size(), Metrics::projectsPageSize));
    if (first > 0) {
        beginInsertRows(folderId == 0 ? QModelIndex() : indexOfNode(folderId, Number), 0, first - 1);
        _nodes[folderId].shown = first;
        endInsertRows();
    } else if (folderId != 0) {
        // An empty folder: its expand arrow goes.
        Q_EMIT dataChanged(indexOfNode(folderId), indexOfNode(folderId));
    }
}

bool ProjectFilesModel::lessThan(const Entry &a, const Entry &b)
{
    if (a.isFolder != b.isFolder) {
        return a.isFolder;
    }
    return QString::localeAwareCompare(a.name.toLower(), b.name.toLower()) < 0;
}

void ProjectFilesModel::updateEntries(const QString &folderPath, const QList<Entry> &entries)
{
    if (!isLoaded(folderPath)) {
        return;
    }
    const auto folderId = _byPath.value(folderPath);
    const auto parentIndex = folderId == 0 ? QModelIndex() : indexOfNode(folderId, Number);
    const auto hadChildren = !_nodes.at(folderId).children.isEmpty();
    QHash<QString, Entry> listed;
    for (const auto &entry : entries) {
        if (!entry.name.isEmpty()) {
            listed.insert(entry.name, entry);
        }
    }

    // Gone from the CDE, or a file now where there was a folder (or the reverse): the row goes.
    for (auto row = static_cast<int>(_nodes.at(folderId).children.size()) - 1; row >= 0; --row) {
        const auto id = _nodes.at(folderId).children.at(row);
        const auto it = listed.constFind(_nodes.at(id).entry.name);
        if (it != listed.cend() && it->isFolder == _nodes.at(id).entry.isFolder) {
            continue;
        }
        const auto shown = row < _nodes.at(folderId).shown;
        if (shown) {
            beginRemoveRows(parentIndex, row, row);
        }
        _nodes[folderId].children.removeAt(row);
        if (shown) {
            _nodes[folderId].shown -= 1;
        }
        detach(id);
        reindex(folderId, row);
        if (shown) {
            endRemoveRows();
        }
    }

    for (const auto &entry : std::as_const(listed)) {
        const auto path = QString(_nodes.at(folderId).path + u'/' + entry.name);
        if (const auto it = _byPath.constFind(path); it != _byPath.cend()) {
            const auto id = *it;
            auto &node = _nodes[id];
            if (node.entry.version == entry.version && node.entry.bytes == entry.bytes && node.entry.modified == entry.modified) {
                continue;
            }
            node.entry.version = entry.version;
            node.entry.bytes = entry.bytes;
            node.entry.modified = entry.modified;
            if (_nodes.at(id).row < _nodes.at(folderId).shown) {
                Q_EMIT dataChanged(indexOfNode(id, Version), indexOfNode(id, Modified));
            }
            continue;
        }
        // New: in its place among the others. Past the rows the view has, it comes with the next page.
        const auto &children = _nodes.at(folderId).children;
        const auto row = static_cast<int>(std::lower_bound(children.cbegin(),
                                                           children.cend(),
                                                           entry,
                                                           [this](int id, const Entry &other) {
                                                               return lessThan(_nodes.at(id).entry, other);
                                                           })
                                          - children.cbegin());
        const auto shown = row < _nodes.at(folderId).shown || _nodes.at(folderId).shown == children.size();
        Node node;
        node.path = path;
        node.entry = entry;
        node.parent = folderId;
        node.row = row;
        node.status = statusOf(node);
        const auto id = static_cast<int>(_nodes.size());
        if (shown) {
            beginInsertRows(parentIndex, row, row);
        }
        _nodes.append(node);
        _byPath.insert(path, id);
        _nodes[folderId].children.insert(row, id);
        if (shown) {
            _nodes[folderId].shown += 1;
        }
        reindex(folderId, row + 1);
        if (shown) {
            endInsertRows();
        }
    }

    renumber(folderId);
    if (folderId != 0 && hadChildren && _nodes.at(folderId).children.isEmpty()) {
        Q_EMIT dataChanged(indexOfNode(folderId), indexOfNode(folderId)); // now empty: its expand arrow goes
    }
}

void ProjectFilesModel::detach(int id)
{
    _byPath.remove(_nodes.at(id).path);
    _nodes[id].detached = true;
    const auto children = _nodes.at(id).children;
    for (const auto child : children) {
        detach(child);
    }
}

void ProjectFilesModel::reindex(int folderId, int from)
{
    const auto &children = _nodes.at(folderId).children;
    for (auto row = from; row < children.size(); ++row) {
        _nodes[children.at(row)].row = row;
    }
}

void ProjectFilesModel::renumber(int folderId)
{
    const auto prefix = folderId == 0 ? QString() : QString(_nodes.at(folderId).number + u'.');
    const auto children = _nodes.at(folderId).children;
    for (const auto id : children) {
        const auto number = QString(prefix + QString::number(_nodes.at(id).row + 1));
        if (number == _nodes.at(id).number) {
            continue;
        }
        _nodes[id].number = number;
        if (_nodes.at(id).row < _nodes.at(folderId).shown) {
            Q_EMIT dataChanged(indexOfNode(id, Number), indexOfNode(id, Number));
        }
        renumber(id); // what it holds is numbered after it
    }
}

void ProjectFilesModel::setFailed(const QString &folderPath)
{
    if (const auto it = _byPath.constFind(folderPath); it != _byPath.cend() && !_nodes.at(*it).loaded) {
        _nodes[*it].requested = false;
    }
}

void ProjectFilesModel::prefetchChildren(const QModelIndex &parent, int limit)
{
    const auto parentId = parent.isValid() ? static_cast<int>(parent.internalId()) : 0;
    if (_nodes.isEmpty() || parentId < 0 || parentId >= _nodes.size()) {
        return;
    }
    QStringList asked;
    for (const auto child : std::as_const(_nodes.at(parentId).children)) {
        if (asked.size() >= limit) {
            break;
        }
        if (_nodes.at(child).entry.isFolder && !_nodes.at(child).requested) {
            _nodes[child].requested = true;
            asked.append(_nodes.at(child).path);
        }
    }
    // Asked after the loop: a listing that answers at once may add nodes, which moves _nodes.
    for (const auto &path : std::as_const(asked)) {
        Q_EMIT listingRequested(path);
    }
}

void ProjectFilesModel::refreshStates()
{
    for (auto id = 1; id < _nodes.size(); ++id) {
        if (_nodes.at(id).detached) {
            continue;
        }
        const auto status = statusOf(_nodes.at(id));
        if (status == _nodes.at(id).status) {
            continue;
        }
        _nodes[id].status = status;
        const auto &node = _nodes.at(id);
        if (node.row < _nodes.at(node.parent).shown) {
            Q_EMIT dataChanged(indexOfNode(id, Name), indexOfNode(id, Synced));
        }
    }
}

bool ProjectFilesModel::isLoaded(const QString &folderPath) const
{
    const auto it = _byPath.constFind(folderPath);
    return it != _byPath.cend() && _nodes.at(*it).loaded;
}

QStringList ProjectFilesModel::childPaths(const QString &folderPath) const
{
    QStringList paths;
    if (const auto it = _byPath.constFind(folderPath); it != _byPath.cend()) {
        for (const auto child : _nodes.at(*it).children) {
            paths.append(_nodes.at(child).path);
        }
    }
    return paths;
}

int ProjectFilesModel::rootEntryCount() const
{
    return _nodes.isEmpty() ? 0 : static_cast<int>(_nodes.first().children.size());
}

QString ProjectFilesModel::pathOf(const QModelIndex &index) const
{
    const auto *node = nodeOf(index);
    return node ? node->path : QString();
}

bool ProjectFilesModel::isFolder(const QModelIndex &index) const
{
    const auto *node = nodeOf(index);
    return node && node->entry.isFolder;
}

ProjectFilesModel::Entry ProjectFilesModel::entryFromDav(const QString &name, const QMap<QString, QString> &properties)
{
    Entry entry;
    entry.name = name;
    entry.isFolder = properties.value(u"resourcetype"_s).contains(u"collection"_s);
    // A folder gives its size in «size»; a file in «getcontentlength».
    const auto bytes = properties.value(entry.isFolder ? u"size"_s : u"getcontentlength"_s).toLongLong();
    entry.bytes = std::max<qint64>(0, bytes);
    entry.modified = MainWindowUtils::davTime(properties.value(u"getlastmodified"_s));
    entry.version = entry.isFolder ? QString() : properties.value(u"version"_s).trimmed();
    return entry;
}

QString ProjectFilesModel::versionText(const QString &number)
{
    //: A file's version in the CDE, as the CDE names it; %1 is its number, «3» gives «V3»
    return number.isEmpty() ? QString() : tr("V%1").arg(number);
}

QString ProjectFilesModel::childName(const QString &href, const QString &folderHref)
{
    const auto folder = folderHref.endsWith(u'/') ? folderHref : QString(folderHref + u'/');
    if (!href.startsWith(folder)) {
        return {};
    }
    auto name = href.mid(folder.size());
    if (name.endsWith(u'/')) {
        name.chop(1);
    }
    return name.contains(u'/') ? QString() : name;
}

const ProjectFilesModel::Node *ProjectFilesModel::nodeOf(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return nullptr;
    }
    const auto id = static_cast<int>(index.internalId());
    return id > 0 && id < _nodes.size() && !_nodes.at(id).detached ? &_nodes.at(id) : nullptr;
}

QModelIndex ProjectFilesModel::indexOfNode(int id, int column) const
{
    if (id <= 0 || id >= _nodes.size()) {
        return {};
    }
    return createIndex(_nodes.at(id).row, column, quintptr(id));
}

QModelIndex ProjectFilesModel::index(int row, int column, const QModelIndex &parent) const
{
    if (_nodes.isEmpty() || column < 0 || column >= ColumnCount || (parent.isValid() && parent.column() != 0)) {
        return {};
    }
    const auto parentId = parent.isValid() ? static_cast<int>(parent.internalId()) : 0;
    if (parentId < 0 || parentId >= _nodes.size()) {
        return {};
    }
    const auto &folder = _nodes.at(parentId);
    if (row < 0 || row >= folder.shown) {
        return {};
    }
    return createIndex(row, column, quintptr(folder.children.at(row)));
}

QModelIndex ProjectFilesModel::parent(const QModelIndex &child) const
{
    const auto *node = nodeOf(child);
    return node && node->parent > 0 ? indexOfNode(node->parent, Number) : QModelIndex();
}

int ProjectFilesModel::rowCount(const QModelIndex &parent) const
{
    if (_nodes.isEmpty() || (parent.isValid() && parent.column() != 0)) {
        return 0;
    }
    if (!parent.isValid()) {
        return _nodes.first().shown;
    }
    const auto *node = nodeOf(parent);
    return node ? node->shown : 0;
}

int ProjectFilesModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return ColumnCount;
}

bool ProjectFilesModel::hasChildren(const QModelIndex &parent) const
{
    if (!parent.isValid()) {
        return !_nodes.isEmpty();
    }
    const auto *node = nodeOf(parent);
    // A folder not listed yet may have contents: it shows the arrow until it is opened.
    return node && parent.column() == 0 && node->entry.isFolder && (!node->loaded || !node->children.isEmpty());
}

bool ProjectFilesModel::canFetchMore(const QModelIndex &parent) const
{
    if (_nodes.isEmpty() || (parent.isValid() && parent.column() != 0)) {
        return false;
    }
    const auto id = parent.isValid() ? static_cast<int>(parent.internalId()) : 0;
    if (id < 0 || id >= _nodes.size() || !_nodes.at(id).entry.isFolder) {
        return false;
    }
    const auto &folder = _nodes.at(id);
    return !folder.requested || folder.shown < folder.children.size();
}

void ProjectFilesModel::fetchMore(const QModelIndex &parent)
{
    if (!canFetchMore(parent)) {
        return;
    }
    const auto id = parent.isValid() ? static_cast<int>(parent.internalId()) : 0;
    auto &folder = _nodes[id];
    if (!folder.requested) {
        folder.requested = true;
        Q_EMIT listingRequested(folder.path);
        return;
    }
    const auto more = static_cast<int>(std::min<qsizetype>(folder.children.size(), folder.shown + Metrics::projectsPageSize));
    beginInsertRows(id == 0 ? QModelIndex() : indexOfNode(id, Number), folder.shown, more - 1);
    _nodes[id].shown = more;
    endInsertRows();
}

QColor ProjectFilesModel::folderColor()
{
    return Metrics::colorSubfolder;
}

QIcon ProjectFilesModel::icon(const Node &node) const
{
    const auto type = node.entry.isFolder ? u"/"_s : QFileInfo(node.entry.name).suffix().toLower();
    const auto key = QString(type + u'|' + QString::number(static_cast<int>(node.status.state)));
    if (const auto it = _icons.constFind(key); it != _icons.cend()) {
        return *it;
    }
    const auto base = node.entry.isFolder ? MainWindowUtils::octicon(u"file-directory-fill"_s, folderColor()) : MainWindowUtils::fileTypeIcon(type);
    QString badge;
    QColor color;
    switch (node.status.state) {
    case State::NotSynced:
        break;
    case State::CloudOnly:
        badge = u"cloud"_s;
        color = Metrics::colorMuted;
        break;
    case State::Synced:
        badge = u"check-circle-fill"_s;
        color = Metrics::colorOk;
        break;
    case State::Checking:
        badge = u"sync"_s;
        color = Metrics::colorMuted;
        break;
    case State::Syncing:
        badge = u"sync"_s;
        color = Metrics::colorSync;
        break;
    case State::Error:
        badge = u"x-circle-fill"_s;
        color = Metrics::colorError;
        break;
    case State::Conflict:
        badge = u"alert"_s;
        color = Metrics::colorBarPaused;
        break;
    }
    const auto result = MainWindowUtils::withBadge(base, badge, color);
    _icons.insert(key, result);
    return result;
}

QVariant ProjectFilesModel::syncedData(const Node &node, int role) const
{
    auto state = ProjectsModel::State::NotSynced;
    auto progress = 0.0;
    QString text;
    QString tip;
    switch (node.status.state) {
    case State::NotSynced:
        text = tr("Does not sync");
        tip = tr("Not on this computer");
        break;
    case State::CloudOnly:
        state = ProjectsModel::State::Ok;
        progress = Metrics::percentFull;
        text = tr("Synced");
        tip = tr("Up to date; it is in the cloud and downloads when you open it");
        break;
    case State::Synced:
        state = ProjectsModel::State::Ok;
        progress = Metrics::percentFull;
        text = tr("Synced");
        tip = node.entry.isFolder ? tr("Up to date on this computer") : tr("Up to date and downloaded on this computer");
        break;
    case State::Checking:
        state = ProjectsModel::State::Checking;
        progress = std::max(node.status.progress, 0.0);
        text = ProjectsModel::checkingText(node.status.progress);
        tip = tr("Checking for changes since the last sync");
        break;
    case State::Syncing:
        state = ProjectsModel::State::Syncing;
        progress = std::max(node.status.progress, 0.0);
        if (node.status.progress < 0.0) {
            text = tr("Pending");
        } else if (node.status.downloading) {
            //: A file opened in the Explorer being downloaded, %1 is a percentage with one decimal, for example «40,3»
            text = tr("Downloading %1 %").arg(ProjectsModel::percentText(node.status.progress));
        } else {
            //: How far the sync has gone with a file or folder, %1 is a percentage with one decimal, for example «40,3»
            text = tr("Syncing %1 %").arg(ProjectsModel::percentText(node.status.progress));
        }
        tip = node.status.downloading ? tr("Downloading") : tr("Syncing");
        break;
    case State::Error:
        state = ProjectsModel::State::Error;
        progress = Metrics::percentFull;
        text = tr("Error");
        tip = node.status.message.isEmpty() ? tr("Could not be synced") : node.status.message;
        break;
    case State::Conflict:
        state = ProjectsModel::State::Paused;
        progress = Metrics::percentFull;
        text = tr("Conflict");
        tip = node.status.message.isEmpty() ? tr("Changed here and in the CDE: both copies were kept") : node.status.message;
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

Qt::ItemFlags ProjectFilesModel::flags(const QModelIndex &index) const
{
    const auto *node = nodeOf(index);
    auto result = QAbstractItemModel::flags(index);
    if (node && index.column() == Name && node->status.checkable) {
        result |= Qt::ItemIsUserCheckable;
    }
    return result;
}

bool ProjectFilesModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    const auto *node = nodeOf(index);
    if (!node || role != Qt::CheckStateRole || index.column() != Name || !node->status.checkable) {
        return false;
    }
    // A partly checked folder becomes checked: everything inside it syncs again.
    const auto checked = static_cast<Qt::CheckState>(value.toInt()) != Qt::Unchecked;
    Q_EMIT checkRequested(node->path, node->entry.isFolder, checked);
    return true;
}

ProjectFilesModel::Entry ProjectFilesModel::entryOf(const QModelIndex &index) const
{
    const auto *node = nodeOf(index);
    return node ? node->entry : Entry{};
}

QVariant ProjectFilesModel::data(const QModelIndex &index, int role) const
{
    const auto *node = nodeOf(index);
    if (!node) {
        return {};
    }
    if (index.column() == Synced) {
        return syncedData(*node, role);
    }
    switch (role) {
    case Qt::DisplayRole:
        switch (index.column()) {
        case Number:
            return node->number;
        case Name:
            return node->entry.name;
        case Version:
            return versionText(node->entry.version);
        case Size:
            return MainWindowUtils::sizeText(node->entry.bytes);
        case Modified:
            return node->entry.modified.isValid() ? MainWindowUtils::timeText(node->entry.modified) : QString();
        default:
            return {};
        }
    case Qt::DecorationRole:
        return index.column() == Name ? QVariant(icon(*node)) : QVariant();
    case Qt::CheckStateRole:
        // No box at all where it means nothing (a project that does not sync on this computer).
        return index.column() == Name && node->status.checkable ? QVariant(static_cast<int>(node->status.check)) : QVariant();
    case Qt::ToolTipRole:
        return index.column() == Name ? QVariant(node->path) : QVariant();
    case Qt::TextAlignmentRole:
        if (index.column() == Version) {
            return QVariant(Qt::AlignCenter);
        }
        return index.column() == Size ? QVariant(Qt::AlignRight | Qt::AlignVCenter) : QVariant();
    case Qt::ForegroundRole:
        return index.column() == Number ? QVariant(Metrics::colorMuted) : QVariant();
    default:
        return {};
    }
}

QVariant ProjectFilesModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return {};
    }
    switch (section) {
    case Number:
        //: Column of the outline number of a folder or file in a project: «1», «1.2»…
        return tr("No.");
    case Name:
        return tr("Name");
    case Synced:
        return tr("Synced");
    case Version:
        //: Column of the number of a file's current version in the CDE
        return tr("Version");
    case Size:
        return tr("Size");
    case Modified:
        return tr("Modified");
    default:
        return {};
    }
}

} // namespace OCC
