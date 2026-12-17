/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QIcon>
#include <QWidget>

class QLabel;
class QPushButton;
class QStackedLayout;

namespace OCC
{

/**
 * @brief The right column of the tab with a project's contents (UI-87): the selected file or folder with «Show», or
 * «Select a file».
 *
 * «Show» needs the project in the sync folder of this computer. The panel only asks: the tab does the work.
 */
class FileDetailPanel : public QWidget
{
    Q_OBJECT

public:
    struct Item {
        QString name;
        QIcon icon;
        bool isFolder = false;
        bool inFolder = false; // its project syncs on this computer
    };

    explicit FileDetailPanel(QWidget *parent = nullptr);

    /** Shows @p item and its actions. */
    void setItem(const Item &item);
    /** Shows «Select a file». */
    void clear();
    [[nodiscard]] bool isShowingItem() const;
    /** Whether «Show» can be used now; for the tests. */
    [[nodiscard]] bool canShow() const;
    /** «Show», as a click does; for the tests. */
    void clickShow();

Q_SIGNALS:
    void showRequested();

private:
    QPushButton *actionButton(const QIcon &icon, const QString &text);

    QStackedLayout *_stack = nullptr;
    QLabel *_icon = nullptr;
    QLabel *_name = nullptr;
    QPushButton *_show = nullptr;
};

} // namespace OCC
