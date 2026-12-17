/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "progressdispatcher.h"
#include "syncresult.h"

#include <QDateTime>
#include <QMap>
#include <QTimer>
#include <QWidget>

#include <optional>

class QLabel;
class QProgressBar;
class QToolButton;

namespace OCC
{

class Folder;

/**
 * @brief The right column of the information panel (UI-87): the sync state and its controls, like a player.
 *
 * Pause/resume (filled with the colour of the state), «Sync now», «Pause for…» (30 minutes, 2 hours, 8 hours, until
 * tomorrow) and «Light mode» (limits the transfer speed). Below, one line that changes with the moment: the last sync,
 * the speeds and remaining time while transferring, when a timed pause ends, the number of files with errors, or of
 * those not synced because of their name (setNotSynced()): a warning, not an error, with each one and why in its tip.
 *
 * It reads the state from FolderMan and ProgressDispatcher and acts through the existing functions (Folder::setSyncPaused,
 * FolderMan::forceSyncForFolder, ConfigFile bandwidth limits); it keeps no sync state of its own except the timed pause.
 */
class SyncControlPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SyncControlPanel(QWidget *parent = nullptr);

    [[nodiscard]] SyncResult::Status status() const;
    [[nodiscard]] bool isPaused() const;
    /** A folder still waits for the list of projects of the CDE before its first sync (Folder::isWaitingForProjects). */
    [[nodiscard]] bool isWaitingForProjects() const;
    /** No account yet: everything disabled and «No account». */
    void setNoAccount(bool noAccount);
    /** The account is logged out: everything disabled and «Logged out». */
    void setSignedOut(bool signedOut);
    /** There is a choice of projects to apply: the sync button stays enabled (even while paused) and says so. */
    void setChoicePending(bool pending);
    [[nodiscard]] bool isChoicePending() const;
    /** What the last sync could not sync because of its name: path → why (ProjectSyncTracker::notSynced()). */
    void setNotSynced(const QMap<QString, QString> &notSynced);
    /** How far the search for changes has gone in the whole folder (ProjectSyncTracker::checkingProgress()): the bar
     *  shows it; -1 moves it without a percentage; std::nullopt hides it. */
    void setChecking(std::optional<double> percent);
    /** The bar below the buttons: shown while transferring and while the search for changes is shown. */
    [[nodiscard]] const QProgressBar *progressBar() const;

public Q_SLOTS:
    void refresh();
    void setPaused(bool paused);
    void syncNow();

Q_SIGNALS:
    void statusChanged();
    void showErrorsRequested();
    /** The sync button or F5: the window decides whether to apply the projects choice or to sync. */
    void syncRequested();

private:
    void slotProgress(const QString &folder, const OCC::ProgressInfo &progress);
    void pauseFor(const QDateTime &resumeAt);
    void setLightMode(bool on);
    [[nodiscard]] QList<Folder *> folders() const;
    [[nodiscard]] QString lastSyncText() const;

    QLabel *_stateIcon = nullptr;
    QLabel *_state = nullptr;
    QToolButton *_pause = nullptr;
    QToolButton *_sync = nullptr;
    QToolButton *_pauseFor = nullptr;
    QToolButton *_light = nullptr;
    QProgressBar *_progress = nullptr;
    QLabel *_line = nullptr;

    QTimer _resumeTimer;
    QTimer _refreshTimer;
    QDateTime _resumeAt;
    struct Transfer {
        qint64 totalSize = 0;
        qint64 completedSize = 0;
        qint64 bandwidth = 0; // bytes per second
        quint64 etaMs = 0;
        bool active = false;
    };
    Transfer _transfer;
    bool _noAccount = false;
    bool _signedOut = false;
    bool _choicePending = false;
    QMap<QString, QString> _notSynced;
    std::optional<double> _checking;
    SyncResult::Status _status = SyncResult::Undefined;
};

} // namespace OCC
