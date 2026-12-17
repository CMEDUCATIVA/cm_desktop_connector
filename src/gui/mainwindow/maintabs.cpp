/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "maintabs.h"

#include <QStackedWidget>
#include <QTabBar>
#include <QVBoxLayout>

namespace OCC
{

MainTabs::MainTabs(QWidget *parent)
    : QWidget(parent)
    , _bar(new QTabBar(this))
    , _stack(new QStackedWidget(this))
{
    _bar->setDocumentMode(true);
    _bar->setExpanding(false);
    _bar->setTabsClosable(true);
    _bar->setSelectionBehaviorOnRemove(QTabBar::SelectLeftTab);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(_bar);
    layout->addWidget(_stack, 1);

    connect(_bar, &QTabBar::currentChanged, this, [this](int index) {
        if (index < 0 || index >= _order.size()) {
            return;
        }
        _stack->setCurrentWidget(_pages.value(_order.at(index)));
        Q_EMIT currentChanged(_order.at(index));
    });
    connect(_bar, &QTabBar::tabCloseRequested, this, [this](int index) {
        if (index >= 0 && index < _order.size()) {
            close(_order.at(index));
        }
    });
}

void MainTabs::addFixedTab(Tab tab, const QIcon &icon, const QString &title, QWidget *page)
{
    _stack->addWidget(page);
    _pages.insert(tab, page);
    _order.append(tab);
    const auto index = _bar->addTab(icon, title);
    // Fixed tabs have no close button.
    _bar->setTabButton(index, QTabBar::RightSide, nullptr);
    _bar->setTabButton(index, QTabBar::LeftSide, nullptr);
}

void MainTabs::setClosableTab(Tab tab, const QIcon &icon, const QString &title, std::function<QWidget *()> factory)
{
    _closable.insert(tab, {icon, title, std::move(factory)});
}

void MainTabs::setTitle(Tab tab, const QIcon &icon, const QString &title, const QString &toolTip)
{
    const auto index = indexOf(tab);
    if (index < 0 || _closable.contains(tab)) {
        return;
    }
    _bar->setTabIcon(index, icon);
    _bar->setTabText(index, title);
    _bar->setTabToolTip(index, toolTip);
}

QString MainTabs::title(Tab tab) const
{
    const auto index = indexOf(tab);
    return index < 0 ? QString() : _bar->tabText(index);
}

bool MainTabs::isOpen(Tab tab) const
{
    return _order.contains(tab);
}

MainTabs::Tab MainTabs::current() const
{
    const auto index = _bar->currentIndex();
    return index >= 0 && index < _order.size() ? _order.at(index) : Tab::Projects;
}

QList<MainTabs::Tab> MainTabs::openTabs() const
{
    return _order;
}

QWidget *MainTabs::page(Tab tab) const
{
    return _pages.value(tab);
}

void MainTabs::open(Tab tab)
{
    if (isOpen(tab)) {
        select(indexOf(tab));
        return;
    }
    if (!_closable.contains(tab)) {
        return;
    }
    const auto &closable = _closable[tab];
    auto *page = closable.factory();
    _stack->addWidget(page);
    _pages.insert(tab, page);
    _order.append(tab);
    const auto index = _bar->addTab(closable.icon, closable.title);
    //: %1 is the title of a closable tab, for example «General» or «Advanced»
    _bar->setTabToolTip(index, tr("Close %1").arg(closable.title));
    select(index);
    Q_EMIT openTabsChanged();
}

void MainTabs::close(Tab tab)
{
    if (!isOpen(tab) || !_closable.contains(tab)) {
        return;
    }
    const auto index = indexOf(tab);
    auto *page = _pages.take(tab);
    // Remove from the order first: removeTab() emits currentChanged with the indexes of the remaining tabs.
    _order.removeAt(index);
    _bar->removeTab(index);
    _stack->removeWidget(page);
    page->deleteLater();
    Q_EMIT openTabsChanged();
}

void MainTabs::toggle(Tab tab)
{
    if (isOpen(tab)) {
        close(tab);
    } else {
        open(tab);
    }
}

int MainTabs::indexOf(Tab tab) const
{
    return _order.indexOf(tab);
}

void MainTabs::select(int index)
{
    if (_bar->currentIndex() == index) {
        // Already current: make sure the page shows (the bar does not emit currentChanged again).
        _stack->setCurrentWidget(_pages.value(_order.at(index)));
        Q_EMIT currentChanged(_order.at(index));
        return;
    }
    _bar->setCurrentIndex(index);
}

} // namespace OCC
