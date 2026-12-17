/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;

namespace OCC
{

class AccountState;

/**
 * @brief The left column of the information panel (UI-87): the account selector, its server and the buttons «Log
 * out», «Go to the folder» and «Open the CDE».
 *
 * The selector lists the configured accounts and, last, «+ Add account…», which asks for a new account instead of
 * selecting an item. Without accounts it shows «No account», disabled, and so do the buttons.
 *
 * «Log out» removes the current account from this computer after asking, as «Remove account» of Nextcloud does: its
 * credentials, its choice of projects and its folder settings go; the files already downloaded stay in the folder.
 * Without an account left, the application opens the wizard. Signing in again, when the CDE asks for the credentials,
 * happens in the body (SignInPage), not here.
 *
 * While a new account is being set up, the selector shows «New account» instead of an account: choosing an account
 * then gives the new one up (the window cancels the wizard), so that nothing looks like an account that is not one.
 */
class AccountPanel : public QWidget
{
    Q_OBJECT

public:
    explicit AccountPanel(QWidget *parent = nullptr);

    [[nodiscard]] AccountState *currentAccount() const;

    /** Shows «New account» as the current item while @p shown; choosing an account drops it again. */
    void setNewAccountShown(bool shown);
    /** Selects the last account of the account manager, the one added last. */
    void selectLastAccount();
    /** Selects @p account when it is listed; nothing happens otherwise. */
    void selectAccount(AccountState *account);

public Q_SLOTS:
    void refresh();
    /** Removes the current account after confirmLogOut(). */
    void logOut();

Q_SIGNALS:
    void currentAccountChanged(OCC::AccountState *accountState);
    void addAccountRequested();
    void openFolderRequested();
    void openCdeRequested();

protected:
    /** Asks whether to log out of @p account; a message box, which tests replace. */
    [[nodiscard]] virtual bool confirmLogOut(AccountState *account);

private:
    void select(int index);

    QComboBox *_accounts = nullptr;
    QLabel *_server = nullptr;
    QPushButton *_session = nullptr;
    QPushButton *_folder = nullptr;
    QPushButton *_cde = nullptr;
    bool _filling = false;
    bool _newAccountShown = false;
    int _selected = 0; // the account selected before, by its position in the account manager
};

} // namespace OCC
