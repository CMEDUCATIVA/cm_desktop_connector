/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QString>

#include <optional>

namespace OCC
{

class SyncFileItem;

/**
 * @brief What last happened to one file of the sync folder, for the «Activity» tab (UI-87).
 *
 * The «Activity» tab shows files only, one row per file with its latest state. This value is that row: it comes from
 * a sync item (fromSyncItem()) or from a file downloaded on opening it, and it is kept between sessions as JSON.
 */
struct FileActivity {
    enum class Action {
        Upload, // a new file of this computer sent to the CDE
        Change, // a change made on this computer sent to the CDE
        Download, // from the CDE: changed there, or downloaded on opening it
        Delete,
    };

    enum class Status {
        Done,
        InProgress,
        Error,
        Conflict,
    };

    QString path; // relative to the sync folder, «Project/folder/file.dwg»
    Action action = Action::Change;
    Status status = Status::Done;
    double progress = 0.0; // 0–100 while in progress
    qint64 bytes = 0;
    QDateTime time;
    QString message; // why it failed

    /** The activity of a sync item, or nothing for what is not a file transfer (folders, placeholders, ignored, or a
     *  file that leaves this computer because its project is no longer chosen). */
    [[nodiscard]] static std::optional<FileActivity> fromSyncItem(const SyncFileItem &item);

    [[nodiscard]] QJsonObject toJson() const;
    /** Nothing when @p object has no path or no valid time. */
    [[nodiscard]] static std::optional<FileActivity> fromJson(const QJsonObject &object);

    bool operator==(const FileActivity &other) const = default;
};

} // namespace OCC
