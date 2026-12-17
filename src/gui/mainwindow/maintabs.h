/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QIcon>
#include <QList>
#include <QMap>
#include <QWidget>

#include <functional>

class QStackedWidget;
class QTabBar;

namespace OCC
{

/**
 * @brief The tabs of the main window body (UI-87).
 *
 * «Projects» and «Files» (the contents of the selected project) are fixed; «Files» takes the name of the project
 * (setTitle()). «Recent activity», «General», «Network and proxy» and «Advanced» open on demand, each as its own
 * tab with a close button; they are added at the end in the order they are opened. Opening a tab that is already open
 * only selects it; toggle() opens it or closes it (the ✓ items of the «Options» menu). Closing the current tab selects
 * the one on its left. A closable tab's page is created by its factory when it opens and destroyed when it closes.
 */
class MainTabs : public QWidget
{
    Q_OBJECT

public:
    enum class Tab {
        Projects,
        Files,
        Activity,
        General,
        Network,
        Advanced,
    };
    Q_ENUM(Tab)

    explicit MainTabs(QWidget *parent = nullptr);

    /** A tab that is always there, in the order of the calls. */
    void addFixedTab(Tab tab, const QIcon &icon, const QString &title, QWidget *page);
    /** A tab that opens on demand; @p factory creates its page each time it opens. */
    void setClosableTab(Tab tab, const QIcon &icon, const QString &title, std::function<QWidget *()> factory);
    /** Changes the icon, title and tooltip of a fixed tab. */
    void setTitle(Tab tab, const QIcon &icon, const QString &title, const QString &toolTip);
    [[nodiscard]] QString title(Tab tab) const;

    [[nodiscard]] bool isOpen(Tab tab) const;
    [[nodiscard]] Tab current() const;
    [[nodiscard]] QList<Tab> openTabs() const;
    [[nodiscard]] QWidget *page(Tab tab) const;

public Q_SLOTS:
    void open(OCC::MainTabs::Tab tab);
    void close(OCC::MainTabs::Tab tab);
    void toggle(OCC::MainTabs::Tab tab);

Q_SIGNALS:
    void currentChanged(OCC::MainTabs::Tab tab);
    void openTabsChanged();

private:
    struct Closable {
        QIcon icon;
        QString title;
        std::function<QWidget *()> factory;
    };

    [[nodiscard]] int indexOf(Tab tab) const;
    void select(int index);

    QTabBar *_bar = nullptr;
    QStackedWidget *_stack = nullptr;
    QList<Tab> _order; // the tab at each index of the bar
    QMap<Tab, QWidget *> _pages;
    QMap<Tab, Closable> _closable;
};

} // namespace OCC
