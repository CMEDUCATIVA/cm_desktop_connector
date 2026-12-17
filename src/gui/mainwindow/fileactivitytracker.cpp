/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "fileactivitytracker.h"
#include "account.h"
#include "accountstate.h"
#include "configfile.h"
#include "fileactivitymodel.h"
#include "folder.h"
#include "mainwindowmetrics.h"
#include "mainwindowutils.h"
#include "progressdispatcher.h"
#include "syncengine.h"

#include <QTimer>

#include <algorithm>

namespace OCC
{

namespace Metrics = MainWindowMetrics;

FileActivityTracker::FileActivityTracker(FileActivityModel *model, QObject *parent)
    : QObject(parent)
    , _model(model)
    , _saveTimer(new QTimer(this))
{
    _saveTimer->setSingleShot(true);
    _saveTimer->setInterval(Metrics::activitySaveDelay);
    connect(_saveTimer, &QTimer::timeout, this, &FileActivityTracker::save);
    connect(_model, &FileActivityModel::activitiesChanged, this, [this] {
        _unsaved = true;
        _saveTimer->start();
    });
}

FileActivityTracker::~FileActivityTracker()
{
    save();
}

void FileActivityTracker::setFolder(Folder *folder)
{
    if (_folder == folder) {
        return;
    }
    if (_folder) {
        disconnect(&_folder->syncEngine(), nullptr, this, nullptr);
        disconnect(&_folder->vfs(), nullptr, this, nullptr);
    }
    _folder = folder;
    const auto *accountState = folder ? folder->accountState() : nullptr;
    setHistoryPath(accountState ? MainWindowUtils::activityHistoryPath(ConfigFile().configPath(), accountState->account()->id()) : QString());
    if (!folder) {
        return;
    }
    auto *engine = &folder->syncEngine();
    connect(engine, &SyncEngine::itemCompleted, this, [this](const SyncFileItemPtr &item) {
        itemCompleted(item);
    });
    connect(engine, &SyncEngine::transmissionProgress, this, &FileActivityTracker::progress);
    connect(engine, &SyncEngine::finished, this, &FileActivityTracker::runFinished);
    connect(&folder->vfs(), &Vfs::fileHydrated, this, &FileActivityTracker::fileHydrated);
    connect(&folder->vfs(), &Vfs::hydrationProgress, this, &FileActivityTracker::hydrationProgress);
    connect(&folder->vfs(), &Vfs::failureHydrating, this, [this](int, int, const QString &error, const QString &relativePath) {
        hydrationFailed(relativePath, error);
    });
}

void FileActivityTracker::setHistoryPath(const QString &path)
{
    if (path == _historyPath) {
        return;
    }
    save(); // what the previous account did stays with it
    _historyPath = path;
    _model->setJson(path.isEmpty() ? QJsonArray() : MainWindowUtils::loadJsonArray(path));
    _unsaved = false;
    _saveTimer->stop();
}

void FileActivityTracker::itemCompleted(const SyncFileItemPtr &item)
{
    if (!item) {
        return;
    }
    if (const auto activity = FileActivity::fromSyncItem(*item)) {
        _model->record(*activity);
    }
}

void FileActivityTracker::progress(const ProgressInfo &info)
{
    for (const auto &current : info._currentItems) {
        auto activity = FileActivity::fromSyncItem(current._item);
        if (!activity || activity->action == FileActivity::Action::Delete) {
            continue;
        }
        const auto total = current._progress.completed() + current._progress.remaining();
        activity->status = FileActivity::Status::InProgress;
        activity->progress = total > 0 ? Metrics::percentFull * static_cast<double>(current._progress.completed()) / static_cast<double>(total) : 0.0;
        _model->record(*activity);
    }
}

void FileActivityTracker::runFinished()
{
    _model->dropUnfinished();
}

void FileActivityTracker::fileHydrated(const QString &relativePath, qint64 bytes)
{
    FileActivity activity;
    activity.path = relativePath;
    activity.action = FileActivity::Action::Download;
    activity.bytes = bytes;
    activity.time = QDateTime::currentDateTime();
    _model->record(activity);
}

void FileActivityTracker::hydrationProgress(const QString &relativePath, qint64 received, qint64 total)
{
    FileActivity activity;
    activity.path = relativePath;
    activity.action = FileActivity::Action::Download;
    activity.status = FileActivity::Status::InProgress;
    activity.bytes = total;
    activity.time = QDateTime::currentDateTime();
    activity.progress = total > 0 ? std::clamp(Metrics::percentFull * double(received) / double(total), 0.0, Metrics::percentFull) : 0.0;
    _model->record(activity);
}

void FileActivityTracker::hydrationFailed(const QString &relativePath, const QString &error)
{
    FileActivity activity;
    activity.path = relativePath;
    activity.action = FileActivity::Action::Download;
    activity.status = FileActivity::Status::Error;
    activity.time = QDateTime::currentDateTime();
    activity.message = error;
    _model->record(activity);
}

void FileActivityTracker::save()
{
    _saveTimer->stop();
    if (!_unsaved || _historyPath.isEmpty()) {
        return;
    }
    _unsaved = false;
    MainWindowUtils::saveJsonArray(_historyPath, _model->toJson());
}

} // namespace OCC
