/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "projectsynctracker.h"
#include "common/syncjournaldb.h"
#include "folder.h"
#include "mainwindowmetrics.h"
#include "mainwindowutils.h"
#include "progressdispatcher.h"
#include "syncengine.h"

#include <algorithm>

#include <QLoggingCategory>
#include <QSet>
#include <QTimer>

namespace OCC
{

Q_LOGGING_CATEGORY(lcProjectSyncTracker, "nextcloud.gui.mainwindow.projectsynctracker", QtInfoMsg)

namespace
{
// Counts @p path once in the sync folder ("") and in each folder that holds it.
void countInFolders(QHash<QString, int> &under, const QString &path)
{
    under[QString()]++;
    for (auto slash = path.indexOf(u'/'); slash > 0; slash = path.indexOf(u'/', slash + 1)) {
        under[path.left(slash)]++;
    }
}
}

ProjectSyncTracker::ProjectSyncTracker(QObject *parent)
    : QObject(parent)
    , _foundTimer(new QTimer(this))
    , _checkingTimer(new QTimer(this))
    , _checkingShowDelay(MainWindowMetrics::checkingShowDelay)
{
    _foundTimer->setSingleShot(true);
    _foundTimer->setInterval(MainWindowMetrics::foundRefreshDelay);
    connect(_foundTimer, &QTimer::timeout, this, &ProjectSyncTracker::changed);
    _checkingTimer->setSingleShot(true);
    _checkingTimer->setInterval(_checkingShowDelay);
    connect(_checkingTimer, &QTimer::timeout, this, &ProjectSyncTracker::changed);
}

void ProjectSyncTracker::setFolder(Folder *folder)
{
    if (_folder == folder) {
        return;
    }
    if (_folder) {
        disconnect(_folder, nullptr, this, nullptr);
    }
    _folder = folder;
    follow(folder ? &folder->syncEngine() : nullptr, folder ? folder->journalDb() : nullptr);
    if (folder) {
        connect(folder, &Folder::syncPausedChanged, this, &ProjectSyncTracker::changed);
        connect(folder, &Folder::syncStateChange, this, &ProjectSyncTracker::changed);
    }
}

void ProjectSyncTracker::follow(SyncEngine *engine, SyncJournalDb *journal)
{
    if (_engine) {
        disconnect(_engine, nullptr, this, nullptr);
    }
    _engine = engine;
    _journal = journal;
    reset();
    if (!engine) {
        return;
    }
    // Not SyncEngine::started: that comes once the search for changes is over, right before the transfers.
    connect(engine, &SyncEngine::itemDiscovered, this, &ProjectSyncTracker::discover);
    connect(engine, &SyncEngine::aboutToPropagate, this, &ProjectSyncTracker::addPending);
    connect(engine, &SyncEngine::itemCompleted, this, [this](const SyncFileItemPtr &item) {
        complete(item);
    });
    connect(engine, &SyncEngine::transmissionProgress, this, &ProjectSyncTracker::progress);
    connect(engine, &SyncEngine::finished, this, &ProjectSyncTracker::finish);
}

QHash<QString, ProjectsModel::Transfer> ProjectSyncTracker::transfers() const
{
    return _transfers;
}

QMap<QString, QString> ProjectSyncTracker::notSynced() const
{
    return _notSynced;
}

bool ProjectSyncTracker::exploring() const
{
    return _exploring;
}

std::optional<double> ProjectSyncTracker::checkingProgress(const QString &path, bool isFolder) const
{
    if (awaitingFirstSearch()) {
        return -1.0;
    }
    if (!checkingShown() || (!path.isEmpty() && _checked.contains(path))) {
        return std::nullopt;
    }
    const auto known = _knownUnder.value(path);
    if (!isFolder || known <= 0) {
        return -1.0;
    }
    return std::min(double(_checkedUnder.value(path)) * MainWindowMetrics::percentFull / double(known), MainWindowMetrics::checkingPercentCap);
}

void ProjectSyncTracker::setCheckingShowDelay(std::chrono::milliseconds delay)
{
    _checkingShowDelay = delay;
    _checkingTimer->setInterval(delay);
}

bool ProjectSyncTracker::checkingShown() const
{
    return _checkingClock.isValid() && (!_searchedThisSession || _checkingClock.durationElapsed() >= _checkingShowDelay);
}

bool ProjectSyncTracker::awaitingFirstSearch() const
{
    if (!_engine || _searchedThisSession || _checkingClock.isValid()) {
        return false;
    }
    // The window may be opened after the first sync of the session, or with the sync paused: no search is coming.
    if (_folder) {
        const auto status = _folder->syncResult().status();
        const auto searched = status == SyncResult::Success || status == SyncResult::Problem || status == SyncResult::Error || status == SyncResult::SetupError;
        return !_folder->syncPaused() && !searched;
    }
    return true;
}

ProjectsModel::Transfer ProjectSyncTracker::transferUnder(const QString &path) const
{
    ProjectsModel::Transfer total;
    const auto inside = QString(path + u'/');
    for (const auto &file : _found) {
        if (file == path || file.startsWith(inside)) {
            total.foundItems++;
        }
    }
    for (auto it = _run.cbegin(); it != _run.cend(); ++it) {
        if (it.key() != path && !it.key().startsWith(inside)) {
            continue;
        }
        total.runItems++;
        total.runBytes += it.value();
        if (const auto pending = _pending.constFind(it.key()); pending != _pending.cend()) {
            total.itemsLeft++;
            (pending->up ? total.upBytes : total.downBytes) += pending->bytes;
            total.movingBytes += _moving.value(it.key());
        }
    }
    return total;
}

bool ProjectSyncTracker::transfersContent(const SyncFileItem &item)
{
    if (item.isDirectory() || item._type == ItemTypeVirtualFile || item._direction == SyncFileItem::None) {
        return false;
    }
    switch (item._instruction) {
    case CSYNC_INSTRUCTION_NEW:
    case CSYNC_INSTRUCTION_SYNC:
    case CSYNC_INSTRUCTION_CONFLICT:
    case CSYNC_INSTRUCTION_TYPE_CHANGE:
        return true;
    default:
        return false;
    }
}

bool ProjectSyncTracker::countsInRun(const SyncFileItem &item)
{
    switch (item._instruction) {
    case CSYNC_INSTRUCTION_NONE:
    case CSYNC_INSTRUCTION_IGNORE:
    case CSYNC_INSTRUCTION_UPDATE_METADATA:
        return false;
    default:
        return item._direction != SyncFileItem::None;
    }
}

bool ProjectSyncTracker::failedForItsName(const SyncFileItem &item)
{
    return item._status == SyncFileItem::FileNameInvalid || item._status == SyncFileItem::FileNameInvalidOnServer
        || item._status == SyncFileItem::FileNameClash;
}

void ProjectSyncTracker::start()
{
    startWith(knownPaths());
}

void ProjectSyncTracker::startWith(const QStringList &knownPaths)
{
    _exploring = true;
    _found.clear();
    for (auto &total : _transfers) {
        total.foundItems = 0;
    }
    stopChecking();
    for (const auto &path : knownPaths) {
        countInFolders(_knownUnder, path);
    }
    _checkingClock.start();
    _checkingTimer->start();
    Q_EMIT changed();
}

QStringList ProjectSyncTracker::knownPaths() const
{
    QStringList paths;
    if (_journal && !_journal->getFilesBelowPath({}, [&paths](const SyncJournalFileRecord &record) {
            paths.append(record.path());
        })) {
        qCWarning(lcProjectSyncTracker) << "Could not read what the last sync noted: the search shows no percentage";
    }
    return paths;
}

void ProjectSyncTracker::markChecked(const QString &path)
{
    _checked.insert(path);
    countInFolders(_checkedUnder, path);
}

void ProjectSyncTracker::stopChecking()
{
    _checkingTimer->stop();
    _checkingClock.invalidate();
    _checked.clear();
    _knownUnder.clear();
    _checkedUnder.clear();
}

void ProjectSyncTracker::discover(const SyncFileItemPtr &item)
{
    if (!_exploring || !item) {
        return;
    }
    if (!_checked.contains(item->_file)) {
        markChecked(item->_file);
        if (checkingShown() && !_foundTimer->isActive()) {
            _foundTimer->start();
        }
    }
    if (!countsInRun(*item) || _found.contains(item->_file)) {
        return;
    }
    const auto project = MainWindowUtils::projectFolderOf(item->_file);
    if (project.isEmpty()) {
        return;
    }
    _found.insert(item->_file);
    _transfers[project].foundItems++;
    if (!_foundTimer->isActive()) {
        _foundTimer->start();
    }
}

void ProjectSyncTracker::addPending(const SyncFileItemVector &items)
{
    // A new run: what the previous one left, its errors and what it did not sync, no longer apply.
    _exploring = false;
    _searchedThisSession = true;
    stopChecking();
    _found.clear();
    _foundTimer->stop();
    _run.clear();
    _pending.clear();
    _moving.clear();
    _transfers.clear();
    _notSynced.clear();
    for (const auto &item : items) {
        if (!item || !countsInRun(*item)) {
            continue;
        }
        const auto project = MainWindowUtils::projectFolderOf(item->_file);
        if (project.isEmpty()) {
            continue;
        }
        const auto up = item->_direction == SyncFileItem::Up;
        const auto bytes = transfersContent(*item) ? item->_size : 0;
        _run.insert(item->_file, bytes);
        _pending.insert(item->_file, {project, bytes, up});
        auto &total = _transfers[project];
        (up ? total.upBytes : total.downBytes) += bytes;
        total.runBytes += bytes;
        total.itemsLeft++;
        total.runItems++;
    }
    Q_EMIT changed();
}

void ProjectSyncTracker::complete(const SyncFileItemPtr &item)
{
    if (!item) {
        return;
    }
    auto changedAny = false;
    if (const auto it = _pending.constFind(item->_file); it != _pending.cend()) {
        auto &total = _transfers[it->project];
        auto &bytes = it->up ? total.upBytes : total.downBytes;
        bytes = std::max<qint64>(0, bytes - it->bytes);
        total.itemsLeft = std::max(0, total.itemsLeft - 1);
        const auto project = it->project;
        _pending.erase(it);
        if (_moving.remove(item->_file)) {
            sumMoving(project);
        }
        changedAny = true;
    }
    if (item->hasErrorStatus()) {
        const auto project = MainWindowUtils::projectFolderOf(item->_file);
        if (!project.isEmpty()) {
            if (failedForItsName(*item)) {
                _transfers[project].notSynced++;
                _notSynced.insert(item->_file, item->_errorString);
            } else {
                _transfers[project].errors++;
            }
            changedAny = true;
        }
    }
    if (changedAny) {
        Q_EMIT changed();
    }
}

void ProjectSyncTracker::progress(const ProgressInfo &info)
{
    // The engine says it is searching for changes (once per folder it searches): the first time, the run starts.
    if (info.status() == ProgressInfo::Discovery) {
        if (!_exploring) {
            start();
        }
        return;
    }
    QSet<QString> touched;
    for (const auto &current : info._currentItems) {
        const auto file = current._item._file;
        const auto it = _pending.constFind(file);
        if (it == _pending.cend() || it->bytes <= 0) {
            continue;
        }
        const auto done = std::clamp<qint64>(current._progress.completed(), 0, it->bytes);
        if (_moving.value(file, -1) != done) {
            _moving.insert(file, done);
            touched.insert(it->project);
        }
    }
    for (const auto &project : std::as_const(touched)) {
        sumMoving(project);
    }
    if (!touched.isEmpty()) {
        Q_EMIT changed();
    }
}

void ProjectSyncTracker::sumMoving(const QString &project)
{
    qint64 sum = 0;
    for (auto it = _moving.cbegin(); it != _moving.cend(); ++it) {
        if (_pending.value(it.key()).project == project) {
            sum += it.value();
        }
    }
    _transfers[project].movingBytes = sum;
}

void ProjectSyncTracker::finish(bool success)
{
    _exploring = false;
    _searchedThisSession = true; // also when it failed: what was known before is shown again, not «Checking» for ever
    stopChecking();
    _found.clear();
    _foundTimer->stop();
    _run.clear();
    _pending.clear();
    _moving.clear();
    // A run that ended well stays complete (100 %) until the next one; one that failed drops what it did not transfer.
    // The errors and what was not synced stay either way.
    for (auto it = _transfers.begin(); it != _transfers.end();) {
        const auto complete = success && it->runItems > 0;
        *it = complete ? ProjectsModel::Transfer{.errors = it->errors, .runBytes = it->runBytes, .runItems = it->runItems, .notSynced = it->notSynced}
                       : ProjectsModel::Transfer{.errors = it->errors, .notSynced = it->notSynced};
        it = complete || it->errors > 0 || it->notSynced > 0 ? std::next(it) : _transfers.erase(it);
    }
    Q_EMIT changed();
    Q_EMIT runEnded(success);
}

void ProjectSyncTracker::reset()
{
    _exploring = false;
    _searchedThisSession = false;
    stopChecking();
    _found.clear();
    _foundTimer->stop();
    _run.clear();
    _pending.clear();
    _moving.clear();
    _transfers.clear();
    _notSynced.clear();
    Q_EMIT changed();
}

} // namespace OCC
