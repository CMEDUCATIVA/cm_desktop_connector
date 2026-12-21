/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QAbstractItemModel>
#include <QColor>
#include <QDateTime>
#include <QHash>
#include <QIcon>
#include <QMap>

#include <functional>
#include <optional>

namespace OCC
{

/**
 * @brief The folders and files of one project, for the second tab of the main window (UI-87).
 *
 * The «Projects» tab shows projects only; this model shows what is inside the selected one: N.º · Name · Synced · Version ·
 * Size · Modified. It has no network: a folder asks for its contents (listingRequested()) the first time it is shown
 * or opened, the tab lists it in the CDE and gives the entries back (setEntries()). A folder shows its entries a page
 * at a time, folders first and then files, by name; they are numbered «1», «1.1», «1.2»… in that order.
 *
 * The state of each item is the state now, not the last thing that happened to it: it comes from a function the tab
 * gives (setStateProvider()) and is read again by refreshStates(). Folders are blue, so that they are not taken for
 * projects; the state is a badge over the icon and the banner of the «Synced» column.
 *
 * The state also says whether an item has a check box and how it is checked: whether it syncs on this computer
 * (a folder is partly checked when something inside it does not). Clicking it only asks (checkRequested()): the tab does the work and
 * the state shows the result.
 */
class ProjectFilesModel : public QAbstractItemModel
{
    Q_OBJECT

public:
    enum Column {
        Number,
        Name,
        Synced,
        Version,
        Size,
        Modified,
        ColumnCount,
    };
    Q_ENUM(Column)

    enum class State {
        NotSynced, // the project or the item is not on this computer
        CloudOnly, // listed in the folder, not downloaded
        Synced,
        Checking, // the sync searches for changes and has not checked it yet
        Syncing, // pending or being transferred
        Error,
        Conflict,
    };
    Q_ENUM(State)

    struct Status {
        State state = State::NotSynced;
        double progress = -1.0; // 0–100 while it is synced; -1 when it is not known yet
        QString message; // why it failed
        bool checkable = false; // it has a check box the user can click
        Qt::CheckState check = Qt::Unchecked; // it syncs on this computer
        bool downloading = false; // being downloaded because it was opened, not by a sync run

        bool operator==(const Status &other) const = default;
    };

    /** The colour of the folders inside a project: yellow, as in the Windows Explorer; the projects are blue. */
    [[nodiscard]] static QColor folderColor();

    /** The property of a file's current version in a listing of the CDE (Escritorio::Multiestado). */
    static constexpr auto versionProperty = "http://cmeducativa.es/ns:version";
    /** How a version number is shown, as the CDE names it: «3» is «V3»; nothing for none. */
    [[nodiscard]] static QString versionText(const QString &number);

    struct Entry {
        QString name;
        bool isFolder = false;
        qint64 bytes = 0;
        QDateTime modified;
        QString version; // the number of a file's current version in the CDE, «3»; empty when unknown and in folders
    };

    /** The status of @p path, a path relative to the sync folder. */
    using StateProvider = std::function<Status(const QString &path, bool isFolder)>;

    explicit ProjectFilesModel(QObject *parent = nullptr);

    /** Shows the contents of @p rootPath, the project's folder in the sync folder; empty shows nothing. */
    void setRoot(const QString &rootPath);
    [[nodiscard]] QString rootPath() const;
    void setStateProvider(StateProvider provider);

    /** The contents of @p folderPath, as listed in the CDE. Ignored when the folder is not in the model. */
    void setEntries(const QString &folderPath, const QList<Entry> &entries);
    /** What the CDE lists now in @p folderPath, already listed: new items get their row in order, items it no longer
     *  lists lose theirs (with what they hold), and the others keep their row and what is open under them, with the
     *  version, size and date of now. Ignored when the folder is not listed. */
    void updateEntries(const QString &folderPath, const QList<Entry> &entries);
    /** The contents of @p folderPath could not be listed: it is asked for again the next time it is opened. */
    void setFailed(const QString &folderPath);
    /** Asks for the listing of the first @p limit folders of @p parent (the project's folder when invalid) not asked
     *  for yet, so that they open at once. */
    void prefetchChildren(const QModelIndex &parent, int limit);
    /** Reads the state of every item again and repaints those that changed. */
    void refreshStates();

    [[nodiscard]] bool isLoaded(const QString &folderPath) const;
    /** The paths of what @p folderPath holds, as listed; empty until it is listed. */
    [[nodiscard]] QStringList childPaths(const QString &folderPath) const;
    /** Entries of the project's folder, shown or not yet; 0 until it is listed. */
    [[nodiscard]] int rootEntryCount() const;
    [[nodiscard]] QString pathOf(const QModelIndex &index) const;
    [[nodiscard]] bool isFolder(const QModelIndex &index) const;
    /** The entry of @p index; an empty one for an invalid index. */
    [[nodiscard]] Entry entryOf(const QModelIndex &index) const;

    /** An entry from the properties of a PROPFIND answer (resourcetype, getcontentlength, size, getlastmodified, fileid). */
    [[nodiscard]] static Entry entryFromDav(const QString &name, const QMap<QString, QString> &properties);
    /** The name of an item of a listing: what follows @p folderHref in @p href, or empty for the folder itself. */
    [[nodiscard]] static QString childName(const QString &href, const QString &folderHref);

    [[nodiscard]] QModelIndex index(int row, int column, const QModelIndex &parent = {}) const override;
    [[nodiscard]] QModelIndex parent(const QModelIndex &child) const override;
    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] int columnCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] bool hasChildren(const QModelIndex &parent = {}) const override;
    [[nodiscard]] bool canFetchMore(const QModelIndex &parent) const override;
    void fetchMore(const QModelIndex &parent) override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    [[nodiscard]] QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

Q_SIGNALS:
    /** @p folderPath (relative to the sync folder) needs its contents listed in the CDE. */
    void listingRequested(const QString &folderPath);
    /** The check box of @p path was clicked: @p checked is what the user wants. */
    void checkRequested(const QString &path, bool isFolder, bool checked);

private:
    struct Node {
        QString path; // relative to the sync folder
        Entry entry;
        int parent = -1; // -1 for the project's folder, which has no row
        int row = 0;
        QString number;
        QList<int> children;
        int shown = 0; // how many of children the view has (a page at a time)
        bool requested = false;
        bool loaded = false;
        bool detached = false; // no longer listed: out of the tree, kept in _nodes so that the ids of the others stay
        Status status;
    };

    /** The order of a folder's contents: folders first, then by name. */
    [[nodiscard]] static bool lessThan(const Entry &a, const Entry &b);
    /** Takes @p id and what it holds out of the tree. */
    void detach(int id);
    /** The rows of the children of @p folderId from @p from on, after one was inserted or removed. */
    void reindex(int folderId, int from);
    /** The outline numbers under @p folderId after its rows changed; repaints the shown ones that changed. */
    void renumber(int folderId);

    [[nodiscard]] const Node *nodeOf(const QModelIndex &index) const;
    [[nodiscard]] QModelIndex indexOfNode(int id, int column = Name) const;
    [[nodiscard]] Status statusOf(const Node &node) const;
    [[nodiscard]] QVariant syncedData(const Node &node, int role) const;
    [[nodiscard]] QIcon icon(const Node &node) const;

    QList<Node> _nodes; // [0] is the project's folder
    QHash<QString, int> _byPath;
    StateProvider _provider;
    mutable QHash<QString, QIcon> _icons;
};

} // namespace OCC
