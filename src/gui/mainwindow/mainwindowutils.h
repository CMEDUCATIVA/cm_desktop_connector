/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QColor>
#include <QDateTime>
#include <QHash>
#include <QIcon>
#include <QJsonArray>
#include <QString>
#include <QStringList>

#include <functional>

class QHeaderView;
class QLabel;
class QLineEdit;
class QObject;
class QWidget;

/**
 * @brief Small helpers shared by the widgets of the main window (UI-87).
 */
namespace OCC::MainWindowUtils
{

/** An Octicon from the resources (:/cmdc/octicons/<name>.svg), painted in @p color. */
[[nodiscard]] QIcon octicon(const QString &name, const QColor &color, int size = 16);

/** @p base with a small Octicon @p badge on a white disc in its bottom right corner, painted in @p color. An empty
 *  @p badge gives @p base as it is. */
[[nodiscard]] QIcon withBadge(const QIcon &base, const QString &badge, const QColor &color);

/** The deepest of @p relativePath and its parents that exists under @p root, as an absolute path; @p root itself
 *  when none does. */
[[nodiscard]] QString nearestExisting(const QString &root, const QString &relativePath);

/** The icon Windows gives the files with the extension @p suffix («dwg», «pdf»…). */
[[nodiscard]] QIcon fileTypeIcon(const QString &suffix);

/** «1,5 GB», «820 MB», «12 KB» with the decimal comma of the interface. */
[[nodiscard]] QString sizeText(qint64 bytes);

/** The time of a WebDAV getlastmodified («Thu, 17 Dec 2026 07:26:31 GMT»); invalid when it cannot be read. */
[[nodiscard]] QDateTime davTime(QString text);

/** «today 15:42», «yesterday 09:10», «tomorrow 08:00», or «10/12/2026 18:00» further away, in local time. */
[[nodiscard]] QString timeText(const QDateTime &time);

/** What a folder really takes on this computer and when a file in it last changed. */
struct LocalUsage {
    qint64 bytes = 0; // placeholders of virtual files (not downloaded) do not count
    QDateTime lastModified; // invalid when nothing is downloaded
};

/**
 * Measures root/name for each of @p names (an empty name is root itself) in a background thread. @p done runs on the
 * GUI thread, and only if @p context still exists.
 */
void scanFolders(QObject *context, const QString &root, const QStringList &names, std::function<void(const QHash<QString, LocalUsage> &)> done);

/**
 * The file in @p configDir with the last list of projects received for @p accountId: the person at the server
 * (Account::userIdAtHostWithPort), so that the account set up again finds its list and another person does not.
 * Characters that a file name cannot hold are replaced.
 */
[[nodiscard]] QString projectsCachePath(const QString &configDir, const QString &accountId);
/** The file in @p configDir with the activity of the files of the account @p accountId («Activity» tab). */
[[nodiscard]] QString activityHistoryPath(const QString &configDir, const QString &accountId);
/** Keeps @p array in @p path, replacing it whole or not at all. */
bool saveJsonArray(const QString &path, const QJsonArray &array);
/** The array kept in @p path; empty when there is none or it cannot be read. */
[[nodiscard]] QJsonArray loadJsonArray(const QString &path);

/** The folder of the project of a path relative to the sync folder: its first folder, or empty for a file at the root. */
[[nodiscard]] QString projectFolderOf(const QString &relativePath);

/**
 * Lets the person widen or narrow every column of @p header (with its model already set): @p nameColumn starts
 * @p nameWidth wide and the last column takes what is left. The widths are kept in the settings under @p key and come
 * back the next time.
 */
void keepColumnWidths(QHeaderView *header, int nameColumn, int nameWidth, const QString &key);

/** A wrapped label in the muted colour, for explanations. */
[[nodiscard]] QLabel *mutedLabel(const QString &text, QWidget *parent);
/** A wrapped label in the error colour, named «error», hidden until showError() gives it a text. */
[[nodiscard]] QLabel *errorLabel(QWidget *parent);
/** Shows @p text in @p label, or hides the label when @p text is empty. */
void showError(QLabel *label, const QString &text);
/** Puts @p text in @p edit unless the user is typing in it (the field keeps what they typed, and the cursor). */
void setTextIfIdle(QLineEdit *edit, const QString &text);
/** A field that hides what is typed, with an eye at its end (the action «showPassword») to see it. */
[[nodiscard]] QLineEdit *passwordField(QWidget *parent);
/** The heading of a page of the account setup and the sign-in: a big Octicon, a title and a muted description. */
[[nodiscard]] QWidget *pageHeading(const QString &icon, QLabel **title, QLabel **description);

} // namespace OCC::MainWindowUtils
