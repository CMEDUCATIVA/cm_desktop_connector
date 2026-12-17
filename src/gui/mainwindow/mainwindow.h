/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "maintabs.h"

#include <QMainWindow>
#include <QPointer>

class QAction;
class QLabel;
class QSortFilterProxyModel;
class QStackedWidget;
class QTabBar;

namespace OCC
{

class Account;
class AccountPanel;
class AccountSetupTab;
class AccountWizardController;
class FileActivityModel;
class FileActivityTracker;
class HttpCredentialsGui;
class ProjectFilesTab;
class ProjectsTab;
class SignInPage;
class StatsPanel;
class SyncControlPanel;
class WebFlowCredentials;

/**
 * @brief The main window of CM Desktop Connector (UI-87): everything in one place.
 *
 * Menu (File · Sync · View · Options · Help) → information panel (account | statistics | control) → tabs (Projects,
 * the contents of the selected project and, on demand, Recent activity, General, Network and proxy, Advanced) →
 * status bar.
 *
 * A new account is set up in the body too: showAccountSetup() puts the «New account» tab in place of the others,
 * blocks what needs an account (the account buttons, the statistics, the sync controls and their menus) and puts
 * them back when the wizard ends.
 *
 * So is the sign-in of an account that was logged out, or whose credentials the CDE no longer accepts: the body
 * shows the SignInPage while the current account is in that state, and the credentials classes ask there
 * (askPassword(), askBrowserSignIn()) instead of opening their own dialog.
 *
 * ownCloudGui owns the only instance and shows it from the tray (double click or «Open CM Desktop Connector»). Closing
 * it only hides it (Application sets quitOnLastWindowClosed to false): the program keeps running in the tray until
 * «Exit». The window never refuses to close: in Qt 6, quitting closes every window first and gives up if one refuses.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    [[nodiscard]] MainTabs *tabs() const;

    /** Asks the password of @p account in the body; false while a new account is set up (the dialog asks then). */
    bool askPassword(Account *account, HttpCredentialsGui *credentials);
    /** Asks a sign-in in the browser for @p account in the body; false while a new account is set up. */
    bool askBrowserSignIn(Account *account, WebFlowCredentials *credentials);

public Q_SLOTS:
    void showAndRaise();
    /** Shows the wizard of @p controller in the «New account» tab; the same wizard again shows it as it was. */
    void showAccountSetup(OCC::AccountWizardController *controller);

Q_SIGNALS:
    void addAccountRequested();
    void showLogRequested();
    void quitRequested();

private:
    void buildMenus();
    void buildTabs();
    /** The page of «Recent activity», created each time the tab opens. */
    [[nodiscard]] QWidget *activityView();
    void refreshStatusBar();
    void refreshAccount();
    void showAbout();
    /** Opens «Recent activity»: what happened to the files lately. */
    void showActivity();
    /** The «New account» tab (@p shown) or the usual tabs in the body. */
    void showSetupPage(bool shown);
    void endAccountSetup(bool accepted);
    [[nodiscard]] bool isSetupShown() const;
    /** The body: the «New account» tab, the sign-in page of a logged-out account, or the tabs. */
    void refreshBody();
    [[nodiscard]] bool isSignInShown() const;
    /** Puts the sign-in page in the body for @p account, selecting it first; false while a new account is set up. */
    bool showSignIn(Account *account);

    AccountPanel *_accountPanel = nullptr;
    StatsPanel *_stats = nullptr;
    SyncControlPanel *_control = nullptr;
    MainTabs *_tabs = nullptr;
    FileActivityModel *_activity = nullptr;
    FileActivityTracker *_activityTracker = nullptr;
    ProjectFilesTab *_files = nullptr;
    QSortFilterProxyModel *_activityFilter = nullptr;
    ProjectsTab *_projects = nullptr;
    QLabel *_statusText = nullptr;
    QStackedWidget *_body = nullptr;
    QWidget *_setupArea = nullptr;
    QTabBar *_setupBar = nullptr;
    QPointer<AccountSetupTab> _setup;
    bool _setupShown = false;
    SignInPage *_signIn = nullptr;
    QList<QAction *> _needAccount; // disabled without an account, and while the «New account» tab or the sign-in page is shown
};

} // namespace OCC
