/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QElapsedTimer>
#include <QJsonArray>
#include <QPointer>
#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTimer;
class QTreeView;

namespace OCC
{

class AccountState;
class Folder;
class ProjectDetailPanel;
class ProjectSyncTracker;
class ProjectsFilterModel;
class ProjectsModel;
class SimpleNetworkJob;

/**
 * @brief The «Projects» tab of the main window (UI-87): which projects of the CDE appear in the sync folder.
 *
 * The list and the choice come from the desktop gateway of the CDE (GET/POST <account url>/cmdc/proyectos); the choice
 * is kept in the CDE account, so every computer of the person shows the same projects. Above the list, the search, the
 * filter, «Select all» and «Clear all»; on the right, the selected project with its actions. A check is applied by
 * itself a moment later (applyChoiceDelay): saved in the CDE, and the folder of the project appears or leaves.
 */
class ProjectsTab : public QWidget
{
    Q_OBJECT

public:
    explicit ProjectsTab(QWidget *parent = nullptr);

    /** The account whose projects are shown. Without one, the account of the first sync folder. */
    void setAccount(AccountState *accountState);
    [[nodiscard]] int visibleCount() const;
    /** The list of projects, which also names the projects of the «Activity» tab. */
    [[nodiscard]] const ProjectsModel *projectsModel() const;
    /** What the sync runs transfer, per project and under any path. */
    [[nodiscard]] const ProjectSyncTracker *syncTracker() const;

    /** There are checks to apply (or this computer never applied a choice): the sync button applies them. */
    [[nodiscard]] bool hasPendingChoice() const;

    /** For a folder just created by the wizard: paused until the list of projects arrives and they are all excluded. */
    static void holdUntilFirstChoice(Folder *folder);

public Q_SLOTS:
    /** Shows the list of projects: the one kept, if it is recent (projectsListMaxAge), else the one of the CDE. */
    void reload();
    /** Asks the CDE for the list even if the one kept is recent («Retry», or a refresh asked by the person). */
    void refreshFromCde();
    /** Saves the checks in the CDE and applies them here at once: the checked projects appear in the folder and sync,
     *  the unchecked ones leave this computer. Checking does it by itself a moment later (see applyChoiceDelay). */
    void applyChoice();
    /** «Sync what is checked» in the contents of project @p id: checks it and, once the CDE gives it its folder, leaves
     *  out @p exclusions (relative to that folder, «path/») before its first sync. */
    void syncWithExclusions(qint64 id, const QStringList &exclusions);

Q_SIGNALS:
    /** Chosen and total projects, bytes of the chosen ones in the CDE and on this computer. */
    void summaryChanged(int chosen, int total, qint64 serverBytes, qint64 localBytes);
    /** How many projects pass the search and the filter changed. */
    void visibleCountChanged(int count);
    /** The selected project changed: the next tab shows its contents. 0 when none is selected. */
    void projectSelected(qint64 id);
    /** A double click: go to the tab with the contents of @p id. */
    void contentsRequested(qint64 id);
    /** Whether the sync button would apply a choice now. */
    void pendingChoiceChanged(bool pending);
    /** The sync folder of the account shown, nullptr when there is none: the «Activity» tab follows it. */
    void folderFollowed(OCC::Folder *folder);

protected:
    void showEvent(QShowEvent *event) override;

private:
    [[nodiscard]] AccountState *account() const;
    [[nodiscard]] Folder *folder() const;
    void save();
    /** Shows @p projects (from the CDE or the last ones kept); false when there are none. */
    bool showProjects(const QJsonArray &projects);
    [[nodiscard]] QString cachePath() const;
    /** Shows the list kept for the account when the one shown is of another account; false when there is none. */
    bool showKeptList();
    /** The list kept for the account was received less than projectsListMaxAge ago. */
    [[nodiscard]] bool isKeptListRecent() const;
    /** Asks the CDE for the list once the account is connected: asked before, the request could be lost. */
    void requestFromCde();
    /** The account changed state while the list waited for it: asks for the list once it is connected. */
    void requestWhenConnected();
    /** What the list waits for while the account is not connected, with the reason Nextcloud gives, if any. */
    [[nodiscard]] QString connectingText() const;
    /** The request went with the network access of the account, renewed by Nextcloud, without an answer. */
    void answerLost();
    /** The list could not be loaded or updated, for @p reason: said with «Retry». */
    void showListFailure(const QString &reason);
    /** Shows @p text with the seconds waited, every second, until stopWaiting(). */
    void startWaiting(const QString &text);
    void showWaiting();
    void stopWaiting();
    /** @p text with a «Retry» link that loads the list again. */
    void showRetry(const QString &text);
    void applyExclusions();
    /** Writes in the selective sync list what syncWithExclusions() left out of the projects the CDE now has. */
    void addPendingInnerExclusions();
    /** Fixes the folders of the chosen projects on this computer, once each. Returns whether a sync is needed. */
    bool keepChosenOnThisPc();
    /** Before the first choice, resumes a paused folder: with everything excluded it can only take folders away. */
    void resumeIfNothingChosen();
    [[nodiscard]] static bool isFirstChoicePending(Folder *folder);
    void selectAll(bool select);
    void scanLocalUsage();
    void followFolder();
    void refreshButtons();
    void refreshDetail();
    void setBusy(bool busy, const QString &message = {});
    void openFolder(qint64 id);

    ProjectsModel *_model = nullptr;
    ProjectsFilterModel *_filter = nullptr;
    ProjectSyncTracker *_tracker = nullptr;
    QTimer *_holdTimer = nullptr; // the full bar of an applied choice, before «Synced»
    QLineEdit *_search = nullptr;
    QComboBox *_filterBox = nullptr;
    QTreeView *_view = nullptr;
    ProjectDetailPanel *_detail = nullptr;
    QLabel *_message = nullptr;
    QPushButton *_selectAll = nullptr;
    QPushButton *_selectNone = nullptr;
    QPointer<AccountState> _accountState;
    QPointer<SimpleNetworkJob> _loadJob; // the list being loaded
    QTimer *_waitTicker = nullptr;
    QTimer *_busyTicker = nullptr; // repaints the moving stripe of the banners
    QElapsedTimer _waitClock;
    QString _waitText;
    QString _listPath; // the cache file whose list the model shows (one per account)
    bool _timedOut = false; // _loadJob was cancelled for taking too long
    bool _waitingForConnection = false; // the list is asked for when the account connects
    int _lostAnswers = 0; // requests for the list lost in a row (see projectsListRetries)
    QTimer *_applyTimer = nullptr; // applies the checks a moment after the last one (applyChoiceDelay)
    bool _saving = false; // a choice is on its way to the CDE; the list stays usable meanwhile
    QHash<qint64, QStringList> _pendingInnerExclusions; // project → what to leave out of it once it is in the folder
    bool _accountSet = false;
    bool _loaded = false;
    bool _busy = false;
    bool _syncing = false; // the folder was syncing at the last state change
};

} // namespace OCC
