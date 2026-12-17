/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "fileactivity.h"
#include "syncfileitem.h"

#include <array>
#include <utility>

using namespace Qt::StringLiterals;

namespace OCC
{

namespace
{

// The names kept in the JSON file: they must not change between versions.
constexpr std::array actionNames{
    std::pair{FileActivity::Action::Upload, "upload"},
    std::pair{FileActivity::Action::Change, "change"},
    std::pair{FileActivity::Action::Download, "download"},
    std::pair{FileActivity::Action::Delete, "delete"},
};
constexpr std::array statusNames{
    std::pair{FileActivity::Status::Done, "done"},
    std::pair{FileActivity::Status::InProgress, "progress"},
    std::pair{FileActivity::Status::Error, "error"},
    std::pair{FileActivity::Status::Conflict, "conflict"},
};

template<typename Enum, std::size_t N>
QString nameOf(const std::array<std::pair<Enum, const char *>, N> &names, Enum value)
{
    for (const auto &[key, name] : names) {
        if (key == value) {
            return QString::fromLatin1(name);
        }
    }
    return {};
}

template<typename Enum, std::size_t N>
std::optional<Enum> valueOf(const std::array<std::pair<Enum, const char *>, N> &names, const QString &name)
{
    for (const auto &[key, text] : names) {
        if (name == QLatin1String(text)) {
            return key;
        }
    }
    return std::nullopt;
}

} // namespace

std::optional<FileActivity> FileActivity::fromSyncItem(const SyncFileItem &item)
{
    // A file that leaves this computer because its project is no longer chosen was not deleted: it stays in the CDE.
    if (item.isDirectory() || item._status == SyncFileItem::FileIgnored || item._isSelectiveSync) {
        return std::nullopt;
    }
    switch (item._instruction) {
    case CSYNC_INSTRUCTION_NEW:
    case CSYNC_INSTRUCTION_SYNC:
    case CSYNC_INSTRUCTION_CONFLICT:
    case CSYNC_INSTRUCTION_TYPE_CHANGE:
    case CSYNC_INSTRUCTION_REMOVE:
    case CSYNC_INSTRUCTION_RENAME:
    case CSYNC_INSTRUCTION_ERROR:
        break;
    default:
        return std::nullopt; // metadata only, nothing transferred
    }
    // A new placeholder of a file not downloaded: the file is only listed, nothing happened to it.
    if (item._type == ItemTypeVirtualFile && item._instruction == CSYNC_INSTRUCTION_NEW && item._direction == SyncFileItem::Down) {
        return std::nullopt;
    }

    FileActivity activity;
    activity.path = item._instruction == CSYNC_INSTRUCTION_RENAME && !item._renameTarget.isEmpty() ? item._renameTarget : item._file;
    if (item._instruction == CSYNC_INSTRUCTION_REMOVE) {
        activity.action = Action::Delete;
    } else if (item._direction == SyncFileItem::Down) {
        activity.action = Action::Download;
    } else {
        activity.action = item._instruction == CSYNC_INSTRUCTION_NEW ? Action::Upload : Action::Change;
    }
    if (item._status == SyncFileItem::Conflict || item._status == SyncFileItem::FileNameClash) {
        activity.status = Status::Conflict;
    } else if (item.hasErrorStatus() || item._instruction == CSYNC_INSTRUCTION_ERROR) {
        activity.status = Status::Error;
    }
    activity.bytes = item._size;
    activity.time = QDateTime::currentDateTime();
    activity.message = item._errorString;
    return activity;
}

QJsonObject FileActivity::toJson() const
{
    return {
        {u"path"_s, path},
        {u"action"_s, nameOf(actionNames, action)},
        {u"status"_s, nameOf(statusNames, status)},
        {u"bytes"_s, bytes},
        {u"time"_s, time.toUTC().toString(Qt::ISODate)},
        {u"message"_s, message},
    };
}

std::optional<FileActivity> FileActivity::fromJson(const QJsonObject &object)
{
    FileActivity activity;
    activity.path = object.value(u"path"_s).toString();
    activity.time = QDateTime::fromString(object.value(u"time"_s).toString(), Qt::ISODate);
    const auto action = valueOf(actionNames, object.value(u"action"_s).toString());
    const auto status = valueOf(statusNames, object.value(u"status"_s).toString());
    if (activity.path.isEmpty() || !activity.time.isValid() || !action || !status) {
        return std::nullopt;
    }
    activity.time = activity.time.toLocalTime();
    activity.action = *action;
    activity.status = *status;
    activity.bytes = object.value(u"bytes"_s).toInteger();
    activity.message = object.value(u"message"_s).toString();
    return activity;
}

} // namespace OCC
