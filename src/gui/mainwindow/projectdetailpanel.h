/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QWidget>

class QLabel;
class QPushButton;
class QStackedLayout;

namespace OCC
{

class ProjectsModel;

/**
 * @brief The right column of the «Projects» tab (UI-87): the selected project, or «Select a project».
 *
 * Its one action, «Show», opens the project's folder; it needs the project in the folder. The panel only asks: the
 * tab does the work.
 */
class ProjectDetailPanel : public QWidget
{
    Q_OBJECT

public:
    explicit ProjectDetailPanel(QWidget *parent = nullptr);

    /** Shows @p id of @p model, or the empty state when @p model does not know it. */
    void setProject(const ProjectsModel *model, qint64 id);
    [[nodiscard]] qint64 projectId() const;
    /** A project is shown and its folder is on this computer. */
    [[nodiscard]] bool canShow() const;
    /** Clicks «Show», as the person would. */
    void clickShow();

Q_SIGNALS:
    void showRequested(qint64 id);

private:
    QStackedLayout *_stack = nullptr;
    QLabel *_icon = nullptr;
    QLabel *_name = nullptr;
    QPushButton *_show = nullptr;
    qint64 _id = 0;
};

} // namespace OCC
