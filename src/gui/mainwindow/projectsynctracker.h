/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "projectsmodel.h"
#include "syncfileitem.h"

#include <QElapsedTimer>
#include <QHash>
#include <QMap>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QStringList>

#include <chrono>
#include <optional>

class QTimer;

namespace OCC
{

class Folder;
class ProgressInfo;
class SyncEngine;
class SyncJournalDb;

/**
 * @brief Follows the sync runs of a folder and keeps, per project (the first folder of each path), what is still to
 * upload and download, how far the run has gone and how many files failed, for the «Pending» and «Synced» columns of
 * the «Projects» tab.
 *
 * A run starts with the list of items about to propagate (addPending()); each completed item is subtracted
 * (complete()), and a failed one counts as an error of its project until the next run; one that cannot be synced
 * because of its name (not valid on this computer or in the CDE, or clashing with another) counts apart, as not synced,
 * and keeps why (notSynced()). progress() adds what already went of the files being transferred. finish() drops what
 * was not transferred, keeping the errors and what was not synced. Placeholders of
 * virtual files and folders transfer no bytes, but count as items, so a run of only those also shows its percentage.
 *
 * While a run searches for changes it checks every item, changed or not, and a folder only once everything inside it
 * is checked. checkingProgress() says what is not checked yet and how far the search has gone under a folder, against
 * what the last sync noted under it.
 */
class ProjectSyncTracker : public QObject
{
    Q_OBJECT

public:
    explicit ProjectSyncTracker(QObject *parent = nullptr);

    /** Follows @p folder's sync engine instead of the previous folder's; nullptr follows none. */
    void setFolder(Folder *folder);
    /** Follows @p engine, whose journal is @p journal, instead of the previous engine; nullptr follows none. */
    void follow(SyncEngine *engine, SyncJournalDb *journal);
    [[nodiscard]] QHash<QString, ProjectsModel::Transfer> transfers() const;
    /** The current run under @p path, a folder or a file (relative to the sync folder): its items, what they still
     *  have to transfer and what already went. Without errors, which are counted per project. */
    [[nodiscard]] ProjectsModel::Transfer transferUnder(const QString &path) const;
    /** What the last run could not sync because of its name: path (relative to the sync folder) → why. */
    [[nodiscard]] QMap<QString, QString> notSynced() const;
    /** The run is exploring the folders: what it will transfer is being found (foundItems). */
    [[nodiscard]] bool exploring() const;
    /**
     * While the run searches for changes, from checkingShowDelay on (the first search of the session at once): how
     * far the search has gone under @p path, a folder or a file relative to the sync folder; an empty @p path is the
     * whole folder. std::nullopt when it is not being checked: no search, a search that has not lasted long enough,
     * or @p path already checked. -1 when no percentage is known: a file, a folder where the last sync noted nothing,
     * or anything of a followed folder before its first search of the session. Otherwise 0 to checkingPercentCap:
     * the items checked against those noted, so it never goes back while the search lasts.
     */
    [[nodiscard]] std::optional<double> checkingProgress(const QString &path, bool isFolder) const;
    /** How long a search for changes lasts before checkingProgress() says anything (checkingShowDelay). */
    void setCheckingShowDelay(std::chrono::milliseconds delay);

public Q_SLOTS:
    /** A run starts: it explores the folders first, checking what the journal noted. The engine says so with its
     *  first progress of the search for changes (ProgressInfo::Discovery). */
    void start();
    /** A run starts, checking @p knownPaths: what the last sync noted (paths relative to the sync folder). */
    void startWith(const QStringList &knownPaths);
    /** The exploration found @p item; counted while it explores, if the run will sync it. */
    void discover(const OCC::SyncFileItemPtr &item);
    void addPending(const OCC::SyncFileItemVector &items);
    void complete(const OCC::SyncFileItemPtr &item);
    void progress(const OCC::ProgressInfo &info);
    void finish(bool success = true);
    void reset();

Q_SIGNALS:
    void changed();
    /** A sync run ended; @p success is false when it failed or was stopped. */
    void runEnded(bool success);

private:
    struct Pending {
        QString project;
        qint64 bytes = 0;
        bool up = false;
    };

    [[nodiscard]] static bool transfersContent(const SyncFileItem &item);
    [[nodiscard]] static bool countsInRun(const SyncFileItem &item);
    /** It failed because of its name: not valid on this computer or in the CDE, or clashing with another. */
    [[nodiscard]] static bool failedForItsName(const SyncFileItem &item);
    void sumMoving(const QString &project);
    /** What the journal of the folder noted in the last sync: every item, relative to the sync folder. */
    [[nodiscard]] QStringList knownPaths() const;
    /** @p path was checked by the search: counted once, in each folder that holds it. */
    void markChecked(const QString &path);
    void stopChecking();
    /** The search for changes has lasted checkingShowDelay, or is the first of the session: what it has not checked
     *  yet is shown. */
    [[nodiscard]] bool checkingShown() const;
    /** A folder is followed and no search for changes has started since: nothing of it is known to be up to date. */
    [[nodiscard]] bool awaitingFirstSearch() const;

    QPointer<Folder> _folder;
    QPointer<SyncEngine> _engine;
    QPointer<SyncJournalDb> _journal;
    QHash<QString, qint64> _run; // every item counted in the current run → the bytes it transfers
    QSet<QString> _found; // items found while the run explores, before it transfers
    bool _exploring = false;
    QTimer *_foundTimer; // what is found is shown this often at most: an exploration finds thousands of items quickly
    QTimer *_checkingTimer; // announces the moment a search for changes has lasted checkingShowDelay
    QElapsedTimer _checkingClock; // since the search for changes started; invalid when there is none
    std::chrono::milliseconds _checkingShowDelay;
    bool _searchedThisSession = false; // a search for changes of the followed folder ended since it is followed
    QSet<QString> _checked; // items checked by the current search
    QHash<QString, int> _knownUnder; // folder ("" for the sync folder) → items the last sync noted inside it
    QHash<QString, int> _checkedUnder; // folder ("" for the sync folder) → items inside it checked by the search
    QHash<QString, Pending> _pending; // file → what it still has to transfer
    QHash<QString, qint64> _moving; // file being transferred → bytes already transferred
    QHash<QString, ProjectsModel::Transfer> _transfers; // project folder → totals
    QMap<QString, QString> _notSynced; // path → why it was not synced
};

} // namespace OCC
