/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "projectfilestab.h"
#include "account.h"
#include "accountstate.h"
#include "common/syncjournaldb.h"
#include "common/utility.h"
#include "fileactivitymodel.h"
#include "filedetailpanel.h"
#include "folder.h"
#include "folderman.h"
#include "guiutility.h"
#include "mainwindowmetrics.h"
#include "mainwindowutils.h"
#include "networkjobs.h"
#include "projectsmodel.h"
#include "projectsynctracker.h"
#include "syncedbardelegate.h"
#include "syncengine.h"
#include "syncfilestatustracker.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLoggingCategory>
#include <QNetworkReply>
#include <QTimer>
#include <QTreeView>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>
#include <memory>
#include <utility>

using namespace Qt::StringLiterals;

namespace OCC
{

Q_LOGGING_CATEGORY(lcProjectFilesTab, "nextcloud.gui.projectfilestab", QtInfoMsg)

namespace Metrics = MainWindowMetrics;

ProjectFilesTab::ProjectFilesTab(const ProjectsModel *projects, const ProjectSyncTracker *tracker, const FileActivityModel *activity, QWidget *parent)
    : QWidget(parent)
    , _projects(projects)
    , _tracker(tracker)
    , _activity(activity)
    , _model(new ProjectFilesModel(this))
    , _view(new QTreeView(this))
    , _message(new QLabel(this))
    , _refreshTimer(new QTimer(this))
    , _slowTimer(new QTimer(this))
    , _detail(new FileDetailPanel(this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(Metrics::panelSpacing, Metrics::panelSpacing, Metrics::panelSpacing, Metrics::panelSpacing);
    layout->setSpacing(Metrics::panelSpacing);
    _message->setWordWrap(true);
    _message->setTextFormat(Qt::RichText);
    layout->addWidget(_message);
    auto *body = new QHBoxLayout;
    body->setSpacing(Metrics::panelSpacing);
    body->addWidget(_view, 1);
    body->addWidget(_detail);
    layout->addLayout(body, 1);

    _model->setStateProvider([this](const QString &path, bool isFolder) {
        return stateOf(path, isFolder);
    });
    _view->setModel(_model);
    _view->setTreePosition(ProjectFilesModel::Name);
    _view->setItemDelegateForColumn(ProjectFilesModel::Synced, new SyncedBarDelegate(_view));
    _view->setUniformRowHeights(true);
    _view->setAlternatingRowColors(true);
    _view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    _view->setSelectionBehavior(QAbstractItemView::SelectRows);
    _view->setTextElideMode(Qt::ElideRight);
    _view->setExpandsOnDoubleClick(true);
    auto *header = _view->header();
    header->resizeSection(ProjectFilesModel::Number, Metrics::projectsNumberWidth);
    header->resizeSection(ProjectFilesModel::Synced, Metrics::projectsSyncedWidth);
    header->resizeSection(ProjectFilesModel::Version, Metrics::filesVersionWidth);
    header->resizeSection(ProjectFilesModel::Size, Metrics::projectsSizeWidth);
    header->resizeSection(ProjectFilesModel::Modified, Metrics::projectsModifiedWidth);
    MainWindowUtils::keepColumnWidths(header, ProjectFilesModel::Name, Metrics::filesNameWidth, u"projectFiles"_s);

    _refreshTimer->setSingleShot(true);
    _refreshTimer->setInterval(Metrics::filesRefreshDelay);
    connect(_refreshTimer, &QTimer::timeout, this, &ProjectFilesTab::refresh);
    _slowTimer->setSingleShot(true);
    _slowTimer->setInterval(Metrics::filesSlowListing);
    connect(_slowTimer, &QTimer::timeout, this, &ProjectFilesTab::showMessage);

    connect(_model, &ProjectFilesModel::listingRequested, this, [this](const QString &folderPath) {
        list(folderPath);
    });
    connect(_model, &QAbstractItemModel::rowsInserted, this, [this](const QModelIndex &parent) {
        if (!parent.isValid()) {
            showMessage();
            Q_EMIT itemCountChanged();
        }
    });
    connect(_view, &QTreeView::doubleClicked, this, &ProjectFilesTab::openItem);
    connect(_model, &ProjectFilesModel::checkRequested, this, &ProjectFilesTab::setChecked);
    // An opened folder lists its own folders ahead.
    connect(_view, &QTreeView::expanded, this, [this](const QModelIndex &index) {
        _model->prefetchChildren(index.siblingAtColumn(ProjectFilesModel::Number), Metrics::filesPrefetchFolders);
    });
    connect(_view->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &ProjectFilesTab::refreshDetail);
    connect(_view->selectionModel(), &QItemSelectionModel::selectionChanged, this, &ProjectFilesTab::refreshDetail);
    connect(_model, &QAbstractItemModel::modelReset, this, &ProjectFilesTab::refreshDetail);
    connect(_detail, &FileDetailPanel::showRequested, this, [this] {
        // A file inside a folder on demand that was never opened is not on the disk yet: its nearest folder is shown.
        if (_folder && selectedIndex().isValid()) {
            _showInFileManager(MainWindowUtils::nearestExisting(_folder->path(), _model->pathOf(selectedIndex())));
        }
    });
    connect(_message, &QLabel::linkActivated, this, [this] {
        _rootError.clear();
        list(_model->rootPath());
    });

    // The states follow the sync, the activity of the files and the choice of projects.
    for (const auto signal : {&QAbstractItemModel::rowsInserted, &QAbstractItemModel::rowsRemoved}) {
        connect(_activity, signal, this, &ProjectFilesTab::scheduleRefresh);
    }
    connect(_activity, &QAbstractItemModel::dataChanged, this, &ProjectFilesTab::scheduleRefresh);
    connect(_activity, &QAbstractItemModel::modelReset, this, &ProjectFilesTab::scheduleRefresh);
    connect(_projects, &ProjectsModel::projectsChanged, this, [this] {
        scheduleRefresh();
        Q_EMIT titleChanged();
        relistIfStale(false);
    });
    connect(_projects, &QAbstractItemModel::dataChanged, this, &ProjectFilesTab::titleChanged);
    if (_tracker) {
        connect(_tracker, &ProjectSyncTracker::changed, this, &ProjectFilesTab::scheduleRefresh);
    }

    showMessage();
}

void ProjectFilesTab::setFolder(Folder *folder)
{
    if (_folder == folder) {
        return;
    }
    if (_folder) {
        disconnect(&_folder->syncEngine(), nullptr, this, nullptr);
        disconnect(&_folder->syncEngine().syncFileStatusTracker(), nullptr, this, nullptr);
    }
    _folder = folder;
    if (folder) {
        // What a run brings (a new item, one deleted or moved, a new version of a file) is asked for again in the
        // folders already listed; a move changes the folder it leaves too.
        connect(&folder->syncEngine(), &SyncEngine::itemCompleted, this, [this](const SyncFileItemPtr &item) {
            const auto root = _model->rootPath();
            for (const auto &path : {item->_file, item->destination()}) {
                const auto parent = path.section(u'/', 0, -2);
                if (!root.isEmpty() && (parent == root || parent.startsWith(QString(root + u'/')))) {
                    _changedFolders.insert(parent);
                }
            }
        });
        connect(&folder->syncEngine(), &SyncEngine::finished, this, [this] {
            scheduleRefresh();
            relistIfStale(true);
            for (const auto &changed : std::exchange(_changedFolders, {})) {
                if (_model->isLoaded(changed)) {
                    list(changed, true);
                }
            }
        });
        connect(&folder->syncEngine().syncFileStatusTracker(), &SyncFileStatusTracker::fileStatusChanged, this, &ProjectFilesTab::scheduleRefresh);
    }
    // Another account: what was listed belongs to the previous one.
    const auto id = _projectId;
    _projectId = 0;
    showProject(id);
}

void ProjectFilesTab::showProject(qint64 id)
{
    const auto *p = _projects->project(id);
    const auto root = p ? p->folderName : QString();
    if (id == _projectId && root == _model->rootPath()) {
        return;
    }
    abortListings(_jobs); // the listings of the previous project
    _changedFolders.clear();
    _wanted.clear();
    _rootError.clear();
    _rootMissing = false;
    _folderError.clear();
    _listedChecked = p && _projects->isSaved(id);
    _projectId = p ? id : 0;
    refresh(); // the selective sync list of the new project
    _model->setRoot(root);
    if (!root.isEmpty()) {
        _model->fetchMore({});
    }
    showMessage();
    Q_EMIT titleChanged();
    Q_EMIT itemCountChanged();
}

bool ProjectFilesTab::needsRelisting(bool afterSync, bool failed, bool checked, bool folderChanged, bool checkedChanged)
{
    // After a sync run, only a checked project whose folder could not be read: the CDE may have just made it.
    return afterSync ? failed && checked : failed || folderChanged || checkedChanged;
}

void ProjectFilesTab::abortListings(QHash<QString, QPointer<LsColJob>> &jobs)
{
    // Taken out first: an aborted listing ends while it is aborted and removes itself from the tab's listings.
    const auto aborted = std::exchange(jobs, {});
    for (const auto &job : aborted) {
        if (job && job->reply()) {
            job->reply()->abort();
        }
    }
}

QString ProjectFilesTab::loadingMessage(std::chrono::milliseconds elapsed)
{
    if (elapsed < Metrics::filesSlowListing) {
        return tr("Loading the contents of the project…");
    }
    return tr("Loading the contents of the project… The CDE has not answered yet: the connection may be busy with the sync in progress.");
}

void ProjectFilesTab::relistIfStale(bool afterSync)
{
    // The CDE puts a project's folder in the account's files only while it is checked: what was asked before
    // checking it (or with another folder name) says nothing of what there is now.
    const auto *p = _projects->project(_projectId);
    if (!p || !_jobs.isEmpty()) {
        return;
    }
    const auto checked = _projects->isSaved(_projectId);
    if (needsRelisting(afterSync, _rootMissing || !_rootError.isEmpty(), checked, p->folderName != _model->rootPath(), checked != _listedChecked)) {
        const auto id = _projectId;
        _projectId = 0;
        showProject(id);
    }
}

qint64 ProjectFilesTab::projectId() const
{
    return _projectId;
}

QString ProjectFilesTab::fullTitle() const
{
    const auto *p = _projects->project(_projectId);
    //: The title of the tab with the contents of a project. %1 is its outline number, «3.1»; %2 its name
    return p ? tr("%1 · %2").arg(_projects->number(_projectId), p->name) : QString();
}

QString ProjectFilesTab::title() const
{
    const auto full = fullTitle();
    if (full.isEmpty()) {
        return tr("Files");
    }
    return full.size() > Metrics::filesTabTitleLength ? QString(full.left(Metrics::filesTabTitleLength - 1) + u'…') : full;
}

QString ProjectFilesTab::toolTip() const
{
    const auto full = fullTitle();
    return full.isEmpty() ? tr("Select a project in «Projects» to see its contents") : full;
}

QIcon ProjectFilesTab::icon() const
{
    const auto index = _projects->indexOf(_projectId);
    const auto icon = index.isValid() ? index.data(Qt::DecorationRole).value<QIcon>() : QIcon();
    return icon.isNull() ? MainWindowUtils::octicon(u"file-directory"_s, Metrics::colorText) : icon;
}

int ProjectFilesTab::itemCount() const
{
    return _model->rootEntryCount();
}

void ProjectFilesTab::list(const QString &folderPath, bool update)
{
    auto *f = _folder.data();
    if (update && (!f || _jobs.value(folderPath))) {
        return;
    }
    if (!f || folderPath.isEmpty() || _jobs.value(folderPath)) {
        _model->setFailed(folderPath);
        showMessage();
        return;
    }
    const auto account = f->accountState()->account();
    const auto root = _model->rootPath();
    QString folderHref;
    LsColJob *job = nullptr;
    if (_projects->isSaved(_projectId)) {
        // The folder of the account (usually «/») and the folder inside it.
        // QString(…): with QStringBuilder, «auto» would keep an expression that points to temporaries already gone.
        const auto remote = QString(Utility::trailingSlashPath(f->remotePath()).mid(1) + folderPath);
        folderHref = QString(Utility::trailingSlashPath(account->davUrl().path()) + remote);
        job = new LsColJob(account, remote);
    } else {
        // Not in the account's files: the CDE lists it to be explored, the same tree it would have there.
        const auto inside = folderPath == root ? QString() : folderPath.mid(root.size() + 1);
        const auto url = Utility::concatUrlPath(account->url(), QString(explorePath(account->davUser(), _projectId) + u'/' + inside));
        folderHref = url.path();
        job = new LsColJob(account, url);
    }
    job->setProperties({"resourcetype", "getcontentlength", "getlastmodified", "http://owncloud.org/ns:size", ProjectFilesModel::versionProperty});
    auto entries = std::make_shared<QList<ProjectFilesModel::Entry>>();
    connect(job, &LsColJob::directoryListingIterated, this, [entries, folderHref](const QString &href, const QMap<QString, QString> &properties) {
        const auto name = ProjectFilesModel::childName(href, folderHref);
        if (!name.isEmpty()) {
            entries->append(ProjectFilesModel::entryFromDav(name, properties));
        }
    });
    connect(job, &LsColJob::finishedWithoutError, this, [this, entries, folderPath, root, update] {
        _jobs.remove(folderPath);
        if (root != _model->rootPath()) {
            return; // another project was selected meanwhile
        }
        if (update) {
            _model->updateEntries(folderPath, ownEntries(folderPath, *entries));
            Q_EMIT itemCountChanged();
            return;
        }
        _model->setEntries(folderPath, ownEntries(folderPath, *entries));
        if (folderPath == root) {
            _model->prefetchChildren({}, Metrics::filesPrefetchFolders); // one level ahead, so that they open at once
        }
        showMessage();
        Q_EMIT itemCountChanged();
    });
    connect(job, &LsColJob::finishedWithError, this, [this, folderPath, root, update](QNetworkReply *reply) {
        _jobs.remove(folderPath);
        if (root != _model->rootPath() || update) {
            return; // an update that failed leaves what was shown
        }
        // The CDE has no folder for the project (not ready yet; or, explored, one this person cannot enter): not an error.
        if (folderPath == root && reply && reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == Metrics::httpNotFound) {
            _rootMissing = true;
            _model->setEntries(folderPath, {});
            showMessage();
            Q_EMIT itemCountChanged();
            return;
        }
        auto reason = reply ? reply->errorString() : QString();
        if (reason.isEmpty()) {
            reason = tr("no answer");
        }
        if (folderPath == root) {
            _model->setFailed(folderPath);
            _rootError = reason;
        } else {
            // A folder inside: it shows empty (no arrow left open with nothing under it), and the message says why.
            _model->setEntries(folderPath, {});
            //: %1 is the name of a folder inside the project, %2 the reason given by the connection, for example «Not Found»
            _folderError = tr("Could not open «%1» (%2).").arg(folderPath.section(u'/', -1), reason);
        }
        showMessage();
    });
    _jobs.insert(folderPath, job);
    if (folderPath == root && !update) {
        _rootListing.start();
        _slowTimer->start();
    }
    job->start();
    showMessage();
}

QList<ProjectFilesModel::Entry> ProjectFilesTab::ownEntries(const QString &folderPath, const QList<ProjectFilesModel::Entry> &entries) const
{
    // A subproject whose folder is inside its parent's is shown in «Projects», not here.
    QList<ProjectFilesModel::Entry> kept;
    for (const auto &entry : entries) {
        const auto owner = entry.isFolder ? _projects->projectForPath(QString(folderPath + u'/' + entry.name)) : _projectId;
        if (owner == _projectId || owner == 0) {
            kept.append(entry);
        }
    }
    return kept;
}

Qt::CheckState ProjectFilesTab::checkStateIn(const QStringList &blackList, const QString &path, bool isFolder)
{
    if (SyncJournalDb::findPathInSelectiveSyncList(blackList, path)) {
        return Qt::Unchecked;
    }
    const auto inside = QString(path + u'/');
    const auto partly = isFolder && std::any_of(blackList.cbegin(), blackList.cend(), [&inside](const QString &excluded) {
                            return excluded.startsWith(inside);
                        });
    return partly ? Qt::PartiallyChecked : Qt::Checked;
}

ProjectFilesModel::Status ProjectFilesTab::stateOf(const QString &path, bool isFolder) const
{
    auto status = syncStateOf(path, isFolder);
    if (!_folder || _projectId == 0) {
        return status; // no check box without an account
    }
    if (!_projects->isSaved(_projectId)) {
        // A project that does not sync: nothing is checked until the person checks what is to sync.
        status.checkable = true;
        status.check = wantedState(_wanted, path, isFolder);
        return status;
    }
    // Inside a folder that does not sync, nothing can be checked: the folder first.
    status.checkable = !SyncJournalDb::findPathInSelectiveSyncList(_blackList, path.section(u'/', 0, -2));
    status.check = checkStateIn(_blackList, path, isFolder);
    return status;
}

namespace
{
// @p path is @p item or inside it.
bool isWithin(const QString &path, const QString &item)
{
    return path == item || path.startsWith(QString(item + u'/'));
}
}

QStringList ProjectFilesTab::withWanted(QStringList wanted, const QString &path, bool checked, const ChildPaths &children)
{
    const auto holder = std::find_if(wanted.cbegin(), wanted.cend(), [&path](const QString &item) {
        return path != item && isWithin(path, item);
    });
    const auto holderPath = holder == wanted.cend() ? QString() : *holder;
    wanted.removeIf([&path](const QString &item) {
        return isWithin(item, path);
    });
    if (checked) {
        if (holderPath.isEmpty()) {
            wanted.append(path);
        }
        return wanted;
    }
    if (holderPath.isEmpty()) {
        return wanted;
    }
    // Unchecked inside a checked folder: the folder gives way to the rest of what it holds, down to @p path.
    wanted.removeAll(holderPath);
    auto folder = holderPath;
    while (folder != path) {
        QString next;
        for (const auto &child : children(folder)) {
            if (isWithin(path, child)) {
                next = child;
            } else {
                wanted.append(child);
            }
        }
        if (next.isEmpty()) {
            break; // not listed: nothing more is known of it
        }
        folder = next;
    }
    return wanted;
}

Qt::CheckState ProjectFilesTab::wantedState(const QStringList &wanted, const QString &path, bool isFolder)
{
    if (std::any_of(wanted.cbegin(), wanted.cend(), [&path](const QString &item) {
            return isWithin(path, item);
        })) {
        return Qt::Checked;
    }
    const auto inside = QString(path + u'/');
    const auto partly = isFolder && std::any_of(wanted.cbegin(), wanted.cend(), [&inside](const QString &item) {
                            return item.startsWith(inside);
                        });
    return partly ? Qt::PartiallyChecked : Qt::Unchecked;
}

QStringList ProjectFilesTab::exclusionsFor(const QStringList &wanted, const QString &root, const ChildPaths &children)
{
    QStringList excluded;
    std::function<void(const QString &)> visit = [&](const QString &folder) {
        for (const auto &child : children(folder)) {
            if (wantedState(wanted, child, true) == Qt::Checked) {
                continue;
            }
            if (wantedState(wanted, child, true) == Qt::PartiallyChecked) {
                visit(child);
            } else {
                excluded.append(QString(child + u'/'));
            }
        }
    };
    visit(root);
    return excluded;
}

QString ProjectFilesTab::explorePath(const QString &davUser, qint64 id)
{
    return u"remote.php/dav/cmdc-explorar/%1/%2"_s.arg(davUser).arg(id);
}

QStringList ProjectFilesTab::withChecked(QStringList list, const QString &path, bool checked)
{
    const auto entry = QString(path + u'/');
    list.removeIf([&entry](const QString &excluded) {
        return excluded.startsWith(entry);
    });
    if (!checked) {
        list.append(entry);
    }
    return list;
}

QStringList ProjectFilesTab::relativeTo(const QStringList &list, const QString &root)
{
    const auto inside = QString(root + u'/');
    QStringList relative;
    for (const auto &entry : list) {
        if (entry.startsWith(inside) && entry.size() > inside.size()) {
            relative.append(entry.mid(inside.size()));
        }
    }
    return relative;
}

ProjectFilesModel::Status ProjectFilesTab::syncStateOf(const QString &path, bool isFolder) const
{
    using State = ProjectFilesModel::State;
    if (!_folder || !_projects->isSaved(_projectId) || SyncJournalDb::findPathInSelectiveSyncList(_blackList, path)) {
        return {};
    }
    // What the sync is doing with it: being transferred, failed or in conflict (for a folder, anything inside it).
    // How far the current run has gone with it (for a folder, with everything inside): -1 when it has nothing there.
    const auto run = _tracker ? _tracker->transferUnder(path) : ProjectsModel::Transfer{};
    const auto runProgress = ProjectsModel::progressOf(run);
    ProjectFilesModel::Status worst;
    const auto inside = QString(path + u'/');
    for (const auto &activity : _activity->activities()) {
        if (activity.path != path && !(isFolder && activity.path.startsWith(inside))) {
            continue;
        }
        switch (activity.status) {
        case FileActivity::Status::Error:
            return {.state = State::Error, .message = activity.message};
        case FileActivity::Status::Conflict:
            worst = {.state = State::Conflict, .message = activity.message};
            break;
        case FileActivity::Status::InProgress:
            if (worst.state != State::Conflict) {
                // Not in the sync run: a file opened in the Explorer, downloaded on its own.
                worst = runProgress >= 0.0 ? ProjectFilesModel::Status{.state = State::Syncing, .progress = runProgress}
                                           : ProjectFilesModel::Status{.state = State::Syncing,
                                                                       .progress = activity.progress,
                                                                       .downloading = activity.action == FileActivity::Action::Download};
            }
            break;
        case FileActivity::Status::Done:
            break;
        }
    }
    if (worst.state != State::NotSynced) {
        return worst;
    }
    if (run.itemsLeft > 0) {
        return {.state = State::Syncing, .progress = runProgress};
    }
    // Until the search for changes has checked it, what the last sync left is not known to be up to date.
    if (const auto checking = _tracker && !_folder->syncPaused() ? _tracker->checkingProgress(path, isFolder) : std::nullopt) {
        return {.state = State::Checking, .progress = *checking};
    }
    if (run.foundItems > 0) {
        return {.state = State::Syncing}; // found while the run explores: pending
    }
    switch (_folder->syncEngine().syncFileStatusTracker().fileStatus(path).tag()) {
    case SyncFileStatus::StatusSync:
        return {.state = State::Syncing, .progress = runProgress};
    case SyncFileStatus::StatusError:
        return {.state = State::Error};
    case SyncFileStatus::StatusExcluded:
        return {};
    default:
        break;
    }
    SyncJournalFileRecord record;
    if (_folder->journalDb()->getFileRecord(path, &record) && record.isValid()) {
        return {.state = record.isVirtualFile() ? State::CloudOnly : State::Synced};
    }
    // Not in the journal: inside a folder on demand, whose files are only noted when it is opened on this computer.
    return {.state = State::CloudOnly};
}

void ProjectFilesTab::scheduleRefresh()
{
    if (_projectId != 0) {
        _refreshTimer->start();
    }
}

void ProjectFilesTab::refresh()
{
    _refreshTimer->stop();
    _blackList.clear();
    if (_folder) {
        auto ok = false;
        _blackList = _folder->journalDb()->getSelectiveSyncList(SyncJournalDb::SelectiveSyncBlackList, &ok);
        _blackList.sort();
    }
    _model->refreshStates();
    showMessage();
    refreshDetail();
}

void ProjectFilesTab::setChecked(const QString &path, bool isFolder, bool checked)
{
    auto *f = _folder.data();
    if (!f || _projectId == 0) {
        return;
    }
    if (!_projects->isSaved(_projectId)) {
        // The project syncs at once with what is checked; the rest is left out. Unchecked while the choice is on its
        // way to the CDE, the newest checks are the ones applied.
        const auto children = [this](const QString &folderPath) {
            return _model->childPaths(folderPath);
        };
        _wanted = withWanted(_wanted, path, checked, children);
        refresh();
        const auto root = _model->rootPath();
        Q_EMIT syncChosenRequested(_projectId, relativeTo(exclusionsFor(_wanted, root, children), root));
        return;
    }
    // As the projects themselves (ProjectsTab::applyExclusions): the selective sync list of the folder, which takes
    // files as well as folders («path/»). An item left out goes from this computer unless it was changed here.
    auto *journal = f->journalDb();
    auto ok = false;
    const auto list = journal->getSelectiveSyncList(SyncJournalDb::SelectiveSyncBlackList, &ok);
    if (!ok) {
        qCWarning(lcProjectFilesTab) << "Could not read the selective sync list";
        return;
    }
    journal->setSelectiveSyncList(SyncJournalDb::SelectiveSyncBlackList, withChecked(list, path, checked));
    if (f->isBusy()) {
        f->slotTerminateSync();
    }
    // The folder that holds a file is looked at again, as a folder itself is.
    const auto folder = isFolder ? path : path.section(u'/', 0, -2);
    journal->schedulePathForRemoteDiscovery(folder);
    f->schedulePathForLocalDiscovery(folder);
    FolderMan::instance()->scheduleFolderForImmediateSync(f);
    refresh();
}

QModelIndex ProjectFilesTab::selectedIndex() const
{
    // The selected row (a click, the keyboard or a screen reader), or the current one.
    const auto rows = _view->selectionModel()->selectedRows(ProjectFilesModel::Name);
    return rows.isEmpty() ? _view->currentIndex() : rows.first();
}

void ProjectFilesTab::refreshDetail()
{
    const auto index = selectedIndex();
    if (!index.isValid() || _model->rootPath().isEmpty()) {
        _detail->clear();
        return;
    }
    const auto entry = _model->entryOf(index);
    FileDetailPanel::Item item;
    item.name = entry.name;
    item.icon = index.siblingAtColumn(ProjectFilesModel::Name).data(Qt::DecorationRole).value<QIcon>();
    item.isFolder = entry.isFolder;
    item.inFolder = _folder && _projects->isSaved(_projectId);
    _detail->setItem(item);
}

void ProjectFilesTab::setFileManagerOpener(std::function<void(const QString &path)> opener)
{
    _showInFileManager = opener ? std::move(opener) : showInFileManager;
}

void ProjectFilesTab::openLocal(const QModelIndex &index)
{
    if (!_folder || !index.isValid()) {
        return;
    }
    // A file only in the cloud downloads as it opens (files on demand).
    const auto local = QDir(_folder->path()).filePath(_model->pathOf(index));
    if (QFileInfo::exists(local)) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(local));
    }
}

void ProjectFilesTab::showMessage()
{
    QString text;
    const auto root = _model->rootPath();
    if (root.isEmpty()) {
        text = tr("Select a project in «Projects» to see its folders and files.");
    } else if (!_folder) {
        text = tr("Connect an account first.");
    } else if (!_rootError.isEmpty()) {
        //: %1 is the reason given by the connection, for example «Host not found»
        text = tr("Could not read the contents of the project (%1). <a href=\"retry\">Retry</a>").arg(_rootError.toHtmlEscaped());
    } else if (!_model->isLoaded(root)) {
        text = loadingMessage(std::chrono::milliseconds(_rootListing.isValid() ? _rootListing.elapsed() : 0));
    } else if (!_folderError.isEmpty()) {
        text = _folderError.toHtmlEscaped();
    } else if (_rootMissing && !_projects->isSaved(_projectId)) {
        text = tr("You cannot see the contents of this project in the CDE.");
    } else if (_rootMissing) {
        text = tr("The CDE is still preparing the folder of this project; its contents appear here when it is ready.");
    } else if (_model->rootEntryCount() == 0) {
        text = tr("This project has no files.");
    } else if (!_projects->isSaved(_projectId)) {
        text = tr("This project does not sync on this computer yet. Check what you want on this computer: it starts syncing at once.");
    }
    _message->setText(text);
    _message->setVisible(!text.isEmpty());
}

void ProjectFilesTab::openItem(const QModelIndex &index)
{
    // A folder opens in the tree (the view does it); a file opens with its program.
    if (!_model->isFolder(index)) {
        openLocal(index);
    }
}

} // namespace OCC
