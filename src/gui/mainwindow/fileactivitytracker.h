/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "syncfileitem.h"

#include <QObject>
#include <QPointer>

class QTimer;

namespace OCC
{

class FileActivityModel;
class Folder;
class ProgressInfo;

/**
 * @brief Fills the «Activity» tab (FileActivityModel) from a sync folder and keeps it between sessions.
 *
 * It follows the folder's sync engine (files being transferred and completed, with their errors and conflicts) and
 * the files downloaded on opening them, which do not go through a sync run. The rows of each account are kept in
 * a JSON file of the configuration folder (setHistoryPath()), written a moment after the last change.
 */
class FileActivityTracker : public QObject
{
    Q_OBJECT

public:
    FileActivityTracker(FileActivityModel *model, QObject *parent = nullptr);
    ~FileActivityTracker() override;

    /** Follows @p folder instead of the previous one and shows the activity kept for its account; nullptr follows none. */
    void setFolder(Folder *folder);
    /** Where the rows are kept; the rows already there are shown. An empty path keeps nothing. */
    void setHistoryPath(const QString &path);

public Q_SLOTS:
    void itemCompleted(const OCC::SyncFileItemPtr &item);
    void progress(const OCC::ProgressInfo &info);
    void runFinished();
    void fileHydrated(const QString &relativePath, qint64 bytes);
    /** A file opened in the Explorer is being downloaded: @p received of @p total bytes so far. */
    void hydrationProgress(const QString &relativePath, qint64 received, qint64 total);
    void hydrationFailed(const QString &relativePath, const QString &error);
    /** Writes the rows now, if they changed since the last time. */
    void save();

private:
    FileActivityModel *_model;
    QPointer<Folder> _folder;
    QString _historyPath;
    QTimer *_saveTimer;
    bool _unsaved = false; // the rows changed since they were last written
};

} // namespace OCC
