/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "projectsmodel.h"
#include "mainwindowmetrics.h"

#include <QJsonObject>
#include <QLocale>
#include <QPainter>
#include <QRegularExpression>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>

using namespace Qt::StringLiterals;

namespace OCC
{

namespace Metrics = MainWindowMetrics;
using MainWindowUtils::octicon;
using MainWindowUtils::sizeText;

ProjectsModel::ProjectsModel(QObject *parent)
    : QAbstractItemModel(parent)
{
}

QString ProjectsModel::folderNameFor(const QString &name, const QString &identifier)
{
    // As the gateway names them (Escritorio::Listado#nombre_de).
    static const QRegularExpression notInWindows(uR"([<>:"/\\|?*\x00-\x1f])"_s);
    static const QRegularExpression trailing(u"[. ]+$"_s);
    auto folderName = name.normalized(QString::NormalizationForm_C);
    folderName.replace(notInWindows, u"-"_s);
    folderName = folderName.trimmed();
    folderName.remove(trailing);
    return folderName.isEmpty() ? identifier : folderName;
}

void ProjectsModel::setProjects(const QJsonArray &projects, bool afterChoice)
{
    ProjectsModel fresh;
    fresh.build(projects);
    // The same tree (the usual answer to a choice): the rows stay, so the list keeps what is open, selected and shown.
    const auto sameRows = !_projects.isEmpty() && fresh._roots == _roots && fresh._children == _children;
    if (!sameRows) {
        beginResetModel();
    }
    _projects = std::move(fresh._projects);
    _index = std::move(fresh._index);
    _roots = std::move(fresh._roots);
    _children = std::move(fresh._children);
    _row = std::move(fresh._row);
    _number = std::move(fresh._number);
    _outlinePosition = std::move(fresh._outlinePosition);
    if (afterChoice) {
        _applied += (_saved - fresh._saved) + (fresh._saved - _saved);
    }
    _saved = std::move(fresh._saved);
    _chosen = _saved;
    followChoiceClock();
    if (sameRows) {
        allRowsChanged();
    } else {
        _shownRoots = fresh._shownRoots;
        endResetModel();
    }
    Q_EMIT projectsChanged();
    Q_EMIT summaryChanged();
}

void ProjectsModel::build(const QJsonArray &projects)
{
    _projects.clear();
    _index.clear();
    _roots.clear();
    _children.clear();
    _row.clear();
    _saved.clear();
    QHash<QString, int> nameCount;
    for (const auto &value : projects) {
        const auto object = value.toObject();
        Project p;
        p.id = object.value("id"_L1).toInteger();
        p.parentId = object.value("padre"_L1).toInteger();
        p.name = object.value("nombre"_L1).toString();
        p.identifier = object.value("identificador"_L1).toString();
        p.folderName = object.value("carpeta"_L1).toString();
        p.bytes = object.contains("bytes"_L1) ? object.value("bytes"_L1).toInteger(-1) : -1;
        if (p.id == 0 || _index.contains(p.id)) {
            continue;
        }
        if (object.value("elegido"_L1).toBool()) {
            _saved.insert(p.id);
            nameCount[folderNameFor(p.name, p.identifier)]++;
        }
        _index.insert(p.id, static_cast<int>(_projects.size()));
        _projects.append(p);
    }
    for (auto &p : _projects) {
        // Without «carpeta» (an older gateway), the name the gateway gives: two with the same name get their identifier.
        if (p.folderName.isEmpty()) {
            const auto base = folderNameFor(p.name, p.identifier);
            p.folderName = nameCount.value(base) > 1 ? u"%1 (%2)"_s.arg(base, p.identifier) : base;
        }
        auto &siblings = p.parentId && p.parentId != p.id && _index.contains(p.parentId) ? _children[p.parentId] : _roots;
        _row.insert(p.id, static_cast<int>(siblings.size()));
        siblings.append(p.id);
    }
    // By name, as the list starts (the first page is the top of the list), children too; then numbered in that order.
    const auto byName = [this](QList<qint64> &siblings) {
        std::stable_sort(siblings.begin(), siblings.end(), [this](qint64 a, qint64 b) {
            return project(a)->name.compare(project(b)->name, Qt::CaseInsensitive) < 0;
        });
        for (auto row = 0; row < siblings.size(); ++row) {
            _row.insert(siblings.at(row), row);
        }
    };
    byName(_roots);
    for (auto &children : _children) {
        byName(children);
    }
    _number.clear();
    _outlinePosition.clear();
    std::function<void(const QList<qint64> &, const QString &)> numberAll = [&](const QList<qint64> &siblings, const QString &prefix) {
        for (auto row = 0; row < siblings.size(); ++row) {
            const auto id = siblings.at(row);
            const auto number = prefix.isEmpty() ? QString::number(row + 1) : u"%1.%2"_s.arg(prefix).arg(row + 1);
            _number.insert(id, number);
            _outlinePosition.insert(id, static_cast<int>(_outlinePosition.size()));
            numberAll(_children.value(id), number);
        }
    };
    numberAll(_roots, {});
    _shownRoots = std::min(static_cast<int>(_roots.size()), Metrics::projectsPageSize);
}

void ProjectsModel::runEnded()
{
    if (_applied.isEmpty()) {
        return;
    }
    _applied.clear();
    allRowsChanged();
    Q_EMIT summaryChanged();
}

bool ProjectsModel::hasWork() const
{
    return isChanged() || !_applied.isEmpty() || _exploring;
}

void ProjectsModel::setLocalUsage(const QHash<QString, MainWindowUtils::LocalUsage> &usage)
{
    _usage = usage;
    allRowsChanged();
    Q_EMIT summaryChanged();
}

void ProjectsModel::setTransfers(const QHash<QString, Transfer> &transfers, bool exploring)
{
    _transfers = transfers;
    _exploring = exploring;
    allRowsChanged();
    Q_EMIT summaryChanged();
}

void ProjectsModel::setCheckingOf(CheckingOf checkingOf)
{
    _checkingOf = std::move(checkingOf);
    allRowsChanged();
}

std::optional<double> ProjectsModel::checking(qint64 id) const
{
    const auto *p = project(id);
    const auto inFolder = _saved.contains(id) && _chosen.contains(id);
    return p && inFolder && _checkingOf ? _checkingOf(p->folderName) : std::nullopt;
}

void ProjectsModel::setFolderState(FolderState state)
{
    if (_folderState == state) {
        return;
    }
    _folderState = state;
    allRowsChanged();
}

QList<qint64> ProjectsModel::descendants(qint64 id) const
{
    QList<qint64> result;
    auto pending = _children.value(id);
    while (!pending.isEmpty()) {
        const auto child = pending.takeFirst();
        result.append(child);
        pending.append(_children.value(child));
    }
    return result;
}

void ProjectsModel::setChosen(qint64 id, bool chosen)
{
    if (!_index.contains(id)) {
        return;
    }
    setChosen(QList<qint64>{id} + descendants(id), chosen);
}

void ProjectsModel::setChosen(const QList<qint64> &ids, bool chosen)
{
    for (const auto id : ids) {
        if (!_index.contains(id)) {
            continue;
        }
        if (chosen) {
            _chosen.insert(id);
            _chosenWhole.insert(id);
        } else {
            _chosen.remove(id);
            _chosenWhole.remove(id);
        }
    }
    followChoiceClock();
    allRowsChanged();
    Q_EMIT summaryChanged();
    Q_EMIT choiceEdited();
}

QList<qint64> ProjectsModel::wholeChoice() const
{
    return _chosenWhole.values();
}

void ProjectsModel::keepInnerExclusionsOf(qint64 id)
{
    _chosenWhole.remove(id);
}

void ProjectsModel::forgetWholeChoice(const QList<qint64> &ids)
{
    for (const auto id : ids) {
        _chosenWhole.remove(id);
    }
}

void ProjectsModel::startFromScratch()
{
    _chosen.clear();
    _chosenWhole.clear();
    _saved.clear();
    followChoiceClock();
    allRowsChanged();
    Q_EMIT summaryChanged();
}

void ProjectsModel::restoreChoice(const QList<qint64> &ids)
{
    _chosen.clear();
    for (const auto id : ids) {
        if (_index.contains(id)) {
            _chosen.insert(id);
        }
    }
    followChoiceClock();
    allRowsChanged();
    Q_EMIT summaryChanged();
}

void ProjectsModel::followChoiceClock()
{
    if (!isChanged()) {
        _choiceClock.invalidate();
    } else if (!_choiceClock.isValid()) {
        _choiceClock.start();
    }
}

bool ProjectsModel::isChanged() const
{
    return _chosen != _saved;
}

QList<qint64> ProjectsModel::chosenIds() const
{
    auto ids = QList<qint64>(_chosen.cbegin(), _chosen.cend());
    std::sort(ids.begin(), ids.end());
    return ids;
}

bool ProjectsModel::isChosen(qint64 id) const
{
    return _chosen.contains(id);
}

bool ProjectsModel::isSaved(qint64 id) const
{
    return _saved.contains(id);
}

const ProjectsModel::Project *ProjectsModel::project(qint64 id) const
{
    const auto it = _index.constFind(id);
    return it == _index.cend() ? nullptr : &_projects.at(it.value());
}

QModelIndex ProjectsModel::indexOf(qint64 id, int column) const
{
    return _row.contains(id) ? createIndex(_row.value(id), column, quintptr(id)) : QModelIndex();
}

ProjectsModel::Transfer ProjectsModel::transfer(qint64 id) const
{
    const auto *p = project(id);
    const auto inFolder = _saved.contains(id) && _chosen.contains(id);
    return p && (inFolder || _applied.contains(id)) ? _transfers.value(p->folderName) : Transfer{};
}

MainWindowUtils::LocalUsage ProjectsModel::localUsage(qint64 id) const
{
    const auto *p = project(id);
    return p && _saved.contains(id) && _chosen.contains(id) ? _usage.value(p->folderName) : MainWindowUtils::LocalUsage{};
}

ProjectsModel::State ProjectsModel::state(qint64 id) const
{
    const auto chosen = _chosen.contains(id);
    const auto saved = _saved.contains(id);
    if (chosen && !saved) {
        return State::AddedOnSave;
    }
    if (!chosen && saved) {
        return State::RemovedOnSave;
    }
    if (!chosen) {
        return _applied.contains(id) ? State::Removing : State::NotSynced;
    }
    const auto t = transfer(id);
    if (t.errors > 0) {
        return State::Error;
    }
    if (_folderState == FolderState::Paused) {
        return State::Paused;
    }
    if (t.upBytes + t.downBytes > 0 || t.itemsLeft > 0 || _applied.contains(id)) {
        return State::Syncing;
    }
    // Until the search has checked all of it, what the last sync left is not known to be up to date.
    if (checking(id)) {
        return State::Checking;
    }
    if (t.foundItems > 0) {
        return State::Syncing;
    }
    return t.notSynced > 0 ? State::NotAllSynced : State::Ok;
}

double ProjectsModel::progress(qint64 id) const
{
    const auto *p = project(id);
    const auto inFolder = _chosen.contains(id) && _saved.contains(id);
    if (!p || (!inFolder && !_applied.contains(id))) {
        return -1;
    }
    if (state(id) == State::Checking) {
        return std::max(checking(id).value_or(0.0), 0.0);
    }
    const auto t = transfer(id);
    const auto left = t.upBytes + t.downBytes;
    if (const auto run = progressOf(t); run >= 0.0) {
        return run;
    }
    if (_applied.contains(id)) {
        return 0.0; // applied, and the sync that does it has not counted its items yet
    }
    if (left <= 0) {
        return Metrics::percentFull;
    }
    const auto total = std::max(p->bytes, left);
    return std::clamp((1.0 - double(left) / double(total)) * Metrics::percentFull, 0.0, Metrics::percentFull);
}

double ProjectsModel::progressOf(const Transfer &transfer)
{
    if (transfer.runItems <= 0) {
        return -1.0;
    }
    const auto weight = double(Metrics::itemProgressBytes);
    const auto total = double(transfer.runBytes) + (transfer.runItems * weight);
    const auto bytesDone = double(transfer.runBytes - transfer.upBytes - transfer.downBytes + transfer.movingBytes);
    const auto done = bytesDone + ((transfer.runItems - transfer.itemsLeft) * weight);
    return std::clamp(done / total * Metrics::percentFull, 0.0, Metrics::percentFull);
}

QString ProjectsModel::checkingText(double percent)
{
    if (percent < 0.0) {
        return tr("Checking…");
    }
    //: While the sync searches for changes; %1 is how much it has checked, a percentage with one decimal, for example «45,2»
    return tr("Checking %1 %").arg(percentText(percent));
}

QString ProjectsModel::percentText(double percent)
{
    constexpr auto perUnit = 10.0; // one decimal
    const auto tenths = std::floor(std::clamp(percent, 0.0, Metrics::percentFull) * perUnit) / perUnit;
    return QLocale(QLocale::Spanish).toString(tenths, 'f', 1);
}

QColor ProjectsModel::folderColor(State state)
{
    const auto off = state == State::NotSynced || state == State::AddedOnSave || state == State::RemovedOnSave || state == State::Removing;
    return off ? Metrics::colorFolderOff : Metrics::colorFolder;
}

QStringList ProjectsModel::savedFolderNames() const
{
    QStringList names;
    for (const auto &p : _projects) {
        if (_saved.contains(p.id)) {
            names.append(p.folderName);
        }
    }
    return names;
}

qint64 ProjectsModel::projectForPath(const QString &relativePath) const
{
    // The deepest folder that holds the path; between projects with the same folder, the one in the saved choice.
    const auto path = QString(relativePath + u'/');
    const Project *found = nullptr;
    for (const auto &p : _projects) {
        if (p.folderName.isEmpty() || !path.startsWith(p.folderName + u'/')) {
            continue;
        }
        const auto deeper = !found || p.folderName.size() > found->folderName.size();
        const auto preferred = found && p.folderName.size() == found->folderName.size() && _saved.contains(p.id) && !_saved.contains(found->id);
        if (deeper || preferred) {
            found = &p;
        }
    }
    return found ? found->id : 0;
}

QStringList ProjectsModel::withInnerExclusions(const QStringList &projectExclusions, const QStringList &current) const
{
    // Folders unchecked inside a project (the tab with its contents) belong to this computer: a choice keeps them.
    QSet<QString> projectEntries;
    for (const auto &p : _projects) {
        if (!p.folderName.isEmpty()) {
            projectEntries.insert(p.folderName.endsWith(u'/') ? p.folderName : QString(p.folderName + u'/'));
        }
    }
    // A project just checked syncs whole (its subprojects are checked with it, and their folders are inside its own).
    QStringList whole;
    for (const auto id : _chosenWhole) {
        const auto *p = project(id);
        if (p && !p->folderName.isEmpty()) {
            whole.append(p->folderName.endsWith(u'/') ? p->folderName : QString(p->folderName + u'/'));
        }
    }
    auto result = projectExclusions;
    for (const auto &entry : current) {
        const auto inner = entry.chopped(1).contains(u'/') && !projectEntries.contains(entry);
        const auto insideWhole = std::any_of(whole.cbegin(), whole.cend(), [&entry](const QString &folder) {
            return entry.startsWith(folder);
        });
        if (inner && !insideWhole && !result.contains(entry)) {
            result.append(entry);
        }
    }
    return result;
}

QStringList ProjectsModel::innerExclusions(const QString &folderName, const QStringList &relative)
{
    const auto folder = folderName.endsWith(u'/') ? folderName : QString(folderName + u'/');
    QStringList entries;
    for (const auto &entry : relative) {
        if (!entry.isEmpty() && !folderName.isEmpty()) {
            entries.append(folder + entry);
        }
    }
    return entries;
}

QStringList ProjectsModel::excludedFolders(bool everything) const
{
    // The folders of the saved choice, as the list writes them («name/»). One of them is never excluded, also when a
    // project not chosen has a folder with the same name (two projects called alike) or one that holds it.
    QStringList kept;
    if (!everything) {
        for (const auto &name : savedFolderNames()) {
            kept.append(name.endsWith(u'/') ? name : name + u'/');
        }
    }
    QStringList excluded;
    for (const auto &p : _projects) {
        if (p.folderName.isEmpty() || (!everything && _saved.contains(p.id))) {
            continue;
        }
        const auto entry = p.folderName.endsWith(u'/') ? p.folderName : p.folderName + u'/';
        const auto holdsKept = std::any_of(kept.cbegin(), kept.cend(), [&entry](const QString &name) {
            return name.startsWith(entry);
        });
        if (!holdsKept && !excluded.contains(entry)) {
            excluded.append(entry);
        }
    }
    excluded.sort();
    return excluded;
}

int ProjectsModel::projectCount() const
{
    return static_cast<int>(_projects.size());
}

int ProjectsModel::chosenCount() const
{
    return static_cast<int>(_chosen.size());
}

qint64 ProjectsModel::chosenServerBytes() const
{
    qint64 total = 0;
    for (const auto &p : _projects) {
        if (_chosen.contains(p.id) && p.bytes > 0) {
            total += p.bytes;
        }
    }
    return total;
}

qint64 ProjectsModel::chosenLocalBytes() const
{
    qint64 total = 0;
    for (const auto &p : _projects) {
        total += localUsage(p.id).bytes;
    }
    return total;
}

Qt::CheckState ProjectsModel::checkState(qint64 id) const
{
    const auto own = _chosen.contains(id);
    const auto below = descendants(id);
    const auto mixed = std::any_of(below.cbegin(), below.cend(), [this, own](qint64 d) {
        return _chosen.contains(d) != own;
    });
    return mixed ? Qt::PartiallyChecked : own ? Qt::Checked : Qt::Unchecked;
}

void ProjectsModel::allRowsChanged()
{
    // A choice changes the partial checks of its ancestors and the state of its descendants: every row may change.
    const auto lastColumn = ColumnCount - 1;
    if (_shownRoots > 0) {
        Q_EMIT dataChanged(index(0, 0), index(_shownRoots - 1, lastColumn));
    }
    for (auto it = _children.cbegin(); it != _children.cend(); ++it) {
        if (!isShown(it.key())) {
            continue;
        }
        const auto parentIndex = indexOf(it.key(), 0); // a parent index is always of the first column
        Q_EMIT dataChanged(index(0, 0, parentIndex), index(static_cast<int>(it.value().size()) - 1, lastColumn, parentIndex));
    }
}

QModelIndex ProjectsModel::index(int row, int column, const QModelIndex &parent) const
{
    if (column < 0 || column >= ColumnCount || row < 0) {
        return {};
    }
    const auto &siblings = parent.isValid() ? _children.value(qint64(parent.internalId())) : _roots;
    if (row >= (parent.isValid() ? siblings.size() : _shownRoots)) {
        return {};
    }
    return createIndex(row, column, quintptr(siblings.at(row)));
}

QModelIndex ProjectsModel::parent(const QModelIndex &child) const
{
    const auto *p = child.isValid() ? project(qint64(child.internalId())) : nullptr;
    if (!p || !_row.contains(p->parentId) || p->parentId == p->id) {
        return {};
    }
    return indexOf(p->parentId, 0); // a parent index is always of the first column
}

int ProjectsModel::rowCount(const QModelIndex &parent) const
{
    if (parent.column() > 0) {
        return 0;
    }
    return parent.isValid() ? static_cast<int>(_children.value(qint64(parent.internalId())).size()) : _shownRoots;
}

bool ProjectsModel::canFetchMore(const QModelIndex &parent) const
{
    return !parent.isValid() && _shownRoots < _roots.size();
}

void ProjectsModel::fetchMore(const QModelIndex &parent)
{
    if (!canFetchMore(parent)) {
        return;
    }
    const auto more = std::min(static_cast<int>(_roots.size()), _shownRoots + Metrics::projectsPageSize);
    beginInsertRows({}, _shownRoots, more - 1);
    _shownRoots = more;
    endInsertRows();
}

void ProjectsModel::showAll()
{
    while (canFetchMore({})) {
        fetchMore({});
    }
}

QString ProjectsModel::number(qint64 id) const
{
    return _number.value(id);
}

int ProjectsModel::shownRootCount() const
{
    return _shownRoots;
}

QList<qint64> ProjectsModel::allIds() const
{
    QList<qint64> ids;
    std::function<void(const QList<qint64> &)> add = [&](const QList<qint64> &siblings) {
        for (const auto id : siblings) {
            ids.append(id);
            add(_children.value(id));
        }
    };
    add(_roots);
    return ids;
}

bool ProjectsModel::isBusy(qint64 id) const
{
    switch (state(id)) {
    case State::AddedOnSave:
    case State::RemovedOnSave:
        return true;
    case State::Checking:
        return checking(id).value_or(0.0) < 0.0; // nothing noted there: no percentage
    case State::Syncing:
    case State::Removing: {
        const auto t = transfer(id);
        return t.runItems == 0 && (_applied.contains(id) || t.foundItems > 0);
    }
    default:
        return false;
    }
}

bool ProjectsModel::isShown(qint64 id) const
{
    // A project is in the list when its top-level ancestor is among the roots already added.
    const auto *p = project(id);
    // Bounded: parents that point at each other never reach a root.
    for (auto steps = 0; p && _index.contains(p->parentId) && p->parentId != p->id && steps < _projects.size(); ++steps) {
        p = project(p->parentId);
    }
    return p && _row.value(p->id, _shownRoots) < _shownRoots;
}

int ProjectsModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return ColumnCount;
}

QVariant ProjectsModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal) {
        return {};
    }
    if (role == Qt::TextAlignmentRole) {
        const auto right = section == Size || section == OnComputer || section == Pending;
        return QVariant::fromValue(Qt::AlignVCenter | (right ? Qt::AlignRight : Qt::AlignLeft));
    }
    if (role != Qt::DisplayRole) {
        return {};
    }
    switch (section) {
    case Number:
        //: Header of the column with the outline number of each project: 1, 2, 2.1, 2.1.1…
        return tr("No.");
    case Name:
        return tr("Name");
    case Synced:
        return tr("Synced");
    case Size:
        return tr("Size");
    case OnComputer:
        return tr("On this computer");
    case Pending:
        return tr("Pending");
    case Modified:
        return tr("Modified");
    default:
        return {};
    }
}

Qt::ItemFlags ProjectsModel::flags(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }
    auto result = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    if (index.column() == Name) {
        result |= Qt::ItemIsUserCheckable;
    }
    return result;
}

bool ProjectsModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || index.column() != Name || role != Qt::CheckStateRole) {
        return false;
    }
    // A click on a project checks or unchecks it with its children and grandchildren.
    Q_UNUSED(value)
    const auto id = qint64(index.internalId());
    setChosen(id, !_chosen.contains(id));
    return true;
}

QString ProjectsModel::syncingText(const Project &p) const
{
    const auto t = transfer(p.id);
    if (t.runItems > 0 || t.upBytes + t.downBytes > 0) {
        //: %1 is how much of the project is up to date, a percentage with one decimal, for example «97,5»
        return tr("Syncing %1 %").arg(percentText(progress(p.id)));
    }
    if (t.foundItems > 0) {
        //: The sync explores the folders before it transfers; %n is how many items to sync it found so far
        return tr("Exploring… %n found", "", t.foundItems);
    }
    return _exploring ? tr("Exploring…") : tr("Waiting for the sync…");
}

qint64 ProjectsModel::choiceSeconds() const
{
    return _choiceClock.isValid() ? std::chrono::duration_cast<std::chrono::seconds>(_choiceClock.durationElapsed()).count() : 0;
}

QVariant ProjectsModel::displayText(const Project &p, int column) const
{
    const auto dash = u"—"_s;
    const auto inFolder = _chosen.contains(p.id) && _saved.contains(p.id);
    switch (column) {
    case Number:
        return number(p.id);
    case Name:
        return p.name;
    case Synced:
        switch (state(p.id)) {
        case State::NotSynced:
            return tr("Does not sync");
        case State::AddedOnSave:
            //: While the CDE applies the choice; %1 is the seconds since the project was checked, for example «4»
            return tr("Adding… %1 s").arg(choiceSeconds());
        case State::RemovedOnSave:
            //: While the CDE applies the choice; %1 is the seconds since the project was unchecked, for example «4»
            return tr("Removing… %1 s").arg(choiceSeconds());
        case State::Removing:
            if (transfer(p.id).runItems == 0) {
                return tr("Removing…");
            }
            //: %1 is how much of the project's folder has left this computer, a percentage with one decimal, for example «40,0»
            return tr("Removing %1 %").arg(percentText(progress(p.id)));
        case State::Ok:
            return tr("Synced 100 %");
        case State::Checking:
            return checkingText(checking(p.id).value_or(-1.0));
        case State::Syncing:
            return syncingText(p);
        case State::Paused:
            return tr("Paused");
        case State::NotAllSynced:
            //: %n is the number of files or folders of the project that could not be synced because of their name
            return tr("%n not synced", "", transfer(p.id).notSynced);
        case State::Error:
            return tr("With errors");
        }
        return {};
    case Size:
        return p.bytes < 0 ? dash : sizeText(p.bytes);
    case OnComputer:
        return inFolder && _usage.contains(p.folderName) ? sizeText(_usage.value(p.folderName).bytes) : dash;
    case Pending: {
        const auto t = transfer(p.id);
        QStringList parts;
        if (t.upBytes > 0) {
            parts.append(u"↑ "_s + sizeText(t.upBytes));
        }
        if (t.downBytes > 0) {
            parts.append(u"↓ "_s + sizeText(t.downBytes));
        }
        return parts.isEmpty() ? dash : parts.join(u"  "_s);
    }
    case Modified: {
        const auto modified = localUsage(p.id).lastModified;
        return modified.isValid() ? MainWindowUtils::timeText(modified) : dash;
    }
    default:
        return {};
    }
}

QVariant ProjectsModel::sortValue(const Project &p, int column) const
{
    switch (column) {
    case Number:
        return _outlinePosition.value(p.id); // 2 before 10 and 2.1 before 2.10, unlike the text
    case Name:
        return p.name.toLower();
    case Synced:
        return progress(p.id);
    case Size:
        return p.bytes;
    case OnComputer:
        return localUsage(p.id).bytes;
    case Pending: {
        const auto t = transfer(p.id);
        return t.upBytes + t.downBytes;
    }
    case Modified:
        return localUsage(p.id).lastModified;
    default:
        return {};
    }
}

QIcon ProjectsModel::folderIcon(State state) const
{
    static QHash<State, QIcon> cache;
    if (const auto it = cache.constFind(state); it != cache.cend()) {
        return it.value();
    }
    const auto folder = octicon(u"file-directory-fill"_s, folderColor(state));
    QString badgeName;
    QColor badgeColor;
    switch (state) {
    case State::Ok:
        badgeName = u"check-circle-fill"_s;
        badgeColor = Metrics::colorOk;
        break;
    case State::Checking:
        badgeName = u"sync"_s;
        badgeColor = Metrics::colorMuted;
        break;
    case State::Syncing:
        badgeName = u"sync"_s;
        badgeColor = Metrics::colorSync;
        break;
    case State::Paused:
        badgeName = u"pause"_s;
        badgeColor = Metrics::colorPaused;
        break;
    case State::NotAllSynced:
        badgeName = u"alert"_s;
        badgeColor = Metrics::colorBarPaused;
        break;
    case State::Error:
        badgeName = u"x-circle-fill"_s;
        badgeColor = Metrics::colorError;
        break;
    default:
        break;
    }
    const auto icon = MainWindowUtils::withBadge(folder, badgeName, badgeColor);
    cache.insert(state, icon);
    return icon;
}

QVariant ProjectsModel::data(const QModelIndex &index, int role) const
{
    const auto *p = index.isValid() ? project(qint64(index.internalId())) : nullptr;
    if (!p) {
        return {};
    }
    const auto column = index.column();
    switch (role) {
    case Qt::DisplayRole:
        return displayText(*p, column);
    case Qt::CheckStateRole:
        return column == Name ? QVariant(static_cast<int>(checkState(p->id))) : QVariant();
    case Qt::DecorationRole:
        return column == Name ? QVariant::fromValue(folderIcon(state(p->id))) : QVariant();
    case Qt::TextAlignmentRole: {
        const auto right = column == Size || column == OnComputer || column == Pending;
        return QVariant::fromValue(Qt::AlignVCenter | (right ? Qt::AlignRight : Qt::AlignLeft));
    }
    case Qt::ForegroundRole:
        if (column == Number) {
            return QVariant::fromValue(Metrics::colorMuted);
        }
        if (column != Name && displayText(*p, column).toString() == u"—"_s) {
            return QVariant::fromValue(Metrics::colorFaint);
        }
        return {};
    case Qt::ToolTipRole:
        switch (state(p->id)) {
        case State::AddedOnSave:
            return tr("It is being added to your folder");
        case State::RemovedOnSave:
            return tr("It is being removed from your folder");
        case State::NotSynced:
            return tr("Not in your folder");
        case State::Removing:
            return tr("It is leaving your folder");
        case State::Ok:
            return tr("Up to date");
        case State::Checking:
            return tr("Checking for changes since the last sync");
        case State::Syncing:
            return tr("Syncing");
        case State::Paused:
            return tr("Paused");
        case State::NotAllSynced:
            //: %n is the number of files or folders of the project that could not be synced because of their name
            return tr("%n file(s) or folder(s) not synced: the name is not valid on this computer or in the CDE. Rename them in the CDE.",
                      "",
                      transfer(p->id).notSynced);
        case State::Error:
            //: %n is the number of files of the project that could not be synced
            return tr("%n file(s) with errors", "", transfer(p->id).errors);
        }
        return {};
    case IdRole:
        return p->id;
    case StateRole:
        return QVariant::fromValue(state(p->id));
    case ProgressRole:
        return progress(p->id);
    case BusyRole:
        return isBusy(p->id);
    case SortRole:
        return sortValue(*p, column);
    default:
        return {};
    }
}

} // namespace OCC
