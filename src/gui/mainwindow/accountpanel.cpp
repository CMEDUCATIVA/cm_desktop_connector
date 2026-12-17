/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "accountpanel.h"
#include "accountmanager.h"
#include "accountstate.h"
#include "mainwindowmetrics.h"
#include "mainwindowutils.h"

#include <QComboBox>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace OCC
{

namespace Metrics = MainWindowMetrics;

namespace
{
constexpr auto addAccountData = -1;
constexpr auto noAccountData = -2;
constexpr auto newAccountData = -3;
}

AccountPanel::AccountPanel(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(Metrics::panelMargin, Metrics::panelMargin, Metrics::panelMargin, Metrics::panelMargin);
    layout->setSpacing(Metrics::panelSpacing);

    auto *title = new QLabel(u"<span style=\"color:%1\">%2</span>"_s.arg(Metrics::colorMuted.name(), tr("Account").toHtmlEscaped()), this);
    _accounts = new QComboBox(this);
    _accounts->setAccessibleName(tr("Account"));
    _server = new QLabel(this);
    auto serverFont = _server->font();
    serverFont.setPointSizeF(serverFont.pointSizeF() - 1);
    _server->setFont(serverFont);
    _session = new QPushButton(MainWindowUtils::octicon(u"sign-out"_s, Metrics::colorText), tr("Log out"), this);
    _folder = new QPushButton(MainWindowUtils::octicon(u"file-directory"_s, Metrics::colorText), tr("Go to the folder"), this);
    _cde = new QPushButton(MainWindowUtils::octicon(u"globe"_s, Metrics::colorText), tr("Open the CDE"), this);
    for (auto *button : {_session, _folder, _cde}) {
        button->setStyleSheet(u"text-align:left;padding:4px 8px"_s);
    }

    layout->addWidget(title);
    layout->addWidget(_accounts);
    layout->addWidget(_server);
    layout->addWidget(_session);
    layout->addWidget(_folder);
    layout->addWidget(_cde);
    layout->addStretch();

    connect(_accounts, &QComboBox::activated, this, [this](int index) {
        const auto data = _accounts->itemData(index).toInt();
        if (data == addAccountData) {
            refresh(); // back to the item that was selected; the window shows the wizard if it opens
            Q_EMIT addAccountRequested();
            return;
        }
        if (data == newAccountData) {
            return; // the wizard is already in the body
        }
        _newAccountShown = false;
        _selected = std::max(0, data);
        refresh();
        Q_EMIT currentAccountChanged(currentAccount());
    });
    connect(_session, &QPushButton::clicked, this, &AccountPanel::logOut);
    connect(_folder, &QPushButton::clicked, this, &AccountPanel::openFolderRequested);
    connect(_cde, &QPushButton::clicked, this, &AccountPanel::openCdeRequested);
    connect(AccountManager::instance(), &AccountManager::accountAdded, this, &AccountPanel::refresh);
    connect(AccountManager::instance(), &AccountManager::accountRemoved, this, &AccountPanel::refresh);
    refresh();
}

void AccountPanel::setNewAccountShown(bool shown)
{
    _newAccountShown = shown;
    refresh();
}

void AccountPanel::selectLastAccount()
{
    select(std::max(0, int(AccountManager::instance()->accounts().size()) - 1));
}

void AccountPanel::selectAccount(AccountState *account)
{
    const auto index = int(AccountManager::instance()->accounts().indexOf(account));
    if (index >= 0) {
        select(index);
    }
}

void AccountPanel::select(int index)
{
    _newAccountShown = false;
    _selected = index;
    _accounts->setCurrentIndex(-1); // so that refresh() takes _selected
    refresh();
    Q_EMIT currentAccountChanged(currentAccount());
}

AccountState *AccountPanel::currentAccount() const
{
    const auto accounts = AccountManager::instance()->accounts();
    const auto index = _accounts->currentData().toInt();
    return index >= 0 && index < accounts.size() ? accounts.at(index).data() : nullptr;
}

void AccountPanel::refresh()
{
    if (_filling) {
        return;
    }
    _filling = true;
    const auto accounts = AccountManager::instance()->accounts();
    // Without a current item (select() clears it) the data is invalid, not 0: _selected stays as asked.
    if (const auto data = _accounts->currentData(); data.isValid() && data.toInt() >= 0) {
        _selected = data.toInt();
    }
    _accounts->clear();
    for (auto i = 0; i < accounts.size(); ++i) {
        _accounts->addItem(accounts.at(i)->account()->prettyName(), i);
    }
    if (_newAccountShown) {
        _accounts->addItem(tr("New account"), newAccountData);
    }
    if (accounts.isEmpty() && !_newAccountShown) {
        _accounts->addItem(tr("No account"), noAccountData);
    } else if (!accounts.isEmpty()) {
        _accounts->addItem(tr("+ Add account…"), addAccountData);
    }
    if (_newAccountShown || accounts.isEmpty()) {
        _accounts->setCurrentIndex(_accounts->findData(_newAccountShown ? newAccountData : noAccountData));
    } else {
        _accounts->setCurrentIndex(std::min<int>(_selected, int(accounts.size()) - 1));
    }
    _accounts->setEnabled(!accounts.isEmpty());
    _filling = false;

    auto *account = currentAccount();
    _server->setText(account ? u"<span style=\"color:%1\">%2</span>"_s.arg(Metrics::colorMuted.name(), account->account()->url().host().toHtmlEscaped())
                             : QString());
    _session->setEnabled(account);
    _folder->setEnabled(account);
    _cde->setEnabled(account);
}

void AccountPanel::logOut()
{
    auto *account = currentAccount();
    if (!account || !confirmLogOut(account)) {
        return;
    }
    auto *manager = AccountManager::instance();
    manager->deleteAccount(account); // accountRemoved refreshes the panel; without accounts the application opens the wizard
    manager->save();
}

bool AccountPanel::confirmLogOut(AccountState *account)
{
    //: %1 is the name of the person signed in, e.g. «Francis Vin»
    const auto question = tr("Log out of %1?").arg(account->account()->prettyName());
    const auto consequence = tr("The account is removed from this computer with its choice of projects. The files already downloaded stay in the folder.");
    // Own buttons: the standard «Yes» and «No» come from the translations of Qt, which the application does not load.
    QMessageBox box(QMessageBox::Question, tr("Log out"), question + u"\n\n"_s + consequence, QMessageBox::NoButton, window());
    auto *logOut = box.addButton(tr("Log out"), QMessageBox::AcceptRole);
    box.addButton(tr("Cancel"), QMessageBox::RejectRole);
    box.setDefaultButton(logOut);
    box.exec();
    return box.clickedButton() == logOut;
}

} // namespace OCC
