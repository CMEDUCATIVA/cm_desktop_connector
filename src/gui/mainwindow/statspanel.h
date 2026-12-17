/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QWidget>

class QLabel;

namespace OCC
{

class SegmentedBar;

/**
 * @brief The middle column of the information panel (UI-87): three rows, each with a title, a reading, a thin bar and
 * a short legend.
 *
 * - «Disco C:» — what CM Desktop Connector keeps on the disk of the sync folder, other programs and the free space.
 * - «Archivos descargados» — what of the chosen projects is on this computer and what stays only in the cloud.
 * - «Mis proyectos» — how many projects are chosen out of those of the CDE, coloured by the sync state.
 */
class StatsPanel : public QWidget
{
    Q_OBJECT

public:
    enum class SyncState {
        Ok,
        Syncing,
        Error,
        Paused,
    };

    explicit StatsPanel(QWidget *parent = nullptr);

    /** The folder whose disk is shown; an empty path shows the disk of the home folder. */
    void setFolderPath(const QString &path);
    /** From the projects list: chosen and total projects, bytes in the CDE and bytes on this computer. */
    void setProjectsSummary(int chosen, int total, qint64 serverBytes, qint64 localBytes);
    void setSyncState(SyncState state);
    /** No account yet: only the disk keeps its reading, the other rows show «—». */
    void setEmpty(bool empty);

public Q_SLOTS:
    void refreshDisk();

private:
    struct Row {
        QLabel *reading = nullptr;
        SegmentedBar *bar = nullptr;
        QLabel *legend = nullptr;
    };

    Row addRow(const QString &icon, const QString &title);
    void refreshProjects();

    Row _disk;
    Row _downloaded;
    Row _projects;
    QString _folderPath;
    int _chosen = 0;
    int _total = 0;
    qint64 _serverBytes = 0;
    qint64 _localBytes = 0;
    bool _hasSummary = false;
    bool _empty = false;
    SyncState _state = SyncState::Ok;
};

} // namespace OCC
