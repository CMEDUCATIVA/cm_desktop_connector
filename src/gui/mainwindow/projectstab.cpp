/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "projectstab.h"
#include "account.h"
#include "accountmanager.h"
#include "accountstate.h"
#include "common/pinstate.h"
#include "common/syncjournaldb.h"
#include "common/utility.h"
#include "common/vfs.h"
#include "configfile.h"
#include "folder.h"
#include "folderman.h"
#include "guiutility.h"
#include "mainwindowmetrics.h"
#include "mainwindowutils.h"
#include "networkjobs.h"
#include "projectdetailpanel.h"
#include "projectsfiltermodel.h"
#include "projectsmodel.h"
#include "projectsynctracker.h"
#include "syncedbardelegate.h"

#include <QBuffer>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QLoggingCategory>
#include <QMessageBox>
#include <QNetworkReply>
#include <QPushButton>
#include <QSet>
#include <QTimer>
#include <QTreeView>
#include <QUrl>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

namespace OCC
{

Q_LOGGING_CATEGORY(lcProjectsTab, "nextcloud.gui.projectstab", QtInfoMsg)

namespace Metrics = MainWindowMetrics;
using MainWindowUtils::octicon;

namespace
{
const auto projectsPath = u"cmdc/proyectos"_s;
// In the folder's journal: 1 once this computer applied a choice; until then nothing is checked and nothing is created.
const auto choiceAppliedKey = u"cmdc_choice_applied"_s;
// In the folder's journal, one per project folder: 1 once this computer decided whether the project is kept here.
const auto keptOnThisPcKeyPrefix = u"cmdc_kept_on_pc/"_s;
constexpr auto httpOk = 200;

/** The order of the pages: by name or by number (the same), first to last. */
bool isOutlineOrder(int column, Qt::SortOrder order)
{
    return (column == ProjectsModel::Name || column == ProjectsModel::Number) && order == Qt::AscendingOrder;
}

/** The HTTP status or, without one, the network error: for the messages. */
QString failure(QNetworkReply *reply)
{
    const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    return status > 0 ? QString::number(status) : reply->errorString();
}
}

ProjectsTab::ProjectsTab(QWidget *parent)
    : QWidget(parent)
    , _model(new ProjectsModel(this))
    , _filter(new ProjectsFilterModel(this))
    , _tracker(new ProjectSyncTracker(this))
{
    _filter->setSourceModel(_model);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, Metrics::panelSpacing, 0, 0);
    layout->setSpacing(Metrics::panelSpacing);

    // Search and filter
    auto *top = new QHBoxLayout;
    top->setContentsMargins(Metrics::panelSpacing, 0, Metrics::panelSpacing, 0);
    _search = new QLineEdit(this);
    _search->setPlaceholderText(tr("Search project"));
    _search->setClearButtonEnabled(true);
    _search->addAction(octicon(u"search"_s, Metrics::colorMuted), QLineEdit::LeadingPosition);
    top->addWidget(_search, 1);
    _filterBox = new QComboBox(this);
    _filterBox->addItem(tr("All projects"), QVariant::fromValue(ProjectsFilterModel::Filter::All));
    _filterBox->addItem(tr("In my folder"), QVariant::fromValue(ProjectsFilterModel::Filter::InFolder));
    _filterBox->addItem(tr("With changes to sync"), QVariant::fromValue(ProjectsFilterModel::Filter::Pending));
    _filterBox->addItem(tr("Downloaded on this computer"), QVariant::fromValue(ProjectsFilterModel::Filter::Downloaded));
    top->addWidget(_filterBox);
    // Checking only marks; the sync button of the window (applyChoice()) applies it.
    _selectAll = new QPushButton(tr("Select all"), this);
    _selectNone = new QPushButton(tr("Clear all"), this);
    for (auto *button : {_selectAll, _selectNone}) {
        top->addWidget(button);
    }
    layout->addLayout(top);

    // What the list is waiting for, a problem with a «Retry» link, or a hint: above the list, where it is read.
    _message = new QLabel(this);
    _message->setWordWrap(true);
    _message->setTextInteractionFlags(Qt::TextBrowserInteraction);
    _message->setContentsMargins(Metrics::panelSpacing, 0, Metrics::panelSpacing, 0);
    _message->hide();
    layout->addWidget(_message);

    // List | detail
    auto *middle = new QHBoxLayout;
    middle->setSpacing(0);
    _view = new QTreeView(this);
    _view->setModel(_filter);
    _view->setItemDelegateForColumn(ProjectsModel::Synced, new SyncedBarDelegate(_view));
    _view->setUniformRowHeights(true);
    _view->setAlternatingRowColors(true);
    _view->setSelectionBehavior(QAbstractItemView::SelectRows);
    _view->setSelectionMode(QAbstractItemView::SingleSelection);
    _view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    _view->setFrameShape(QFrame::NoFrame);
    _view->setSortingEnabled(true);
    _view->sortByColumn(ProjectsModel::Name, Qt::AscendingOrder);
    auto palette = _view->palette();
    palette.setColor(QPalette::AlternateBase, Metrics::colorRowAlternate);
    _view->setPalette(palette);
    _view->setStyleSheet(u"QTreeView::item { height: %1px; }"_s.arg(Metrics::projectsRowHeight));
    auto *header = _view->header();
    // The «No.» column goes first; the tree (arrow, indentation, check box) stays with the name.
    _view->setTreePosition(ProjectsModel::Name);
    const QList<QPair<int, int>> widths{{ProjectsModel::Number, Metrics::projectsNumberWidth},
                                        {ProjectsModel::Synced, Metrics::projectsSyncedWidth},
                                        {ProjectsModel::Size, Metrics::projectsSizeWidth},
                                        {ProjectsModel::OnComputer, Metrics::projectsOnComputerWidth},
                                        {ProjectsModel::Pending, Metrics::projectsPendingWidth},
                                        {ProjectsModel::Modified, Metrics::projectsModifiedWidth}};
    for (const auto &[column, width] : widths) {
        header->resizeSection(column, width);
    }
    MainWindowUtils::keepColumnWidths(header, ProjectsModel::Name, Metrics::projectsNameWidth, u"projects"_s);
    middle->addWidget(_view, 1);
    auto *line = new QFrame(this);
    line->setFrameShape(QFrame::VLine);
    line->setFrameShadow(QFrame::Plain);
    line->setStyleSheet(u"color: %1"_s.arg(Metrics::colorFree.name()));
    middle->addWidget(line);
    _detail = new ProjectDetailPanel(this);
    middle->addWidget(_detail);
    layout->addLayout(middle, 1);

    connect(_message, &QLabel::linkActivated, this, [this] {
        if (_model->isChanged()) {
            save(); // «Retry» after a choice that could not be saved
        } else {
            refreshFromCde();
        }
    });
    _applyTimer = new QTimer(this);
    _applyTimer->setSingleShot(true);
    _applyTimer->setInterval(Metrics::applyChoiceDelay);
    connect(_applyTimer, &QTimer::timeout, this, [this] {
        if (_model->isChanged()) {
            save();
        } else if (!_model->wholeChoice().isEmpty() && folder()) {
            // Unchecked and checked again: nothing for the CDE, but the project now syncs with all its files.
            const auto whole = _model->wholeChoice();
            applyExclusions();
            _model->forgetWholeChoice(whole);
        }
    });
    _waitTicker = new QTimer(this);
    _waitTicker->setInterval(Metrics::waitTick);
    connect(_waitTicker, &QTimer::timeout, this, &ProjectsTab::showWaiting);

    // The list grows a page at a time as it is scrolled; a search, a filter or another order needs every project.
    connect(_search, &QLineEdit::textChanged, this, [this](const QString &text) {
        if (!text.trimmed().isEmpty()) {
            _model->showAll();
        }
        _filter->setSearch(text);
        if (text.trimmed().isEmpty()) {
            _view->collapseAll();
        } else {
            _view->expandAll();
        }
        Q_EMIT visibleCountChanged(visibleCount());
    });
    connect(_filterBox, &QComboBox::currentIndexChanged, this, [this] {
        const auto filter = _filterBox->currentData().value<ProjectsFilterModel::Filter>();
        if (filter != ProjectsFilterModel::Filter::All) {
            _model->showAll();
        }
        _filter->setFilter(filter);
        Q_EMIT visibleCountChanged(visibleCount());
    });
    connect(_view->header(), &QHeaderView::sortIndicatorChanged, this, [this](int column, Qt::SortOrder order) {
        if (!isOutlineOrder(column, order)) {
            _model->showAll(); // the pages follow the name, A to Z
        }
    });
    connect(_selectAll, &QPushButton::clicked, this, [this] {
        selectAll(true);
    });
    connect(_selectNone, &QPushButton::clicked, this, [this] {
        selectAll(false);
    });
    connect(_view->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &ProjectsTab::refreshDetail);
    connect(_view->selectionModel(), &QItemSelectionModel::selectionChanged, this, &ProjectsTab::refreshDetail);
    connect(_model, &ProjectsModel::dataChanged, this, &ProjectsTab::refreshDetail);
    connect(_model, &ProjectsModel::modelReset, this, [this] {
        refreshDetail();
        Q_EMIT visibleCountChanged(visibleCount());
    });
    // Checking applies the choice by itself, a moment after the last check.
    connect(_model, &ProjectsModel::choiceEdited, _applyTimer, qOverload<>(&QTimer::start));
    connect(_model, &ProjectsModel::summaryChanged, this, [this] {
        refreshButtons();
        Q_EMIT summaryChanged(_model->chosenCount(), _model->projectCount(), _model->chosenServerBytes(), _model->chosenLocalBytes());
    });
    _model->setCheckingOf([this](const QString &folderName) {
        return _tracker->checkingProgress(folderName, true);
    });
    connect(_tracker, &ProjectSyncTracker::changed, this, [this] {
        _model->setTransfers(_tracker->transfers(), _tracker->exploring());
    });
    // A choice applied keeps its full bar a moment, so that its end is seen, then reads «Synced».
    _holdTimer = new QTimer(this);
    _holdTimer->setSingleShot(true);
    _holdTimer->setInterval(Metrics::progressHold);
    connect(_holdTimer, &QTimer::timeout, _model, &ProjectsModel::runEnded);
    connect(_tracker, &ProjectSyncTracker::runEnded, this, [this](bool success) {
        if (success) {
            _holdTimer->start();
            // The run may have created the folder of a project just chosen: kept here, its files come in the next.
            if (keepChosenOnThisPc()) {
                FolderMan::instance()->scheduleFolderForImmediateSync(folder());
            }
        }
    });
    // While a banner shows something under way, the list repaints so its stripe moves.
    _busyTicker = new QTimer(this);
    _busyTicker->setInterval(Metrics::busyStripeFrame);
    connect(_busyTicker, &QTimer::timeout, _view->viewport(), qOverload<>(&QWidget::update));
    connect(_model, &ProjectsModel::summaryChanged, this, [this] {
        if (!_model->hasWork()) {
            _busyTicker->stop();
        } else if (!_busyTicker->isActive()) {
            _busyTicker->start();
        }
    });
    connect(_detail, &ProjectDetailPanel::showRequested, this, &ProjectsTab::openFolder);
    connect(_view, &QTreeView::doubleClicked, this, [this](const QModelIndex &index) {
        if (const auto id = index.data(ProjectsModel::IdRole).toLongLong()) {
            Q_EMIT contentsRequested(id);
        }
    });
    connect(FolderMan::instance(), &FolderMan::folderSyncStateChange, this, [this](Folder *changed) {
        if (changed && changed == folder()) {
            followFolder();
        }
    });
    connect(AccountManager::instance(), &AccountManager::accountAdded, this, [this] {
        _loaded = false;
        if (isVisible()) {
            reload();
        }
    });

    refreshButtons();
    refreshDetail();
}

void ProjectsTab::setAccount(AccountState *accountState)
{
    _accountSet = true;
    if (_accountState == accountState) {
        return;
    }
    _accountState = accountState;
    _loaded = false;
    _waitingForConnection = false;
    if (isVisible()) {
        reload();
    }
}

int ProjectsTab::visibleCount() const
{
    return _filter->matchingCount();
}

AccountState *ProjectsTab::account() const
{
    if (_accountSet) {
        return _accountState;
    }
    // The account of the first sync folder, else the first account.
    const auto folders = FolderMan::instance()->map();
    for (auto *f : folders) {
        if (f && f->accountState()) {
            return f->accountState();
        }
    }
    const auto accounts = AccountManager::instance()->accounts();
    return accounts.isEmpty() ? nullptr : accounts.first().data();
}

const ProjectsModel *ProjectsTab::projectsModel() const
{
    return _model;
}

const ProjectSyncTracker *ProjectsTab::syncTracker() const
{
    return _tracker;
}

Folder *ProjectsTab::folder() const
{
    const auto *accountState = account();
    if (!accountState) {
        return nullptr;
    }
    const auto folders = FolderMan::instance()->map();
    Folder *any = nullptr;
    for (auto *f : folders) {
        if (f && f->accountState() == accountState) {
            if (f->remotePath() == u"/"_s) {
                return f;
            }
            any = any ? any : f;
        }
    }
    return any;
}

void ProjectsTab::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (!_loaded) {
        reload();
    } else {
        scanLocalUsage();
    }
}

void ProjectsTab::reload()
{
    if (!account()) {
        _model->setProjects({});
        _listPath.clear();
        _tracker->setFolder(nullptr);
        Q_EMIT folderFollowed(nullptr);
        setBusy(false, tr("Connect an account first."));
        return;
    }
    if (_loadJob) {
        return;
    }
    _loaded = true;
    // The last list received shows at once and, if it is recent, it is the list: the person chooses from it and the
    // folder goes on, without asking the CDE again at every start or account setup.
    if (showKeptList() && isKeptListRecent()) {
        qCInfo(lcProjectsTab) << "The list of projects kept is recent: shown without asking the CDE" << _model->projectCount();
        applyExclusions();
        resumeIfNothingChosen();
        setBusy(false, isFirstChoicePending(folder()) ? tr("Check the projects you want on this computer: they start syncing right away.") : QString());
        return;
    }
    requestFromCde();
}

void ProjectsTab::refreshFromCde()
{
    if (!account()) {
        reload();
        return;
    }
    if (_loadJob) {
        return;
    }
    _loaded = true;
    showKeptList();
    requestFromCde();
}

bool ProjectsTab::showKeptList()
{
    const auto path = cachePath();
    if (_listPath == path) {
        return _model->projectCount() > 0;
    }
    if (showProjects(MainWindowUtils::loadJsonArray(path))) {
        _listPath = path;
        return true;
    }
    return false;
}

bool ProjectsTab::isKeptListRecent() const
{
    const auto received = QFileInfo(cachePath()).lastModified();
    return received.isValid() && received.secsTo(QDateTime::currentDateTime()) < std::chrono::seconds(Metrics::projectsListMaxAge).count();
}

void ProjectsTab::requestFromCde()
{
    const auto cached = _model->projectCount() > 0;
    setBusy(!cached);
    auto *accountState = account();
    if (!accountState->isConnected()) {
        // Nextcloud renews the network access of an account that is not connected yet (AccountState::checkConnectivity),
        // and a request sent through the old one is lost without an answer: the list is asked for once it connects.
        _waitingForConnection = true;
        connect(accountState, &AccountState::stateChanged, this, &ProjectsTab::requestWhenConnected, Qt::UniqueConnection);
        startWaiting(connectingText());
        return;
    }
    _waitingForConnection = false;
    // Said as what it is, the catalogue to choose from (not a sync), and what the program is doing for it.
    startWaiting(cached ? tr("Updating the list of projects to choose from: waiting for the CDE to answer…")
                        : tr("Asking the CDE for the list of projects to choose from: waiting for its answer…"));
    const auto accountPtr = accountState->account();
    QNetworkRequest request;
    request.setRawHeader("Accept", "application/json");
    _loadJob = accountPtr->sendRequest("GET"_ba, Utility::concatUrlPath(accountPtr->url(), projectsPath), request);
    auto *pending = _loadJob->reply();
    connect(pending, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64) {
        if (received > 0) {
            //: %1 is how much of the list has arrived, for example «120 KB»
            _waitText = tr("Receiving the list of projects from the CDE: %1").arg(MainWindowUtils::sizeText(received));
            showWaiting();
        }
    });
    const auto lost = connect(pending, &QObject::destroyed, this, &ProjectsTab::answerLost);
    connect(_loadJob, &SimpleNetworkJob::finishedSignal, this, [this, lost](QNetworkReply *reply) {
        disconnect(lost);
        stopWaiting();
        const auto timedOut = std::exchange(_timedOut, false);
        const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto json = QJsonDocument::fromJson(reply->readAll()).object();
        if (reply->error() != QNetworkReply::NoError || status != httpOk || !json.contains("proyectos"_L1)) {
            qCWarning(lcProjectsTab) << "Could not load the projects" << status << reply->errorString() << "timed out:" << timedOut;
            //: %n is the most seconds the program waits for the list of projects, for example «120»
            showListFailure(timedOut ? tr("no answer in %n second(s)", "", int(Metrics::projectsLoadLimit.count())) : failure(reply));
            return;
        }
        _lostAnswers = 0;
        const auto projects = json.value("proyectos"_L1).toArray();
        qCInfo(lcProjectsTab) << "List of projects received:" << projects.size() << "projects in" << _waitClock.elapsed() << "ms";
        if (!MainWindowUtils::saveJsonArray(cachePath(), projects)) {
            qCWarning(lcProjectsTab) << "Could not keep the list of projects in" << cachePath();
        }
        _listPath = cachePath();
        // Checks made on the last list while this one was on its way are kept.
        const auto edited = _model->isChanged();
        const auto checks = _model->chosenIds();
        showProjects(projects);
        if (edited) {
            _model->restoreChoice(checks);
        }
        applyExclusions();
        resumeIfNothingChosen();
        setBusy(false, isFirstChoicePending(folder()) ? tr("Check the projects you want on this computer: they start syncing right away.") : QString());
    });
}

void ProjectsTab::requestWhenConnected()
{
    auto *accountState = account();
    if (!_waitingForConnection || _loadJob || !accountState) {
        return;
    }
    if (accountState->isConnected()) {
        requestFromCde();
    } else {
        _waitText = connectingText(); // the reason changed: «Service unavailable», «Network error»…
        showWaiting();
    }
}

QString ProjectsTab::connectingText() const
{
    const auto state = account()->state();
    if (state == AccountState::Disconnected || state == AccountState::Connected) {
        return tr("Connecting to the CDE to ask for the list of projects…");
    }
    //: %1 is the state of the account as Nextcloud says it, for example «Service unavailable» or «Network error»
    return tr("The CDE does not answer yet (%1): the list of projects is asked for as soon as it connects.").arg(AccountState::stateString(state));
}

void ProjectsTab::answerLost()
{
    qCWarning(lcProjectsTab) << "The request for the list of projects was lost: the network access of the account was renewed";
    stopWaiting();
    if (_loadJob) {
        _loadJob->disconnect(this);
        _loadJob->deleteLater();
        _loadJob.clear();
    }
    if (_lostAnswers < Metrics::projectsListRetries) {
        ++_lostAnswers;
        // Later, out of the destruction of the old network access; the new one is already in place.
        QTimer::singleShot(0, this, [this] {
            if (!_loadJob && account()) {
                requestFromCde();
            }
        });
        return;
    }
    showListFailure(tr("the connection with the CDE was restarted"));
}

void ProjectsTab::showListFailure(const QString &reason)
{
    _loaded = false;
    _lostAnswers = 0;
    setBusy(false);
    //: %1 is the reason: an HTTP status such as «503», a network error, «no answer in 120 seconds» or «the connection with the CDE was restarted»
    showRetry(_model->projectCount() > 0
                  ? tr("Could not update the list from the CDE (%1); this is the last one received.").arg(reason)
                  //: %1 is the reason: an HTTP status such as «503», a network error, «no answer in 120 seconds» or «the connection with the CDE was restarted»
                  : tr("Could not load the projects from the CDE (%1).").arg(reason));
}

bool ProjectsTab::showProjects(const QJsonArray &projects)
{
    if (projects.isEmpty()) {
        return false;
    }
    _model->setProjects(projects);
    if (isFirstChoicePending(folder())) {
        _model->startFromScratch(); // the first time, nothing is checked: the person chooses
    }
    const auto *header = _view->header();
    if (!_search->text().trimmed().isEmpty() || _filter->filter() != ProjectsFilterModel::Filter::All
        || !isOutlineOrder(header->sortIndicatorSection(), header->sortIndicatorOrder())) {
        _model->showAll(); // a new list starts with one page: the search, the filter or the order need every project
    }
    followFolder();
    scanLocalUsage();
    return true;
}

QString ProjectsTab::cachePath() const
{
    const auto *accountState = account();
    return accountState ? MainWindowUtils::projectsCachePath(ConfigFile().configPath(), accountState->account()->userIdAtHostWithPort()) : QString();
}

void ProjectsTab::startWaiting(const QString &text)
{
    _waitText = text;
    _waitClock.start();
    _waitTicker->start();
    showWaiting();
}

void ProjectsTab::showWaiting()
{
    const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(_waitClock.durationElapsed()).count();
    _message->setTextFormat(Qt::PlainText);
    if (seconds < Metrics::waitCounterDelay.count()) {
        _message->setText(_waitText); // the seconds are only worth showing once it takes a while
    } else {
        //: %1 is what the program is waiting for, for example «Asking the CDE for the list of projects to choose from…»; %2 the seconds waited
        _message->setText(tr("%1 (%2 s)").arg(_waitText).arg(seconds));
    }
    _message->show();
    if (_loadJob && _loadJob->reply() && seconds >= Metrics::projectsLoadLimit.count()) {
        _timedOut = true;
        _loadJob->reply()->abort(); // ends the job with an error: see reload()
    }
}

void ProjectsTab::stopWaiting()
{
    _waitTicker->stop();
}

void ProjectsTab::showRetry(const QString &text)
{
    _message->setTextFormat(Qt::RichText);
    _message->setText(u"%1 <a href=\"retry\">%2</a>"_s.arg(text.toHtmlEscaped(), tr("Retry")));
    _message->show();
}

bool ProjectsTab::isFirstChoicePending(Folder *folder)
{
    return folder && folder->journalDb()->keyValueStoreGetInt(choiceAppliedKey, 0) != 1;
}

bool ProjectsTab::hasPendingChoice() const
{
    return _model->isChanged();
}

void ProjectsTab::applyChoice()
{
    _applyTimer->stop();
    save();
}

void ProjectsTab::holdUntilFirstChoice(Folder *folder)
{
    if (!folder) {
        return;
    }
    // No sync until the list of projects arrives and every project is excluded (see reload()): a sync before that
    // would create the folder of every project. Not a pause: resuming, «Sync now» or a timed pause must not lift it.
    folder->setWaitingForProjects(true);
}

void ProjectsTab::resumeIfNothingChosen()
{
    // Until this computer applies a choice, every project is excluded: a sync can only take away from this computer
    // the folders of earlier syncs (those with local changes stay), so it runs even if the folder was paused.
    auto *f = folder();
    if (f && isFirstChoicePending(f) && (f->isWaitingForProjects() || f->syncPaused())) {
        qCInfo(lcProjectsTab) << "Nothing chosen yet: the folder syncs to take away the excluded projects";
        f->setWaitingForProjects(false);
        f->setSyncPaused(false);
        FolderMan::instance()->scheduleFolderForImmediateSync(f);
    }
}

void ProjectsTab::applyExclusions()
{
    auto *f = folder();
    if (!f || _model->projectCount() == 0) {
        return;
    }
    // As «Choose what to sync» of the client (FolderStatusModel::slotApplySelectiveSync): the projects that are not
    // chosen go to the folder's blacklist, so they are not created here even though the CDE lists them; those that
    // left the list are discovered again, and those that entered it are removed from this computer.
    auto *journal = f->journalDb();
    auto ok = false;
    const auto oldList = journal->getSelectiveSyncList(SyncJournalDb::SelectiveSyncBlackList, &ok);
    if (!ok) {
        qCWarning(lcProjectsTab) << "Could not read the selective sync list";
        return;
    }
    const auto newList = _model->withInnerExclusions(_model->excludedFolders(isFirstChoicePending(f)), oldList);
    const auto oldSet = QSet<QString>(oldList.cbegin(), oldList.cend());
    const auto newSet = QSet<QString>(newList.cbegin(), newList.cend());
    const auto changes = (oldSet - newSet) + (newSet - oldSet);
    if (!changes.isEmpty()) {
        journal->setSelectiveSyncList(SyncJournalDb::SelectiveSyncBlackList, newList);
        if (f->isBusy()) {
            f->slotTerminateSync();
        }
        for (const auto &path : changes) {
            journal->schedulePathForRemoteDiscovery(path);
            f->schedulePathForLocalDiscovery(path);
        }
        // A project that leaves this computer is decided again when it comes back (the list ends its paths with «/»).
        for (const auto &path : newSet - oldSet) {
            journal->keyValueStoreDelete(keptOnThisPcKeyPrefix + (path.endsWith(u'/') ? path.chopped(1) : path));
        }
    }
    if (keepChosenOnThisPc() || !changes.isEmpty()) {
        FolderMan::instance()->scheduleFolderForImmediateSync(f);
    }
}

void ProjectsTab::syncWithExclusions(qint64 id, const QStringList &exclusions)
{
    if (!_model->project(id) || _model->isSaved(id)) {
        return;
    }
    _pendingInnerExclusions.insert(id, exclusions);
    _model->setChosen(id, true);
    _model->keepInnerExclusionsOf(id); // its subprojects, checked with it, sync whole
    save();
}

void ProjectsTab::addPendingInnerExclusions()
{
    auto *f = folder();
    if (!f || _pendingInnerExclusions.isEmpty()) {
        return;
    }
    // The CDE named the folder of each project now saved: what was unchecked in its contents is left out under that
    // name. applyExclusions() keeps entries inside a project, so it is not created when the project syncs.
    auto *journal = f->journalDb();
    auto ok = false;
    auto list = journal->getSelectiveSyncList(SyncJournalDb::SelectiveSyncBlackList, &ok);
    if (!ok) {
        qCWarning(lcProjectsTab) << "Could not read the selective sync list";
        return;
    }
    for (auto it = _pendingInnerExclusions.begin(); it != _pendingInnerExclusions.end();) {
        const auto *p = _model->project(it.key());
        if (!p) {
            it = _pendingInnerExclusions.erase(it); // no longer in the list
            continue;
        }
        if (!_model->isSaved(it.key())) {
            ++it; // its choice is still on its way
            continue;
        }
        for (const auto &entry : ProjectsModel::innerExclusions(p->folderName, it.value())) {
            if (!list.contains(entry)) {
                list.append(entry);
            }
        }
        it = _pendingInnerExclusions.erase(it);
    }
    journal->setSelectiveSyncList(SyncJournalDb::SelectiveSyncBlackList, list);
}

bool ProjectsTab::keepChosenOnThisPc()
{
    auto *f = folder();
    if (!f || !f->virtualFilesEnabled()) {
        return false;
    }
    // A project chosen is wanted on this computer, not only in the cloud: once its folder exists, it is kept here
    // («Always keep on this device» of the Explorer, PinState::AlwaysLocal), so the sync downloads its files without
    // anyone opening them, and the ones that come later download as they come. Decided once per project: from then
    // on the person decides, with «Free up local space» in the Explorer.
    auto *journal = f->journalDb();
    auto needsSync = false;
    for (const auto &name : _model->savedFolderNames()) {
        const auto key = keptOnThisPcKeyPrefix + name;
        if (journal->keyValueStoreGetInt(key, 0) == 1 || !QFileInfo::exists(QDir(f->path()).filePath(name))) {
            continue; // decided already; or not created yet: after the run that creates it
        }
        if (!f->vfs().setPinState(name, PinState::AlwaysLocal)) {
            qCWarning(lcProjectsTab) << "Could not keep the project on this computer:" << name;
            continue;
        }
        journal->keyValueStoreSet(key, 1);
        qCInfo(lcProjectsTab) << "Project kept on this computer, its files download:" << name;
        f->schedulePathForLocalDiscovery(name);
        needsSync = true;
    }
    return needsSync;
}

void ProjectsTab::followFolder()
{
    auto *f = folder();
    _tracker->setFolder(f);
    Q_EMIT folderFollowed(f);
    if (!f) {
        return;
    }
    const auto status = f->syncResult().status();
    auto state = ProjectsModel::FolderState::Ok;
    if (f->syncPaused()) {
        state = ProjectsModel::FolderState::Paused;
    } else if (f->isSyncRunning()) {
        state = ProjectsModel::FolderState::Syncing;
    } else if (status == SyncResult::Problem || status == SyncResult::Error || status == SyncResult::SetupError) {
        state = ProjectsModel::FolderState::Error;
    }
    const auto wasSyncing = _syncing;
    _syncing = state == ProjectsModel::FolderState::Syncing;
    _model->setFolderState(state);
    if (wasSyncing && !_syncing) {
        scanLocalUsage(); // a run ended: the sizes and dates changed
    }
}

void ProjectsTab::scanLocalUsage()
{
    auto *f = folder();
    if (!f) {
        return;
    }
    MainWindowUtils::scanFolders(this, f->path(), _model->savedFolderNames(), [this](const QHash<QString, MainWindowUtils::LocalUsage> &usage) {
        _model->setLocalUsage(usage);
    });
}

void ProjectsTab::selectAll(bool select)
{
    const auto ids = _filter->matchingIds();
    if (ids.isEmpty()) {
        return;
    }
    if (ids.size() > Metrics::confirmSelectionAbove) {
        const auto question = select
            //: %1 is the number of projects in the list, for example «913»
            ? tr("Check the %1 projects of the list? They will all appear in your folder (they take no space until you open them).").arg(ids.size())
            //: %1 is the number of projects in the list, for example «913»
            : tr("Uncheck the %1 projects of the list? They disappear from your folder (they stay in the CDE).").arg(ids.size());
        if (QMessageBox::question(this, select ? tr("Select all") : tr("Clear all"), question) != QMessageBox::Yes) {
            return;
        }
    }
    _model->setChosen(ids, select);
}

void ProjectsTab::save()
{
    auto *accountState = account();
    if (!accountState || _busy) {
        return;
    }
    if (_saving) {
        _applyTimer->start(); // once the choice on its way is applied, this one goes
        return;
    }
    _applyTimer->stop();
    const auto sent = _model->chosenIds();
    QJsonArray ids;
    for (const auto id : sent) {
        ids.append(id);
    }
    const auto count = static_cast<int>(ids.size());
    auto *buffer = new QBuffer(this);
    buffer->setData(QJsonDocument(QJsonObject{{"ids"_L1, ids}}).toJson(QJsonDocument::Compact));
    buffer->open(QIODevice::ReadOnly);
    QNetworkRequest request;
    request.setHeader(QNetworkRequest::ContentTypeHeader, u"application/json"_s);
    request.setRawHeader("Accept", "application/json");
    const auto accountPtr = accountState->account();
    if (_loadJob) {
        // The choice is applied on the list shown; the answer to it brings the new list.
        _loadJob->disconnect(this);
        if (_loadJob->reply()) {
            _loadJob->reply()->disconnect(this); // its end is not a lost answer
            _loadJob->reply()->abort();
        }
        _loaded = true;
    }
    // The list stays usable: checks made meanwhile are applied after this one.
    _saving = true;
    startWaiting(tr("Applying the choice…"));
    auto *job = accountPtr->sendRequest("POST"_ba, Utility::concatUrlPath(accountPtr->url(), projectsPath), request, buffer);
    buffer->setParent(job);
    connect(job, &SimpleNetworkJob::finishedSignal, this, [this, count, sent](QNetworkReply *reply) {
        _saving = false;
        stopWaiting();
        const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto json = QJsonDocument::fromJson(reply->readAll()).object();
        if (reply->error() != QNetworkReply::NoError || status != httpOk || !json.contains("proyectos"_L1)) {
            qCWarning(lcProjectsTab) << "Could not save the projects" << status << reply->errorString();
            setBusy(false);
            //: %1 is the HTTP status, for example «503», or the network error
            showRetry(tr("Could not save the choice (%1); the checks are not applied yet.").arg(failure(reply)));
            return;
        }
        const auto projects = json.value("proyectos"_L1).toArray();
        MainWindowUtils::saveJsonArray(cachePath(), projects);
        const auto current = _model->chosenIds();
        auto *f = folder();
        if (f) {
            f->journalDb()->keyValueStoreSet(choiceAppliedKey, 1);
            f->setWaitingForProjects(false);
            f->setSyncPaused(false); // a choice was applied: it syncs, even if it was paused
        }
        _model->setProjects(projects, true);
        addPendingInnerExclusions(); // before applyExclusions() lets the new folders sync
        if (current != sent) {
            // Checked or unchecked while this choice was on its way: kept, and applied next.
            _model->restoreChoice(current);
            _applyTimer->start();
        }
        applyExclusions();
        if (f) {
            _model->forgetWholeChoice(sent);
            FolderMan::instance()->scheduleFolderForImmediateSync(f);
        }
        followFolder();
        scanLocalUsage();
        //: %n is the number of projects now in the folder
        setBusy(false, tr("%n project(s) in your folder: syncing.", "", count));
    });
}

void ProjectsTab::refreshButtons()
{
    Q_EMIT pendingChoiceChanged(hasPendingChoice() && !_busy && account());
    _selectAll->setEnabled(!_busy && _model->projectCount() > 0);
    _selectNone->setEnabled(!_busy && _model->projectCount() > 0);
}

void ProjectsTab::refreshDetail()
{
    // The selected row (a click, the keyboard or a screen reader), or the current one.
    const auto selected = _view->selectionModel()->selectedRows();
    const auto current = selected.isEmpty() ? _view->selectionModel()->currentIndex() : selected.first();
    const auto id = current.isValid() ? current.data(ProjectsModel::IdRole).toLongLong() : 0;
    _detail->setProject(_model, id);
    Q_EMIT projectSelected(id);
}

void ProjectsTab::setBusy(bool busy, const QString &message)
{
    _message->setTextFormat(Qt::PlainText);
    _busy = busy;
    _view->setEnabled(!busy);
    _search->setEnabled(!busy);
    _filterBox->setEnabled(!busy);
    _message->setText(message);
    _message->setVisible(!message.isEmpty());
    refreshButtons();
}

void ProjectsTab::openFolder(qint64 id)
{
    const auto *p = _model->project(id);
    auto *f = folder();
    if (p && f) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QDir(f->path()).filePath(p->folderName)));
    }
}

} // namespace OCC
