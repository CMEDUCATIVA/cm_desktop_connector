/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QHash>
#include <QJsonArray>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <QWidget>

#include <functional>

class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

namespace OCC
{

class AccountState;
class Folder;

/**
 * @brief Settings → Projects (CM Desktop Connector, UI-68): which projects of the CDE appear in the sync folder.
 *
 * The list and the choice come from the desktop gateway of the CDE (GET/POST <account url>/cmdc/proyectos): the choice
 * is kept in the CDE account, so every computer of the person shows the same projects. Per project: its size in the
 * CDE (and with its children), what is already downloaded here, and «Available»: «When opened» (virtual files,
 * downloaded on demand) or «Always» (pinned: kept on this computer to work offline).
 *
 * Checking a parent checks its children and grandchildren (unchecking removes them); a single child can then be
 * unchecked and the parent shows as partially checked. 15 main projects per page («Show 15 more»). «Select all» and
 * «Clear all» ask first and run as a queue, in batches, with a progress bar over the list and «Cancel».
 */
class ProjectsSettings : public QWidget
{
    Q_OBJECT

public:
    explicit ProjectsSettings(QWidget *parent = nullptr);

    /** What is really on the disk under root/name for each name (virtual-file placeholders do not count), computed
     *  in a background thread; `done` runs on the GUI thread if `context` still exists. */
    static void localSizes(QObject *context, const QString &root, const QStringList &names, std::function<void(const QHash<QString, qint64> &)> done);
    [[nodiscard]] static QString sizeText(qint64 bytes);

public Q_SLOTS:
    void reload();

protected:
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private Q_SLOTS:
    void slotItemChanged(QTreeWidgetItem *item, int column);
    void slotFilter(const QString &text);
    void slotSave();
    void slotUndo();
    void slotSelectAll(bool select);
    void slotQueueStep();
    void slotCancelQueue();
    void slotOpenFolder();
    void slotShowMore();

private:
    struct Project {
        qint64 id = 0;
        qint64 parentId = 0;
        QString name;
        QString identifier;
        QString folderName;
        qint64 bytes = -1;
    };

    [[nodiscard]] AccountState *currentAccount() const;
    [[nodiscard]] Folder *folderFor(AccountState *accountState) const;
    [[nodiscard]] const Project *project(qint64 id) const;
    [[nodiscard]] QList<qint64> descendants(qint64 id) const;
    [[nodiscard]] QList<qint64> filteredIds() const;
    void setProjects(const QJsonArray &projects);
    void fillTree();
    void refreshRow(QTreeWidgetItem *item);
    void refreshChecks();
    void refreshSummary();
    void computeLocalSizes();
    void setAvailability(qint64 projectId, bool always);
    void setBusy(bool busy, const QString &message = {});
    void placeOverlay();
    [[nodiscard]] static QString folderNameFor(const QString &name, const QString &identifier);

    QLabel *_summary = nullptr;
    QLabel *_message = nullptr;
    QLineEdit *_search = nullptr;
    QTreeWidget *_tree = nullptr;
    QPushButton *_more = nullptr;
    QPushButton *_selectAll = nullptr;
    QPushButton *_selectNone = nullptr;
    QPushButton *_undo = nullptr;
    QPushButton *_save = nullptr;
    QWidget *_overlay = nullptr;
    QLabel *_overlayLabel = nullptr;
    QProgressBar *_overlayBar = nullptr;

    QList<Project> _projects;
    QHash<qint64, int> _index; // id → position in _projects
    QHash<qint64, QList<qint64>> _children; // id → children ids (available ones)
    QHash<qint64, QTreeWidgetItem *> _items; // only the rows on the current page
    QSet<qint64> _chosen; // the choice being edited
    QSet<qint64> _savedIds; // the choice kept in the CDE
    QHash<QString, qint64> _localBytes;
    QPointer<AccountState> _accountState;
    int _pageRoots = 15;
    bool _filling = false;
    bool _loaded = false;

    // «Select all» / «Clear all» queue
    QTimer _queueTimer;
    QList<qint64> _queue;
    int _queueDone = 0;
    bool _queueAdd = true;
};

} // namespace OCC
