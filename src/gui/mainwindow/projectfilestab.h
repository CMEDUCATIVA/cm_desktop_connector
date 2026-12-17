/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "openfilemanager.h"
#include "projectfilesmodel.h"

#include <QElapsedTimer>
#include <QHash>
#include <QPointer>
#include <QSet>
#include <QStringList>
#include <QWidget>

#include <chrono>
#include <functional>

class QLabel;
class QTimer;
class QTreeView;

namespace OCC
{

class FileActivityModel;
class FileDetailPanel;
class Folder;
class LsColJob;
class ProjectsModel;
class ProjectSyncTracker;

/**
 * @brief The second tab of the main window (UI-87): the folders and files of the project selected in «Projects».
 *
 * «Projects» shows projects only; selecting one shows its contents here, and the tab takes the project's name. The
 * contents are listed in the CDE (WebDAV), a folder at a time. A project that does not sync is explored in the CDE
 * (explorePath()): its check boxes start unchecked, and checking one checks the project at once with what was not
 * checked left out. The state of each item is the state now: the selective sync list, the transfers and errors of the sync (the activity of
 * the files) and the sync journal (downloaded or only in the cloud). A folder of a subproject inside its parent is left
 * out: subprojects are shown in «Projects».
 */
class ProjectFilesTab : public QWidget
{
    Q_OBJECT

public:
    ProjectFilesTab(const ProjectsModel *projects, const ProjectSyncTracker *tracker, const FileActivityModel *activity, QWidget *parent = nullptr);

    /** The sync folder of the account shown: where the states come from and what lists the contents. */
    void setFolder(OCC::Folder *folder);
    /** Shows the contents of the project @p id; 0 shows none. */
    void showProject(qint64 id);
    [[nodiscard]] qint64 projectId() const;
    /** What «Show» opens a path with: the File Explorer, or a test's own; none puts the File Explorer back. */
    void setFileManagerOpener(std::function<void(const QString &path)> opener);

    /** The tab's title: «3.1 · Project», or «Files» without a project. */
    [[nodiscard]] QString title() const;
    [[nodiscard]] QString toolTip() const;
    [[nodiscard]] QIcon icon() const;
    /** Folders and files of the project's folder; 0 until it is listed. */
    /**
     * Whether the project shown is listed again. When a list of projects arrives (@p afterSync false): if its listing
     * failed, its folder changed or it was checked or unchecked (the CDE gives the account its folder only while it is
     * checked). After a sync run: if its listing failed and it is @p checked.
     */
    [[nodiscard]] static bool needsRelisting(bool afterSync, bool failed, bool checked, bool folderChanged, bool checkedChanged);
    /** How the check box of @p path is checked with @p blackList (sorted): checked when it syncs on this computer,
     *  partly when it is a folder with something inside left out. */
    [[nodiscard]] static Qt::CheckState checkStateIn(const QStringList &blackList, const QString &path, bool isFolder);
    /** Aborts the listings in @p jobs and empties it. An aborted listing ends at once, while this runs: it finds
     *  @p jobs already empty, so no listing is skipped. */
    static void abortListings(QHash<QString, QPointer<LsColJob>> &jobs);
    /** The message while the project's folder is listed, after @p elapsed: past a few seconds, why it may wait. */
    [[nodiscard]] static QString loadingMessage(std::chrono::milliseconds elapsed);
    /** Where the CDE lists a project @p id that is not in the account's files, for the account's user @p davUser:
     *  read only, below the account's address. */
    [[nodiscard]] static QString explorePath(const QString &davUser, qint64 id);
    /** @p list (selective sync entries, «path/») with @p path checked (nothing of it left out) or unchecked. */
    [[nodiscard]] static QStringList withChecked(QStringList list, const QString &path, bool checked);
    /** The entries of @p list inside the project's folder @p root, relative to it. */
    [[nodiscard]] static QStringList relativeTo(const QStringList &list, const QString &root);

    /** The paths a folder holds, as listed (ProjectFilesModel::childPaths()). */
    using ChildPaths = std::function<QStringList(const QString &folderPath)>;
    /** @p wanted (what is checked in a project that does not sync: whole folders or files) with @p path checked or
     *  unchecked. Unchecking inside a checked folder keeps the rest of it, as listed in @p children. */
    [[nodiscard]] static QStringList withWanted(QStringList wanted, const QString &path, bool checked, const ChildPaths &children);
    /** How the check box of @p path shows @p wanted: checked when it or a folder holding it is wanted, partly when it is a
     *  folder with something wanted inside. */
    [[nodiscard]] static Qt::CheckState wantedState(const QStringList &wanted, const QString &path, bool isFolder);
    /** What is left out of the project's folder @p root when only @p wanted syncs, as the selective sync list writes it:
     *  every item listed in @p children neither wanted nor holding something wanted. */
    [[nodiscard]] static QStringList exclusionsFor(const QStringList &wanted, const QString &root, const ChildPaths &children);
    [[nodiscard]] int itemCount() const;

Q_SIGNALS:
    /** The project, its name or its state changed: the tab's title and icon follow. */
    void titleChanged();
    void itemCountChanged();
    /** A box checked or unchecked in project @p id, not in the folder yet: it is checked with @p exclusions (relative
     *  to its folder, «path/») left out. */
    void syncChosenRequested(qint64 id, const QStringList &exclusions);

private:
    [[nodiscard]] QString fullTitle() const;
    /** Lists @p folderPath in the CDE; with @p update, one already listed, only to bring its items up to date. */
    void list(const QString &folderPath, bool update = false);
    /** The entries of @p folderPath not owned by another project (a subproject inside it). */
    [[nodiscard]] QList<ProjectFilesModel::Entry> ownEntries(const QString &folderPath, const QList<ProjectFilesModel::Entry> &entries) const;
    /** The state of @p path with its check box. */
    [[nodiscard]] ProjectFilesModel::Status stateOf(const QString &path, bool isFolder) const;
    /** What the sync is doing with @p path, without the check box. */
    [[nodiscard]] ProjectFilesModel::Status syncStateOf(const QString &path, bool isFolder) const;
    /** A check box was clicked: @p path syncs on this computer or not. */
    void setChecked(const QString &path, bool isFolder, bool checked);
    [[nodiscard]] QModelIndex selectedIndex() const;
    void refreshDetail();
    void openLocal(const QModelIndex &index);
    void scheduleRefresh();
    void refresh();
    /** Lists the project again when what was asked no longer holds: @p afterSync, only if it failed and it is checked. */
    void relistIfStale(bool afterSync);
    void showMessage();
    void openItem(const QModelIndex &index);

    const ProjectsModel *_projects;
    const ProjectSyncTracker *_tracker; // the progress of what is being synced
    const FileActivityModel *_activity;
    ProjectFilesModel *_model;
    QTreeView *_view;
    QLabel *_message;
    QTimer *_refreshTimer;
    QTimer *_slowTimer; // the message says why the listing may be waiting
    QElapsedTimer _rootListing; // since the project's folder was asked for
    FileDetailPanel *_detail;
    QPointer<Folder> _folder;
    qint64 _projectId = 0;
    QStringList _blackList; // sorted, read again on each refresh
    QHash<QString, QPointer<LsColJob>> _jobs; // folder → its listing in progress
    QSet<QString> _changedFolders; // folders where the sync run in progress brought something
    std::function<void(const QString &path)> _showInFileManager = showInFileManager; // «Show»
    QString _rootError; // why the project's folder could not be listed
    bool _rootMissing = false; // the CDE has no folder for the project in the account's files
    QString _folderError; // the last folder inside the project that could not be opened, and why
    bool _listedChecked = false; // whether the project was checked when it was listed
    QStringList _wanted; // what is checked in a project that does not sync yet: what syncs
};

} // namespace OCC
