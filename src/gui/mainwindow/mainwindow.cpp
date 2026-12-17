/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "mainwindow.h"
#include "accountmanager.h"
#include "accountpanel.h"
#include "accountsetuptab.h"
#include "accountstate.h"
#include "advancedsettings.h"
#include "fileactivitymodel.h"
#include "fileactivitytracker.h"
#include "generalsettings.h"
#include "mainwindowmetrics.h"
#include "mainwindowutils.h"
#include "networksettings.h"
#include "projectfilestab.h"
#include "projectsmodel.h"
#include "projectstab.h"
#include "projectsynctracker.h"
#include "signinpage.h"
#include "statspanel.h"
#include "synccontrolpanel.h"
#include "syncedbardelegate.h"
#include "systray.h"
#include "theme.h"
#include "wizard/accountwizardcontroller.h"

#include <QActionGroup>
#include <QDialog>
#include <QFrame>
#include <QHeaderView>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QSortFilterProxyModel>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTabBar>
#include <QTableView>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace OCC
{

namespace Metrics = MainWindowMetrics;
using MainWindowUtils::octicon;

namespace
{

QFrame *separator(QWidget *parent)
{
    auto *line = new QFrame(parent);
    line->setFrameShape(QFrame::VLine);
    line->setFrameShadow(QFrame::Plain);
    line->setStyleSheet(u"color:#d9d9d9"_s);
    return line;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(Theme::instance()->appNameGUI());
    setWindowIcon(Theme::instance()->applicationIcon());
    setMinimumSize(Metrics::minimumWidth, Metrics::minimumHeight);
    resize(Metrics::defaultWidth, Metrics::defaultHeight);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *info = new QWidget(central);
    info->setObjectName(u"infoPanel"_s);
    info->setStyleSheet(u"#infoPanel{background:#fafafa;border-bottom:1px solid #d9d9d9}"_s);
    auto *infoLayout = new QHBoxLayout(info);
    infoLayout->setContentsMargins(0, 0, 0, 0);
    infoLayout->setSpacing(0);
    _accountPanel = new AccountPanel(info);
    _accountPanel->setFixedWidth(Metrics::accountColumnWidth);
    _stats = new StatsPanel(info);
    _control = new SyncControlPanel(info);
    _control->setFixedWidth(Metrics::controlColumnWidth);
    infoLayout->addWidget(_accountPanel);
    infoLayout->addWidget(separator(info));
    infoLayout->addWidget(_stats, 1);
    infoLayout->addWidget(separator(info));
    infoLayout->addWidget(_control);
    layout->addWidget(info);

    // The body: the tabs, or the «New account» tab alone while an account is set up.
    _body = new QStackedWidget(central);
    _tabs = new MainTabs(_body);
    _setupArea = new QWidget(_body);
    auto *setupLayout = new QVBoxLayout(_setupArea);
    setupLayout->setContentsMargins(0, 0, 0, 0);
    setupLayout->setSpacing(0);
    _setupBar = new QTabBar(_setupArea);
    _setupBar->setDocumentMode(true);
    _setupBar->setExpanding(false);
    _setupBar->addTab(octicon(u"person-add"_s, Metrics::colorText), tr("New account"));
    setupLayout->addWidget(_setupBar);
    _signIn = new SignInPage(_body);
    _body->addWidget(_tabs);
    _body->addWidget(_setupArea);
    _body->addWidget(_signIn);
    layout->addWidget(_body, 1);
    setCentralWidget(central);

    _statusText = new QLabel(this);
    statusBar()->addWidget(_statusText, 1);
    statusBar()->setSizeGripEnabled(true);

    buildTabs();
    buildMenus();

    connect(_accountPanel, &AccountPanel::addAccountRequested, this, &MainWindow::addAccountRequested);
    connect(_accountPanel, &AccountPanel::openFolderRequested, this, [] {
        Systray::instance()->openLocalPath(Systray::instance()->localFolderPath());
    });
    connect(_accountPanel, &AccountPanel::openCdeRequested, this, [] {
        Systray::instance()->openServerInBrowser();
    });
    connect(_accountPanel, &AccountPanel::currentAccountChanged, this, [this] {
        if (isSetupShown()) {
            _setup->controller()->cancel(); // choosing an account gives the new one up; finished() ends the wizard
        } else {
            refreshBody();
        }
    });
    connect(AccountManager::instance(), &AccountManager::accountAdded, this, &MainWindow::refreshBody);
    connect(AccountManager::instance(), &AccountManager::accountRemoved, this, &MainWindow::refreshBody);
    connect(_control, &SyncControlPanel::statusChanged, this, &MainWindow::refreshAccount);
    connect(_control, &SyncControlPanel::showErrorsRequested, this, [this] {
        showActivity();
    });
    connect(_tabs, &MainTabs::currentChanged, this, &MainWindow::refreshStatusBar);
    refreshBody();
}

MainTabs *MainWindow::tabs() const
{
    return _tabs;
}

void MainWindow::buildTabs()
{
    _projects = new ProjectsTab(_tabs);
    connect(_projects, &ProjectsTab::summaryChanged, _stats, &StatsPanel::setProjectsSummary);
    connect(_projects, &ProjectsTab::visibleCountChanged, this, &MainWindow::refreshStatusBar);
    connect(_projects, &ProjectsTab::pendingChoiceChanged, _control, &SyncControlPanel::setChoicePending);
    connect(_projects->syncTracker(), &ProjectSyncTracker::changed, _control, [this] {
        _control->setNotSynced(_projects->syncTracker()->notSynced());
        _control->setChecking(_projects->syncTracker()->checkingProgress(QString(), true));
    });
    // The one sync button: with checks to apply it applies them (that syncs too); otherwise a plain sync.
    connect(_control, &SyncControlPanel::syncRequested, this, [this] {
        if (_control->isChoicePending()) {
            _projects->applyChoice();
        } else {
            _control->syncNow();
        }
    });
    _tabs->addFixedTab(MainTabs::Tab::Projects, octicon(u"file-directory"_s, Metrics::colorText), tr("Projects"), _projects);

    // The activity of the files: the tracker keeps it from the start, also while its tab is closed.
    _activity = new FileActivityModel(this);
    _activity->setProjects(_projects->projectsModel());
    _activityTracker = new FileActivityTracker(_activity, this);
    connect(_projects, &ProjectsTab::folderFollowed, _activityTracker, &FileActivityTracker::setFolder);
    _activityFilter = new QSortFilterProxyModel(this);
    _activityFilter->setSourceModel(_activity);
    _activityFilter->setSortRole(ProjectsModel::SortRole);
    _activityFilter->setSortCaseSensitivity(Qt::CaseInsensitive);
    for (const auto signal : {&QAbstractItemModel::rowsInserted, &QAbstractItemModel::rowsRemoved}) {
        connect(_activityFilter, signal, this, &MainWindow::refreshStatusBar);
    }
    connect(_activityFilter, &QAbstractItemModel::modelReset, this, &MainWindow::refreshStatusBar);

    // The second tab: the folders and files of the project selected in «Projects», named after it.
    _files = new ProjectFilesTab(_projects->projectsModel(), _projects->syncTracker(), _activity, _tabs);
    connect(_projects, &ProjectsTab::folderFollowed, _files, &ProjectFilesTab::setFolder);
    connect(_projects, &ProjectsTab::projectSelected, _files, &ProjectFilesTab::showProject);
    connect(_projects, &ProjectsTab::contentsRequested, this, [this](qint64 id) {
        _files->showProject(id);
        _tabs->open(MainTabs::Tab::Files);
    });
    connect(_files, &ProjectFilesTab::titleChanged, this, [this] {
        _tabs->setTitle(MainTabs::Tab::Files, _files->icon(), _files->title(), _files->toolTip());
    });
    connect(_files, &ProjectFilesTab::itemCountChanged, this, &MainWindow::refreshStatusBar);
    connect(_files, &ProjectFilesTab::syncChosenRequested, _projects, &ProjectsTab::syncWithExclusions);
    _tabs->addFixedTab(MainTabs::Tab::Files, _files->icon(), _files->title(), _files);
    _tabs->setTitle(MainTabs::Tab::Files, _files->icon(), _files->title(), _files->toolTip());

    _tabs->setClosableTab(MainTabs::Tab::Activity, octicon(u"history"_s, Metrics::colorText), tr("Recent activity"), [this] {
        return activityView();
    });
    _tabs->setClosableTab(MainTabs::Tab::General, octicon(u"gear"_s, Metrics::colorText), tr("General"), [] {
        return new GeneralSettings;
    });
    _tabs->setClosableTab(MainTabs::Tab::Network, octicon(u"globe"_s, Metrics::colorText), tr("Network and proxy"), [this] {
        const auto *account = _accountPanel->currentAccount();
        return new NetworkSettings(account ? account->account() : AccountPtr());
    });
    _tabs->setClosableTab(MainTabs::Tab::Advanced, octicon(u"tools"_s, Metrics::colorText), tr("Advanced"), [] {
        return new AdvancedSettings;
    });
}

QWidget *MainWindow::activityView()
{
    auto *view = new QTableView;
    view->setModel(_activityFilter);
    view->setItemDelegateForColumn(FileActivityModel::Synced, new SyncedBarDelegate(view));
    view->setSortingEnabled(true);
    view->sortByColumn(FileActivityModel::Modified, Qt::DescendingOrder);
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setSelectionMode(QAbstractItemView::SingleSelection);
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view->setShowGrid(false);
    view->setWordWrap(false);
    view->setTextElideMode(Qt::ElideRight);
    view->verticalHeader()->hide();
    view->verticalHeader()->setDefaultSectionSize(Metrics::projectsRowHeight);
    auto *header = view->horizontalHeader();
    header->setHighlightSections(false);
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->resizeSection(FileActivityModel::Project, Metrics::activityProjectWidth);
    header->resizeSection(FileActivityModel::Synced, Metrics::projectsSyncedWidth);
    header->resizeSection(FileActivityModel::Size, Metrics::projectsSizeWidth);
    header->resizeSection(FileActivityModel::Modified, Metrics::projectsModifiedWidth);
    MainWindowUtils::keepColumnWidths(header, FileActivityModel::Name, Metrics::activityNameWidth, u"activity"_s);
    return view;
}

void MainWindow::buildMenus()
{
    auto *tray = Systray::instance();

    // As in professional programs: an item that is on shows only a ✓, one that is off shows nothing (the Fusion style
    // of Windows 10 would draw check boxes and radio buttons).
    menuBar()->setStyleSheet(
        u"QMenu::indicator { width: %1px; height: %1px; }"
        "QMenu::indicator:checked { image: url(:/cmdc/octicons/check.svg); }"
        "QMenu::indicator:unchecked { image: none; }"_s.arg(Metrics::iconSize));

    auto *file = menuBar()->addMenu(tr("&File"));
    // The same as the button of the account panel: asks, then removes only the account selected there. No shortcut.
    _needAccount.append(file->addAction(tr("Log out"), _accountPanel, &AccountPanel::logOut));
    _needAccount.append(file->addAction(tr("Go to the folder"), QKeySequence(u"Ctrl+E"_s), this, [tray] {
        tray->openLocalPath(tray->localFolderPath());
    }));
    _needAccount.append(file->addAction(tr("Open the CDE in the browser"), this, [tray] {
        tray->openServerInBrowser();
    }));
    file->addSeparator();
    file->addAction(tr("Add account…"), this, &MainWindow::addAccountRequested);
    file->addSeparator();
    // «Minimize» puts the window away in the tray, as the × does; «Exit» ends the program.
    file->addAction(tr("Minimize"), QKeySequence(u"Ctrl+M"_s), this, &MainWindow::close);
    file->addAction(tr("Exit"), this, &MainWindow::quitRequested);

    auto *sync = menuBar()->addMenu(tr("&Sync"));
    auto *syncNow = sync->addAction(tr("Sync now"), QKeySequence(Qt::Key_F5), _control, &SyncControlPanel::syncRequested);
    auto *pause = sync->addAction(tr("Pause sync"));
    pause->setShortcut(QKeySequence(u"Ctrl+P"_s));
    pause->setCheckable(true);
    connect(pause, &QAction::triggered, _control, &SyncControlPanel::setPaused);
    sync->addSeparator();
    sync->addAction(tr("Recent activity"), QKeySequence(u"Ctrl+H"_s), this, [this] {
        showActivity();
    });
    connect(sync, &QMenu::aboutToShow, this, [this, pause, syncNow] {
        pause->setChecked(_control->isPaused());
        syncNow->setEnabled(!_control->isPaused() || _control->isChoicePending());
    });

    auto *view = menuBar()->addMenu(tr("&View"));
    auto *viewGroup = new QActionGroup(view);
    auto *viewProjects = view->addAction(tr("Projects"), QKeySequence(u"Ctrl+1"_s), this, [this] {
        _tabs->open(MainTabs::Tab::Projects);
    });
    auto *viewFiles = view->addAction(tr("Project contents"), QKeySequence(u"Ctrl+2"_s), this, [this] {
        _tabs->open(MainTabs::Tab::Files);
    });
    for (auto *action : {viewProjects, viewFiles}) {
        action->setCheckable(true);
        viewGroup->addAction(action);
    }
    connect(view, &QMenu::aboutToShow, this, [this, viewProjects, viewFiles] {
        viewProjects->setChecked(_tabs->current() == MainTabs::Tab::Projects);
        viewFiles->setChecked(_tabs->current() == MainTabs::Tab::Files);
    });

    // Each item opens its tab with a ✓, and closes it when chosen again (UI-87 v23).
    auto *options = menuBar()->addMenu(tr("&Options"));
    const auto addToggle = [this, options](MainTabs::Tab tab, const QString &text) {
        auto *action = options->addAction(text);
        action->setCheckable(true);
        connect(action, &QAction::triggered, this, [this, tab] {
            _tabs->toggle(tab);
        });
        connect(options, &QMenu::aboutToShow, action, [this, action, tab] {
            action->setChecked(_tabs->isOpen(tab));
        });
    };
    addToggle(MainTabs::Tab::General, tr("General"));
    addToggle(MainTabs::Tab::Network, tr("Network and proxy"));
    addToggle(MainTabs::Tab::Advanced, tr("Advanced"));

    // Without an account to show, only «Add account…», «Exit» and «Help» remain (UI-87).
    for (auto *menu : {sync, view, options}) {
        _needAccount.append(menu->menuAction());
        _needAccount.append(menu->actions());
    }

    auto *help = menuBar()->addMenu(tr("&Help"));
    help->addAction(tr("Show the program log"), this, &MainWindow::showLogRequested);
    help->addSeparator();
    //: %1 is the application name, «CM Desktop Connector»
    help->addAction(tr("About %1").arg(Theme::instance()->appNameGUI()), this, &MainWindow::showAbout);
}

void MainWindow::refreshAccount()
{
    auto *account = _accountPanel->currentAccount();
    if (account) {
        connect(account, &AccountState::stateChanged, this, &MainWindow::refreshBody, Qt::UniqueConnection);
    }
    _stats->setEmpty(!account || isSignInShown());
    _control->setNoAccount(!account);
    _control->setSignedOut(isSignInShown());
    _stats->setFolderPath(Systray::instance()->localFolderPath());

    auto state = StatsPanel::SyncState::Ok;
    if (_control->isPaused()) {
        state = StatsPanel::SyncState::Paused;
    } else {
        switch (_control->status()) {
        case SyncResult::Error:
        case SyncResult::SetupError:
        case SyncResult::Problem:
            state = StatsPanel::SyncState::Error;
            break;
        case SyncResult::SyncRunning:
        case SyncResult::SyncPrepare:
        case SyncResult::NotYetStarted:
            state = StatsPanel::SyncState::Syncing;
            break;
        default:
            break;
        }
    }
    _stats->setSyncState(state);
    if (!isSetupShown()) {
        _projects->setAccount(account); // the projects stay loaded while the new account is set up
    }
}

void MainWindow::refreshStatusBar()
{
    if (isSetupShown()) {
        _statusText->clear(); // the step is in the footer of the tab
        return;
    }
    if (isSignInShown()) {
        //: %1 is the host of the CDE, for example «cmproyectos.cmeducativa.es»
        _statusText->setText(tr("Logged out of %1").arg(_accountPanel->currentAccount()->account()->url().host()));
        return;
    }
    switch (_tabs->current()) {
    case MainTabs::Tab::Projects:
        //: %n is the number of projects that pass the search and the filter of the «Projects» tab
        _statusText->setText(tr("%n project(s) visible", "", _projects->visibleCount()));
        break;
    case MainTabs::Tab::Files:
        if (_files->projectId() == 0) {
            _statusText->clear();
        } else {
            //: %n is the number of folders and files at the top of the selected project
            _statusText->setText(tr("%n item(s) in the project", "", _files->itemCount()));
        }
        break;
    case MainTabs::Tab::Activity:
        //: %n is the number of files shown in the «Recent activity» tab
        _statusText->setText(tr("%n file(s)", "", _activityFilter->rowCount()));
        break;
    case MainTabs::Tab::General:
    case MainTabs::Tab::Network:
    case MainTabs::Tab::Advanced:
        _statusText->setText(tr("Changes are saved right away"));
        break;
    }
}

void MainWindow::showActivity()
{
    _tabs->open(MainTabs::Tab::Activity);
    refreshStatusBar();
}

void MainWindow::showAbout()
{
    //: %1 is the application name, «CM Desktop Connector»
    QMessageBox::about(this, tr("About %1").arg(Theme::instance()->appNameGUI()), Theme::instance()->about());
}

void MainWindow::showAccountSetup(AccountWizardController *controller)
{
    if (!_setup || _setup->controller() != controller) {
        if (_setup) {
            _setup->deleteLater();
        }
        _setup = new AccountSetupTab(controller, _setupArea);
        _setupArea->layout()->addWidget(_setup);
        controller->setWindow(windowHandle());
        connect(controller, &AccountWizardController::finished, this, [this, controller](int result) {
            if (_setup && _setup->controller() == controller) {
                endAccountSetup(result == QDialog::Accepted);
            }
        });
        connect(controller, &QObject::destroyed, this, [this, controller] {
            // Normally finished() ended it already; this covers a wizard that goes without finishing.
            const auto *current = _setup ? _setup->controller() : nullptr;
            if (_setup && (!current || current == controller)) {
                endAccountSetup(false);
            }
        });
    }
    // The first account cannot be given up: there would be nothing to go back to.
    const auto canCancel = !AccountManager::instance()->accounts().isEmpty();
    _setupBar->setTabsClosable(canCancel);
    if (canCancel) {
        _setupBar->setTabToolTip(0, tr("Cancel the new account"));
        disconnect(_setupBar, &QTabBar::tabCloseRequested, nullptr, nullptr);
        connect(_setupBar, &QTabBar::tabCloseRequested, controller, &AccountWizardController::cancel);
    } else {
        _setupBar->setTabToolTip(0, {});
    }
    showSetupPage(true);
}

void MainWindow::showSetupPage(bool shown)
{
    _setupShown = shown && _setup;
    _accountPanel->setNewAccountShown(_setupShown);
    refreshBody();
}

bool MainWindow::isSetupShown() const
{
    return _setupShown;
}

void MainWindow::refreshBody()
{
    auto *account = _accountPanel->currentAccount();
    // Once shown, the page stays until the account is connected: signing in goes through «disconnected» on its way.
    const auto staying = isSignInShown() && _signIn->account() == account && !account->isConnected();
    const auto signIn = !_setupShown && account && (account->isSignedOut() || account->state() == AccountState::AskingCredentials || staying);
    _body->setCurrentWidget(_setupShown ? _setupArea : signIn ? static_cast<QWidget *>(_signIn) : _tabs);
    _signIn->setAccount(signIn ? account : nullptr);
    for (auto *action : std::as_const(_needAccount)) {
        action->setEnabled(account && !_setupShown && !signIn);
    }
    refreshAccount();
    refreshStatusBar();
}

bool MainWindow::isSignInShown() const
{
    return _body->currentWidget() == _signIn;
}

bool MainWindow::showSignIn(Account *account)
{
    if (_setupShown) {
        return false;
    }
    const auto accounts = AccountManager::instance()->accounts();
    const auto it = std::ranges::find_if(accounts, [account](const auto &state) {
        return state->account().data() == account;
    });
    if (it == accounts.end()) {
        return false;
    }
    if (_accountPanel->currentAccount() != it->data()) {
        _accountPanel->selectAccount(it->data()); // currentAccountChanged refreshes the body
    } else {
        refreshBody();
    }
    _signIn->setAccount(it->data()); // the page is needed even before the state says «asking credentials»
    _body->setCurrentWidget(_signIn);
    showAndRaise();
    return true;
}

bool MainWindow::askPassword(Account *account, HttpCredentialsGui *credentials)
{
    if (!showSignIn(account)) {
        return false;
    }
    _signIn->askPassword(credentials);
    return true;
}

bool MainWindow::askBrowserSignIn(Account *account, WebFlowCredentials *credentials)
{
    if (!showSignIn(account)) {
        return false;
    }
    _signIn->askBrowserSignIn(credentials);
    return true;
}

void MainWindow::endAccountSetup(bool accepted)
{
    if (_setup) {
        _setup->deleteLater();
        _setup = nullptr;
    }
    showSetupPage(false);
    if (accepted) {
        // The new account, in «Projects», to choose the projects of its folder (UI-66 2.8).
        _accountPanel->selectLastAccount();
        _tabs->open(MainTabs::Tab::Projects);
    }
}

void MainWindow::showAndRaise()
{
    if (isMinimized()) {
        showNormal();
    } else {
        show();
    }
    raise();
    activateWindow();
}

} // namespace OCC
