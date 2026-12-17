/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "fileactivity.h"

#include <QAbstractTableModel>
#include <QHash>
#include <QIcon>
#include <QJsonArray>
#include <QPointer>

namespace OCC
{

class ProjectsModel;

/**
 * @brief The files of the «Activity» tab (UI-87): Name · Project · Synced · Size · Modified, one row per file.
 *
 * record() replaces the row of the same file, so a file shows only its latest state; above fileActivityLimit rows the
 * oldest goes. The project comes from the list of the «Projects» tab (setProjects()): its outline number and its path,
 * «3.1 · 1-CMEDUCATIVA › Proyecto», or the first folder of the path while the list is not there. The «Synced» column
 * gives the same state and progress roles as the «Projects» tab, so the same banner (SyncedBarDelegate) paints it.
 */
class FileActivityModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column {
        Name,
        Project,
        Synced,
        Size,
        Modified,
        ColumnCount,
    };
    Q_ENUM(Column)

    explicit FileActivityModel(QObject *parent = nullptr);

    /** The projects that name the «Project» column; nullptr names them by their folder. */
    void setProjects(const ProjectsModel *projects);

    void record(const FileActivity &activity);
    /** Takes away the rows still in progress: the run that was transferring them ended without them. */
    void dropUnfinished();
    void clear();

    [[nodiscard]] QList<FileActivity> activities() const;
    /** What is kept between sessions: everything but the rows in progress. */
    [[nodiscard]] QJsonArray toJson() const;
    /** Replaces the rows with those kept in @p array, skipping what cannot be read. */
    void setJson(const QJsonArray &array);

    [[nodiscard]] QString projectText(const QString &path) const;

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] int columnCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

Q_SIGNALS:
    /** A row was added, changed or taken away: what is kept between sessions changed. */
    void activitiesChanged();

private:
    [[nodiscard]] QVariant syncedData(const FileActivity &activity, int role) const;
    [[nodiscard]] QIcon fileIcon(const FileActivity &activity) const;
    void projectsChanged();

    QList<FileActivity> _activities;
    QHash<QString, int> _row; // path → row in _activities
    QPointer<const ProjectsModel> _projects;
    mutable QHash<QString, QIcon> _icons; // suffix and action → icon
    mutable QHash<QString, QString> _projectText; // path → «Project» column, until the projects change
};

} // namespace OCC
