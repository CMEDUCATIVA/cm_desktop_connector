/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "mainwindowutils.h"

#include <QAbstractItemModel>
#include <QElapsedTimer>
#include <QHash>
#include <QJsonArray>
#include <QList>
#include <QSet>

#include <functional>
#include <optional>

namespace OCC
{

/**
 * @brief The projects of the CDE as a tree, for the «Projects» tab of the main window (UI-87).
 *
 * The list and the saved choice come from the desktop gateway (GET <account url>/cmdc/proyectos, see setProjects()).
 * The model keeps the choice being edited: checking a project checks its children and grandchildren, unchecking
 * removes them, and a parent with a mixed choice below shows as partially checked. undo() goes back to the saved
 * choice. What is on this computer (setLocalUsage()), what is still to transfer (setTransfers()) and the state of the
 * sync folder (setFolderState()) give the «Synced», «On this computer», «Pending» and «Modified» columns.
 */
class ProjectsModel : public QAbstractItemModel
{
    Q_OBJECT

public:
    enum Column {
        Number,
        Name,
        Synced,
        Size,
        OnComputer,
        Pending,
        Modified,
        ColumnCount,
    };
    Q_ENUM(Column)

    enum Role {
        IdRole = Qt::UserRole + 1,
        StateRole, // State
        ProgressRole, // double 0–100 for «Synced», or -1 when the project does not sync
        BusyRole, // bool: something is under way but its percentage is not known yet; the banner moves
        SortRole,
    };

    enum class State {
        NotSynced,
        AddedOnSave,
        RemovedOnSave,
        Removing, // unchecked and applied: its folder leaves this computer in the next sync
        Ok,
        Checking, // the sync searches for changes and has not checked all of it yet
        Syncing,
        Paused,
        NotAllSynced, // synced, except what cannot be synced because of its name
        Error,
    };
    Q_ENUM(State)

    enum class FolderState {
        Ok,
        Syncing,
        Paused,
        Error,
    };
    Q_ENUM(FolderState)

    struct Project {
        qint64 id = 0;
        qint64 parentId = 0;
        QString name;
        QString identifier;
        QString folderName; // the project's folder inside the sync folder
        qint64 bytes = -1; // size in the CDE; -1 when the gateway does not give it
    };

    /** What a project still has to transfer in the current sync run. */
    struct Transfer {
        qint64 upBytes = 0; // still to upload in the current run
        qint64 downBytes = 0; // still to download in the current run
        int errors = 0;
        qint64 runBytes = 0; // all the content the current run transfers
        qint64 movingBytes = 0; // what already went of the files being transferred now
        int itemsLeft = 0; // items of the current run not finished yet, folders and placeholders included
        int runItems = 0; // all the items of the current run
        int foundItems = 0; // found so far while the run explores the folders, before it starts transferring
        int notSynced = 0; // items the run could not sync because of their name; not errors
    };

    explicit ProjectsModel(QObject *parent = nullptr);

    /**
     * The «proyectos» array of the gateway: id, padre, nombre, identificador, carpeta, bytes, elegido. With
     * @p afterChoice (the answer to a choice), the projects that entered or left the folder show their progress until
     * runEnded().
     */
    void setProjects(const QJsonArray &projects, bool afterChoice = false);
    /** A sync run of the folder ended well: what the applied choice had to do is done. */
    void runEnded();
    /** Some banner shows something under way: the list repaints it while it moves. */
    [[nodiscard]] bool hasWork() const;
    void setLocalUsage(const QHash<QString, MainWindowUtils::LocalUsage> &usage);
    /** What the sync run transfers, per folder name; @p exploring while it is still exploring the folders. */
    void setTransfers(const QHash<QString, Transfer> &transfers, bool exploring = false);
    void setFolderState(FolderState state);
    /** How far the search for changes has gone in a project's folder: ProjectSyncTracker::checkingProgress(). */
    using CheckingOf = std::function<std::optional<double>(const QString &folderName)>;
    /** Where the search for changes is: read again each time the transfers change (setTransfers()). */
    void setCheckingOf(CheckingOf checkingOf);

    /** Checks or unchecks @p id with all its descendants. A project checked syncs whole: wholeChoice(). */
    void setChosen(qint64 id, bool chosen);
    /** Checks or unchecks exactly @p ids («Select all» / «Clear all» of the visible list). */
    void setChosen(const QList<qint64> &ids, bool chosen);
    /** The projects checked since their choice was last applied: all their files sync, so withInnerExclusions() drops
     *  what was left out inside them. */
    [[nodiscard]] QList<qint64> wholeChoice() const;
    /** @p id was checked from its contents, with some of them left out: those stay out. */
    void keepInnerExclusionsOf(qint64 id);
    /** The choice of @p ids is applied: what is unchecked inside them from now on stays out again. */
    void forgetWholeChoice(const QList<qint64> &ids);
    /** The first time on this computer: nothing checked and nothing in the folder, whatever the CDE remembers. */
    void startFromScratch();
    /** Checks exactly @p ids, those still in the list: the checks made on an older list survive a newer one. */
    void restoreChoice(const QList<qint64> &ids);

    [[nodiscard]] bool isChanged() const;
    [[nodiscard]] QList<qint64> chosenIds() const;
    [[nodiscard]] bool isChosen(qint64 id) const;
    [[nodiscard]] bool isSaved(qint64 id) const;
    [[nodiscard]] const Project *project(qint64 id) const;
    [[nodiscard]] QModelIndex indexOf(qint64 id, int column = Name) const;
    [[nodiscard]] State state(qint64 id) const;
    /** 0–100 for a project in the folder: how much of it is up to date. -1 when it does not sync. */
    [[nodiscard]] double progress(qint64 id) const;
    /**
     * 0–100: how far a sync run has gone with @p transfer, of a project, a folder or a file. Each item weighs its
     * content plus itemProgressBytes, so folders and placeholders move it as well as the bytes of the files, and the
     * bytes already gone of the files being transferred count. -1 when the run has no items there.
     */
    [[nodiscard]] static double progressOf(const Transfer &transfer);
    /** The banner while the search for changes checks something: with @p percent, or without when it is -1. */
    [[nodiscard]] static QString checkingText(double percent);
    /** @p percent with one decimal, rounded down, so that it reads «100,0» only when it is whole: «97,5». */
    [[nodiscard]] static QString percentText(double percent);
    /** The colour of a project's folder in @p state: blue while it is in the folder, like the folders inside it;
     *  grey when it does not sync or is being added or taken out. */
    [[nodiscard]] static QColor folderColor(State state);
    [[nodiscard]] Transfer transfer(qint64 id) const;
    [[nodiscard]] MainWindowUtils::LocalUsage localUsage(qint64 id) const;
    /** The folder names of the projects already in the folder (saved choice). */
    [[nodiscard]] QStringList savedFolderNames() const;
    /** @p projectExclusions (excludedFolders()) with the folders of @p current unchecked inside a project, except
     *  inside a project of wholeChoice(). */
    [[nodiscard]] QStringList withInnerExclusions(const QStringList &projectExclusions, const QStringList &current) const;
    /** @p relative (entries inside a project's folder, «path/») as the selective sync list writes them for its folder
     *  @p folderName. */
    [[nodiscard]] static QStringList innerExclusions(const QString &folderName, const QStringList &relative);
    /**
     * The folders that must not be created on this computer, as entries of the selective sync blacklist («name/»):
     * every project not in the saved choice or, with @p everything, every project. A folder that contains the folder
     * of a saved project stays out of the list, so that the saved one can still sync.
     */
    [[nodiscard]] QStringList excludedFolders(bool everything = false) const;
    /** The project whose folder holds @p relativePath (a path in the sync folder), the deepest one; 0 for none. */
    [[nodiscard]] qint64 projectForPath(const QString &relativePath) const;

    [[nodiscard]] int projectCount() const;
    /** The outline number of a project: «2» for the second by name, «2.1» for its first child, «2.1.1»… It follows
     *  the names of the whole list, so it stays the same whatever the search, the filter or the order. */
    [[nodiscard]] QString number(qint64 id) const;
    /** Every project, parents before their children, shown in the list or not. */
    [[nodiscard]] QList<qint64> allIds() const;
    /** Top-level projects in the list: they are added a page at a time (fetchMore()), sorted by name. */
    [[nodiscard]] int shownRootCount() const;
    /** Adds the top-level projects not in the list yet: for a search, a filter or another order. */
    void showAll();
    [[nodiscard]] int chosenCount() const;
    [[nodiscard]] qint64 chosenServerBytes() const;
    [[nodiscard]] qint64 chosenLocalBytes() const;

    /** As the gateway names the folders when it gives no «carpeta»: what Windows does not allow becomes «-». */
    [[nodiscard]] static QString folderNameFor(const QString &name, const QString &identifier);

    [[nodiscard]] QModelIndex index(int row, int column, const QModelIndex &parent = {}) const override;
    [[nodiscard]] QModelIndex parent(const QModelIndex &child) const override;
    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] int columnCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] bool canFetchMore(const QModelIndex &parent) const override;
    void fetchMore(const QModelIndex &parent) override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;

Q_SIGNALS:
    /** The choice, the sizes or the transfers changed: the summary and the buttons follow. */
    void summaryChanged();
    /** A project was checked or unchecked (setChosen()): not when a list arrives or a choice is restored. */
    void choiceEdited();
    /** A list of projects arrived (setProjects()): names and folders may have changed, even if the rows did not. */
    void projectsChanged();

private:
    [[nodiscard]] QList<qint64> descendants(qint64 id) const;
    [[nodiscard]] Qt::CheckState checkState(qint64 id) const;
    [[nodiscard]] QVariant displayText(const Project &p, int column) const;
    /** The banner of a project that syncs: its percentage, or what the run is doing before it can count. */
    [[nodiscard]] QString syncingText(const Project &p) const;
    /** Seconds since the choice differs from the CDE's. */
    [[nodiscard]] qint64 choiceSeconds() const;
    [[nodiscard]] QVariant sortValue(const Project &p, int column) const;
    [[nodiscard]] QIcon folderIcon(State state) const;
    void allRowsChanged();
    [[nodiscard]] bool isShown(qint64 id) const;
    [[nodiscard]] bool isBusy(qint64 id) const;
    /** How far the search for changes has gone in @p id's folder; std::nullopt when it is not being checked. */
    [[nodiscard]] std::optional<double> checking(qint64 id) const;
    void build(const QJsonArray &projects);
    /** Starts the clock of a choice that differs from the CDE's, or stops it when they agree again. */
    void followChoiceClock();

    QList<Project> _projects;
    QHash<qint64, int> _index; // id → position in _projects
    QList<qint64> _roots; // projects without a parent in the list, by name
    int _shownRoots = 0; // how many of _roots the list has (a page at a time)
    QHash<qint64, QString> _number; // id → outline number, see number()
    QHash<qint64, int> _outlinePosition; // id → position in the numbered outline: the order of the «No.» column
    QHash<qint64, QList<qint64>> _children;
    QHash<qint64, int> _row; // id → row among its siblings
    QSet<qint64> _chosen; // the choice being edited
    QSet<qint64> _chosenWhole; // checked since the choice was applied: they sync with all their files
    QSet<qint64> _saved; // the choice kept in the CDE
    QSet<qint64> _applied; // entered or left the folder with the last choice, until a sync run ends well
    QHash<QString, MainWindowUtils::LocalUsage> _usage; // folder name → what is on this computer
    QHash<QString, Transfer> _transfers; // folder name → what is still to transfer
    bool _exploring = false; // the sync run is exploring the folders: how many items it will have is not known yet
    CheckingOf _checkingOf;
    QElapsedTimer _choiceClock; // since the choice differs from the one in the CDE, until the CDE applies it
    FolderState _folderState = FolderState::Ok;
};

} // namespace OCC
