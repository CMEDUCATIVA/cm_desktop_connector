/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "accountmanager.h"
#include "common/vfs.h"
#include "config.h"
#include "configfile.h"
#include "creds/credentialsprompt.h"
#include "creds/httpcredentialsgui.h"
#include "creds/webflowcredentials.h"
#include "folder.h"
#include "folderman.h"
#include "mainwindow/accountpanel.h"
#include "mainwindow/accountsetuptab.h"
#include "mainwindow/fileactivitymodel.h"
#include "mainwindow/fileactivitytracker.h"
#include "mainwindow/filedetailpanel.h"
#include "mainwindow/maintabs.h"
#include "mainwindow/mainwindow.h"
#include "mainwindow/mainwindowmetrics.h"
#include "mainwindow/mainwindowutils.h"
#include "mainwindow/projectdetailpanel.h"
#include "mainwindow/projectfilesmodel.h"
#include "mainwindow/projectfilestab.h"
#include "mainwindow/projectsfiltermodel.h"
#include "mainwindow/projectsmodel.h"
#include "mainwindow/projectstab.h"
#include "mainwindow/projectsynctracker.h"
#include "mainwindow/segmentedbar.h"
#include "mainwindow/signinpage.h"
#include "mainwindow/synccontrolpanel.h"
#include "networkjobs.h"
#include "progressdispatcher.h"
#include "syncenginetestutils.h"
#include "systray.h"
#include "testhelper.h"
#include "theme.h"
#include "tray/usermodel.h"
#include "wizard/accountwizardcontroller.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDialog>
#include <QFile>
#include <QFileInfo>
#include <QHeaderView>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QStackedWidget>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QToolButton>
#include <QTreeView>
#include <QtTest>

using namespace OCC;
using namespace Qt::StringLiterals;
using Tab = MainTabs::Tab;

namespace OCC
{

/** The steps the wizard reaches only through the server: set here, as testaccountwizardcontroller.cpp does. */
class AccountWizardControllerTestAccess
{
public:
    static void setCurrentStep(AccountWizardController &controller, AccountWizardController::Step step)
    {
        controller.setCurrentStep(step);
    }

    static void setLocalSyncFolderPicker(AccountWizardController &controller, AccountWizardController::LocalSyncFolderPicker picker)
    {
        controller._localSyncFolderPicker = std::move(picker);
    }
};

/** A fake CDE that answers 503 to everything, for an account that must not reach the network. */
FakeQNAM *unavailableCde()
{
    auto *qnam = new FakeQNAM({});
    qnam->setOverride([qnam](QNetworkAccessManager::Operation op, const QNetworkRequest &request, QIODevice *) {
        return new FakeErrorReply(op, request, qnam, 503);
    });
    return qnam;
}

/** HTTP credentials that keep the password in memory, away from the keychain, and talk to an unavailable CDE. */
class MemoryHttpCredentials : public HttpCredentialsGui
{
public:
    explicit MemoryHttpCredentials(const QString &user)
        : HttpCredentialsGui(user, {}, {}, {})
    {
    }

    void persist() override
    {
        ++persisted;
    }

    [[nodiscard]] QNetworkAccessManager *createQNAM() const override
    {
        return unavailableCde();
    }

    int persisted = 0;
};

/** A request on its way that the CDE never answers (FakeHangingReply ends at once when the request has a timeout).
 *  Aborting it ends it with an error, as Qt does. */
class SilentReply : public FakeReply
{
public:
    SilentReply(QNetworkAccessManager::Operation op, const QNetworkRequest &request, QObject *parent)
        : FakeReply(parent)
    {
        setRequest(request);
        setUrl(request.url());
        setOperation(op);
        open(QIODevice::ReadOnly);
    }

    void abort() override
    {
        setError(OperationCanceledError, u"Operation canceled"_s);
        setFinished(true);
        Q_EMIT finished();
    }

protected:
    qint64 readData(char *, qint64) override
    {
        return 0;
    }
};

/** Credentials whose every network access answers with the given function. Account::resetNetworkAccessManager() renews
 *  it, as Nextcloud does for an account that is not connected yet, and the replies of the old one go with it. */
class RenewingCredentials : public FakeCredentials
{
public:
    using Answer = std::function<QNetworkReply *(QNetworkAccessManager::Operation, const QNetworkRequest &, QNetworkAccessManager *)>;

    explicit RenewingCredentials(Answer answer)
        : FakeCredentials(nullptr)
        , _answer(std::move(answer))
    {
    }

    [[nodiscard]] QNetworkAccessManager *createQNAM() const override
    {
        auto *qnam = new FakeQNAM({});
        qnam->setOverride([qnam, answer = _answer](QNetworkAccessManager::Operation op, const QNetworkRequest &request, QIODevice *) {
            return answer(op, request, qnam);
        });
        return qnam;
    }

private:
    Answer _answer;
};

/** An AccountPanel whose «Log out» question is answered by the test. */
class AnsweringPanel : public AccountPanel
{
public:
    bool answer = false;
    int asked = 0;
    AccountState *askedFor = nullptr;

protected:
    bool confirmLogOut(AccountState *account) override
    {
        ++asked;
        askedFor = account;
        return answer;
    }
};

/** A CredentialsPrompt that only records which accounts asked. */
class RecordingPrompt : public CredentialsPrompt
{
public:
    bool askPassword(Account *account, HttpCredentialsGui *) override
    {
        passwords.append(account);
        return true;
    }

    bool askBrowserSignIn(Account *account, WebFlowCredentials *) override
    {
        browsers.append(account);
        return true;
    }

    QList<Account *> passwords;
    QList<Account *> browsers;
};

} // namespace OCC

class TestMainWindow : public QObject
{
    Q_OBJECT

private:
    static QJsonObject project(qint64 id, const QString &name, qint64 parent = 0, bool chosen = false, qint64 bytes = 1000)
    {
        return {{u"id"_s, id}, {u"padre"_s, parent}, {u"nombre"_s, name}, {u"identificador"_s, u"P%1"_s.arg(id)}, {u"bytes"_s, bytes}, {u"elegido"_s, chosen}};
    }

    /** 1 Obra norte (chosen) ─ 2 Planos (chosen), 3 Cálculo; 4 Hospital; 5 Obra sur (no size). */
    static QJsonArray sample()
    {
        auto noSize = project(5, u"Obra sur"_s);
        noSize.remove(u"bytes"_s);
        return {project(1, u"Obra norte"_s, 0, true, 4000), project(2, u"Planos"_s, 1, true), project(3, u"Cálculo"_s, 1), project(4, u"Hospital"_s), noSize};
    }

    static SyncFileItemPtr item(const QString &file, SyncFileItem::Direction direction, qint64 size, ItemType type = ItemTypeFile)
    {
        auto result = SyncFileItemPtr::create();
        result->_file = file;
        result->_direction = direction;
        result->_size = size;
        result->_type = type;
        result->_instruction = CSYNC_INSTRUCTION_NEW;
        return result;
    }

    static void setUpTabs(MainTabs &tabs, int &created)
    {
        tabs.addFixedTab(Tab::Projects, {}, u"Projects"_s, new QLabel);
        tabs.addFixedTab(Tab::Files, {}, u"Files"_s, new QLabel);
        for (const auto tab : {Tab::Activity, Tab::General, Tab::Network, Tab::Advanced}) {
            tabs.setClosableTab(tab, {}, u"x"_s, [&created] {
                ++created;
                return new QLabel;
            });
        }
    }

    /** A wizard with no server given by the theme, as for a user who adds an account (restored when it goes). */
    [[nodiscard]] static auto plainWizardTheme()
    {
        auto *theme = Theme::instance();
        const auto url = theme->overrideServerUrl();
        const auto force = theme->forceOverrideServerUrl();
        const auto automatic = theme->startLoginFlowAutomatically();
        ConfigFile().clearOverrideServerUrl();
        theme->setOverrideServerUrl({});
        theme->setForceOverrideServerUrl(true);
        theme->setStartLoginFlowAutomatically(false);
        return qScopeGuard([theme, url, force, automatic] {
            theme->setOverrideServerUrl(url);
            theme->setForceOverrideServerUrl(force);
            theme->setStartLoginFlowAutomatically(automatic);
        });
    }

    template<typename T>
    static T *named(const QWidget &parent, const QString &text)
    {
        const auto children = parent.findChildren<T *>();
        for (auto *child : children) {
            if constexpr (std::is_base_of_v<QAbstractButton, T>) {
                if (child->text() == text) {
                    return child;
                }
            } else if (child->accessibleName() == text) {
                return child;
            }
        }
        return nullptr;
    }

    /** The text of the error label of a page of the body (MainWindowUtils::errorLabel), empty while it is hidden. */
    static QString shownError(const QWidget &page)
    {
        const auto *label = page.findChild<QLabel *>(u"error"_s);
        return label && !label->isHidden() ? label->text() : QString();
    }

private Q_SLOTS:
    void initTestCase()
    {
        // The account wizard reads and writes the configuration: never the user's own.
        QStandardPaths::setTestModeEnabled(true);
    }

    void testAccountSetupStepsFollowTheWizard()
    {
        QCOMPARE(AccountSetupTab::stepNumber(AccountWizardController::ServerStep), 1);
        QCOMPARE(AccountSetupTab::stepNumber(AccountWizardController::BrowserAuthStep), 2);
        QCOMPARE(AccountSetupTab::stepNumber(AccountWizardController::BasicAuthStep), 2);
        QCOMPARE(AccountSetupTab::stepNumber(AccountWizardController::SyncOptionsStep), 3);
        QCOMPARE(AccountSetupTab::stepNumber(AccountWizardController::CompletedStep), 3);

        const auto restore = plainWizardTheme();
        AccountWizardController controller;
        AccountSetupTab tab(&controller);
        auto *pages = tab.findChild<QStackedWidget *>();
        auto *back = named<QPushButton>(tab, u"Back"_s);
        QVERIFY(pages && back);

        // Step 1: the address, «Continue»; nothing to go back to.
        QCOMPARE(tab.stepText(), u"Step 1 of 3 · Server"_s);
        auto *primary = named<QPushButton>(tab, u"Continue"_s);
        QVERIFY(primary && primary->isEnabled());
        QVERIFY(!back->isEnabled());
        auto *address = named<QLineEdit>(tab, u"CDE address"_s);
        QVERIFY(address && address->isVisibleTo(&tab) && !address->isReadOnly());
        QVERIFY(pages->currentWidget()->isAncestorOf(address));

        // What is typed goes to the wizard; a wrong address stays on step 1 and says why.
        QTest::keyClicks(address, u"not a url"_s);
        QCOMPARE(controller.serverUrl(), u"not a url"_s);
        primary->click();
        QCOMPARE(controller.currentStep(), AccountWizardController::ServerStep);
        QVERIFY(!controller.errorText().isEmpty());
        const auto labels = tab.findChildren<QLabel *>();
        QVERIFY(std::any_of(labels.cbegin(), labels.cend(), [&](const QLabel *label) {
            return label->text() == controller.errorText() && label->isVisibleTo(&tab);
        }));

        // Step 2 with a user and password: «Connect» waits for both.
        AccountWizardControllerTestAccess::setCurrentStep(controller, AccountWizardController::BasicAuthStep);
        QCOMPARE(tab.stepText(), u"Step 2 of 3 · Sign in"_s);
        primary = named<QPushButton>(tab, u"Connect"_s);
        QVERIFY(primary && !primary->isEnabled());
        QVERIFY(back->isEnabled());
        controller.setBasicAuthUser(u"ana"_s);
        controller.setBasicAuthPassword(u"secreta"_s);
        QVERIFY(primary->isEnabled());

        // Step 3: the folder and the options; «Finish». «Back» returns to the address.
        AccountWizardControllerTestAccess::setCurrentStep(controller, AccountWizardController::SyncOptionsStep);
        QCOMPARE(tab.stepText(), u"Step 3 of 3 · Folder and options"_s);
        QVERIFY(named<QPushButton>(tab, u"Finish"_s));
        auto *startup = named<QCheckBox>(tab, u"Start with Windows"_s);
        QVERIFY(startup);
        QCOMPARE(startup->isChecked(), controller.launchOnStartup());
        back->click();
        QCOMPARE(controller.currentStep(), AccountWizardController::ServerStep);
        QCOMPARE(tab.stepText(), u"Step 1 of 3 · Server"_s);
    }

    void testAccountSetupSetsTheProxyAndCanBeCancelled()
    {
        const auto restore = plainWizardTheme();
        AccountWizardController controller;
        AccountSetupTab tab(&controller);

        // The proxy is under «Advanced options»: hidden until asked for.
        auto *manual = named<QRadioButton>(tab, u"Specify the proxy manually"_s);
        QVERIFY(manual && !manual->isVisibleTo(&tab));
        QLabel *link = nullptr;
        const auto links = tab.findChildren<QLabel *>();
        for (auto *label : links) {
            if (label->text().contains(u"Advanced options"_s)) {
                link = label;
            }
        }
        QVERIFY(link);
        Q_EMIT link->linkActivated(u"advanced"_s);
        QVERIFY(manual->isVisibleTo(&tab));
        QVERIFY(link->text().contains(u"Hide the advanced options"_s));

        // A manual proxy needs its server: the fields show, and what is typed reaches the wizard.
        manual->click();
        QCOMPARE(controller.proxyMode(), 2);
        auto *host = named<QLineEdit>(tab, u"Proxy server"_s);
        QVERIFY(host && host->isVisibleTo(&tab));
        QTest::keyClicks(host, u"proxy.local"_s);
        QCOMPARE(controller.proxyHost(), u"proxy.local"_s);
        named<QRadioButton>(tab, u"No proxy"_s)->click();
        QCOMPARE(controller.proxyMode(), 0);
        QVERIFY(!host->isVisibleTo(&tab));

        // Cancelling ends the wizard without an account.
        QSignalSpy finished(&controller, &AccountWizardController::finished);
        controller.cancel();
        QCOMPARE(finished.count(), 1);
        QCOMPARE(finished.first().first().toInt(), static_cast<int>(QDialog::Rejected));
    }

    void testAccountSelectorShowsTheNewAccountWhileItIsSetUp()
    {
        QVERIFY(AccountManager::instance()->accounts().isEmpty());
        AccountPanel panel;
        auto *selector = panel.findChild<QComboBox *>();
        QVERIFY(selector);
        QCOMPARE(selector->currentText(), u"No account"_s);
        QVERIFY(!selector->isEnabled());

        // While the first account is set up, the selector says so; without accounts there is nothing else to choose.
        panel.setNewAccountShown(true);
        QCOMPARE(selector->currentText(), u"New account"_s);
        QCOMPARE(selector->count(), 1);
        QVERIFY(!selector->isEnabled());
        QVERIFY(!panel.currentAccount());

        // Choosing it again changes nothing: the wizard is already in the body.
        QSignalSpy changed(&panel, &AccountPanel::currentAccountChanged);
        Q_EMIT selector->activated(selector->findText(u"New account"_s));
        QCOMPARE(changed.count(), 0);
        QCOMPARE(selector->currentText(), u"New account"_s);

        // When it ends, the selector is as before.
        panel.setNewAccountShown(false);
        QCOMPARE(selector->currentText(), u"No account"_s);
        QCOMPARE(selector->findText(u"New account"_s), -1);
        QVERIFY(!selector->isEnabled());
    }

    void testAccountSelectorChoosingAnAccountDropsTheNewOne()
    {
        auto account = Account::create();
        account->setUrl(QUrl(u"https://cde.example"_s));
        account->setDavUser(u"ana"_s);
        account->setCredentials(new FakeCredentials{new FakeQNAM({})});
        auto *state = AccountManager::instance()->addAccount(account);
        const auto removeAccount = qScopeGuard([state] {
            AccountManager::instance()->deleteAccount(state);
        });

        AccountPanel panel;
        auto *selector = panel.findChild<QComboBox *>();
        QCOMPARE(panel.currentAccount(), state);
        panel.setNewAccountShown(true);
        QCOMPARE(selector->currentText(), u"New account"_s);
        QVERIFY(selector->isEnabled());
        QVERIFY(!panel.currentAccount());

        // Choosing the account shows it again and drops «New account»: the window cancels the wizard on the signal.
        QSignalSpy changed(&panel, &AccountPanel::currentAccountChanged);
        Q_EMIT selector->activated(selector->findText(account->prettyName()));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(panel.currentAccount(), state);
        QCOMPARE(selector->findText(u"New account"_s), -1);

        // «+ Add account…» asks for the wizard and keeps the account selected.
        QSignalSpy add(&panel, &AccountPanel::addAccountRequested);
        Q_EMIT selector->activated(selector->findText(u"+ Add account…"_s));
        QCOMPARE(add.count(), 1);
        QCOMPARE(panel.currentAccount(), state);

        // The wizard added an account: it is selected.
        panel.setNewAccountShown(false);
        panel.selectLastAccount();
        QCOMPARE(panel.currentAccount(), state);
        QCOMPARE(changed.count(), 2);
    }

    void testAccountPanelLogOutRemovesTheAccountAfterAsking()
    {
        auto account = Account::create();
        account->setUrl(QUrl(u"https://cde.example"_s));
        account->setDavUser(u"ana"_s);
        account->setCredentials(new FakeCredentials{unavailableCde()});
        QPointer<AccountState> state = AccountManager::instance()->addAccount(account);
        const auto removeAccount = qScopeGuard([state] {
            if (state) {
                AccountManager::instance()->deleteAccount(state);
            }
        });
        QVERIFY(QMetaObject::invokeMethod(state,
                                          "slotConnectionValidatorResult",
                                          Q_ARG(OCC::ConnectionValidator::Status, ConnectionValidator::Connected),
                                          Q_ARG(QStringList, QStringList())));
        QVERIFY(state->isConnected());

        // The button follows the current account: while a new account is set up there is none.
        AnsweringPanel panel;
        auto *session = named<QPushButton>(panel, u"Log out"_s);
        QVERIFY(session && session->isEnabled());
        panel.setNewAccountShown(true);
        QVERIFY(!panel.currentAccount());
        QVERIFY(!session->isEnabled());
        panel.setNewAccountShown(false);

        // «Log out» asks first; «No» keeps the account as it is.
        session->click();
        QCOMPARE(panel.asked, 1);
        QCOMPARE(panel.askedFor, state.data());
        QCOMPARE(AccountManager::instance()->accounts().size(), 1);
        QVERIFY(state->isConnected());

        // The window can select an account of the list (a request of its credentials).
        QSignalSpy changed(&panel, &AccountPanel::currentAccountChanged);
        panel.selectAccount(state);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(panel.currentAccount(), state.data());

        // Signing in again happens in the body: the button stays «Log out» while the CDE wants the credentials.
        state->signOutByUi();
        QVERIFY(state->isSignedOut());
        QCOMPARE(session->text(), u"Log out"_s);
        QVERIFY(session->isEnabled());

        // «Yes» removes the account from this computer; the panel is left without one.
        QSignalSpy removed(AccountManager::instance(), &AccountManager::accountRemoved);
        panel.answer = true;
        session->click();
        QCOMPARE(panel.asked, 2);
        QCOMPARE(removed.count(), 1);
        QVERIFY(AccountManager::instance()->accounts().isEmpty());
        QVERIFY(!panel.currentAccount());
        QCOMPARE(panel.findChild<QComboBox *>()->currentText(), u"No account"_s);
        QVERIFY(!session->isEnabled());
    }

    void testClosingHidesTheWindowAndExitQuits()
    {
        // The program keeps running in the tray when its window closes, as Application sets it.
        const auto quitOnLastWindowClosed = QGuiApplication::quitOnLastWindowClosed();
        QGuiApplication::setQuitOnLastWindowClosed(false);
        const auto restore = qScopeGuard([quitOnLastWindowClosed] {
            QGuiApplication::setQuitOnLastWindowClosed(quitOnLastWindowClosed);
        });
        MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        // The × of the title bar: the window hides and the program goes on.
        QVERIFY(window.close());
        QVERIFY(window.isHidden());

        // «File › Minimize» does the same.
        QAction *minimize = nullptr;
        QAction *exit = nullptr;
        for (auto *menu : window.menuBar()->findChildren<QMenu *>()) {
            for (auto *action : menu->actions()) {
                if (action->text() == u"Minimize"_s) {
                    minimize = action;
                } else if (action->text() == u"Exit"_s) {
                    exit = action;
                }
            }
        }
        QVERIFY(minimize && exit);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        minimize->trigger();
        QVERIFY(window.isHidden());

        // «File › Exit» asks the application to quit, as ownCloudGui wires it. In Qt 6 that closes every window first
        // and gives up if one refuses: the window must let the program end.
        window.show();
        connect(&window, &MainWindow::quitRequested, &QCoreApplication::quit);
        QTimer::singleShot(0, exit, &QAction::trigger);
        QTimer tooLate;
        tooLate.setSingleShot(true);
        tooLate.callOnTimeout([] {
            QCoreApplication::exit(1);
        });
        tooLate.start(3000);
        QCOMPARE(QCoreApplication::exec(), 0);
        QVERIFY(window.isHidden());
    }

    void testSignInPageTakesThePasswordInTheBody()
    {
        auto account = Account::create();
        account->setUrl(QUrl(u"https://cde.example"_s));
        account->setDavUser(u"ana"_s);
        auto *credentials = new MemoryHttpCredentials(u"ana"_s);
        account->setCredentials(credentials);
        auto *state = AccountManager::instance()->addAccount(account);
        const auto removeAccount = qScopeGuard([state] {
            AccountManager::instance()->deleteAccount(state);
        });
        QSignalSpy asked(credentials, &AbstractCredentials::asked);

        SignInPage page;
        page.setAccount(state);
        auto *user = named<QLineEdit>(page, u"User"_s);
        auto *password = named<QLineEdit>(page, u"Password"_s);
        auto *button = named<QPushButton>(page, u"Sign in"_s);
        QVERIFY(user && password && button);
        QCOMPARE(user->text(), u"ana"_s);
        QVERIFY(user->isReadOnly());
        QVERIFY(password->findChild<QAction *>(u"showPassword"_s)); // the eye, as in the account setup

        // Without a password there is nothing to send.
        button->click();
        QCOMPARE(asked.count(), 0);
        QCOMPARE(shownError(page), u"Type the password."_s);

        // A password typed before the credentials ask for it waits for them, and goes at once when they do.
        password->setText(u"secreta"_s);
        button->click();
        QVERIFY(!button->isEnabled());
        QVERIFY(shownError(page).isEmpty());
        QCOMPARE(asked.count(), 0);
        page.askPassword(credentials);
        QCOMPARE(credentials->password(), u"secreta"_s);
        QCOMPARE(credentials->persisted, 1);
        QCOMPARE(asked.count(), 1);

        // Asked again: the CDE did not accept it. The next password goes at once, the credentials are waiting.
        page.askPassword(credentials);
        QCOMPARE(shownError(page), u"The CDE did not accept the user or password."_s);
        QVERIFY(button->isEnabled());
        password->setText(u"otra"_s);
        button->click();
        QCOMPARE(credentials->password(), u"otra"_s);
        QCOMPARE(asked.count(), 2);
        QVERIFY(shownError(page).isEmpty());

        // Leaving the account gives a waiting request up: the credentials end their asking without a password.
        page.askPassword(credentials);
        page.setAccount(nullptr);
        QCOMPARE(asked.count(), 3);
        QCOMPARE(credentials->persisted, 2);
    }

    void testCredentialsAskThePromptBeforeTheirDialog()
    {
        auto account = Account::create();
        account->setUrl(QUrl(u"https://cde.example"_s));
        auto *http = new MemoryHttpCredentials(u"ana"_s);
        account->setCredentials(http);
        RecordingPrompt prompt;
        CredentialsPrompt::setCurrent(&prompt);
        const auto restore = qScopeGuard([] {
            CredentialsPrompt::setCurrent(nullptr);
        });

        http->askFromUser(); // asks a moment later
        QTRY_COMPARE(prompt.passwords, (QList<Account *>{account.data()}));
        QVERIFY(prompt.browsers.isEmpty());

        WebFlowCredentials webFlow;
        webFlow.setAccount(account.data());
        webFlow.askFromUser();
        QCOMPARE(prompt.browsers, (QList<Account *>{account.data()}));
        QCOMPARE(prompt.passwords.size(), 1);
    }

    void testWebFlowRequestTakesThePasswordWhenTheCdeAsksForOne()
    {
        // Nextcloud keeps every saved account as «webflow» credentials; this CDE takes a user and password.
        auto account = Account::create();
        account->setUrl(QUrl(u"https://cde.example"_s));
        account->setCredentials(new FakeCredentials{unavailableCde()});
        auto *state = AccountManager::instance()->addAccount(account);
        const auto removeAccount = qScopeGuard([state] {
            AccountManager::instance()->deleteAccount(state);
        });
        WebFlowCredentials webFlow;
        webFlow.setAccount(account.data());
        QSignalSpy asked(&webFlow, &AbstractCredentials::asked);

        SignInPage page;
        page.setAccount(state);
        auto *button = named<QPushButton>(page, u"Sign in"_s);
        auto *password = named<QLineEdit>(page, u"Password"_s);
        QVERIFY(button && password);
        page.askBrowserSignIn(&webFlow);
        QVERIFY(!button->isEnabled()); // asking the CDE which form it takes
        QTRY_VERIFY(button->isEnabled());
        QCOMPARE(button->text(), u"Sign in"_s);
        QVERIFY(!password->isHidden());

        // The password goes to the webflow credentials, with the user of the account.
        password->setText(u"secreta"_s);
        button->click();
        QCOMPARE(asked.count(), 1);
        QCOMPARE(webFlow.password(), u"secreta"_s);
        QCOMPARE(webFlow.user(), named<QLineEdit>(page, u"User"_s)->text());
        QVERIFY(!webFlow.user().isEmpty());
    }

    void testSignInPageRunsTheBrowserFlowAndShowsItsError()
    {
        auto account = Account::create();
        account->setUrl(QUrl(u"https://cde.example"_s));
        account->setServerVersion(u"28.0.4"_s); // signs in in the browser
        account->setCredentials(new FakeCredentials{unavailableCde()});
        auto *state = AccountManager::instance()->addAccount(account);
        const auto removeAccount = qScopeGuard([state] {
            AccountManager::instance()->deleteAccount(state);
        });
        WebFlowCredentials webFlow;
        webFlow.setAccount(account.data());
        QSignalSpy asked(&webFlow, &AbstractCredentials::asked);

        SignInPage page;
        page.setAccount(state);
        auto *button = named<QPushButton>(page, u"Sign in"_s);
        QVERIFY(button);
        page.askBrowserSignIn(&webFlow);
        QTRY_COMPARE(button->text(), u"Open the browser"_s);
        QVERIFY(button->isEnabled());
        QVERIFY(named<QLineEdit>(page, u"Password"_s)->isHidden());

        // The browser only opens on request. The CDE answered 503 to the login flow: the error is on the page
        // and nothing went to the credentials.
        button->click();
        QTRY_VERIFY(!shownError(page).isEmpty());
        QCOMPARE(asked.count(), 0);
        QVERIFY(button->isEnabled());

        // Leaving the account gives the request up.
        page.setAccount(nullptr);
        QCOMPARE(asked.count(), 1);
    }

    void testFixedTabsAreOpenAndCannotBeClosed()
    {
        MainTabs tabs;
        auto created = 0;
        setUpTabs(tabs, created);
        QCOMPARE(tabs.openTabs(), (QList<Tab>{Tab::Projects, Tab::Files}));
        QCOMPARE(tabs.current(), Tab::Projects);
        tabs.close(Tab::Projects);
        tabs.toggle(Tab::Files);
        QCOMPARE(tabs.openTabs(), (QList<Tab>{Tab::Projects, Tab::Files}));
        QCOMPARE(created, 0);
    }

    void testFixedTabTakesANewTitle()
    {
        MainTabs tabs;
        auto created = 0;
        setUpTabs(tabs, created);
        tabs.setTitle(Tab::Files, {}, u"3.1 · Obra norte"_s, u"tip"_s);
        QCOMPARE(tabs.title(Tab::Files), u"3.1 · Obra norte"_s);
        tabs.setTitle(Tab::Activity, {}, u"no"_s, {}); // a closable tab keeps its title
        QCOMPARE(tabs.title(Tab::Activity), QString()); // not open
        tabs.open(Tab::Activity);
        tabs.setTitle(Tab::Activity, {}, u"no"_s, {});
        QCOMPARE(tabs.title(Tab::Activity), u"x"_s);
    }

    void testOpeningTwiceDoesNotDuplicate()
    {
        MainTabs tabs;
        auto created = 0;
        setUpTabs(tabs, created);
        QSignalSpy changed(&tabs, &MainTabs::openTabsChanged);
        tabs.open(Tab::Advanced);
        tabs.open(Tab::General);
        QCOMPARE(tabs.current(), Tab::General);
        tabs.open(Tab::Advanced);
        QCOMPARE(tabs.openTabs(), (QList<Tab>{Tab::Projects, Tab::Files, Tab::Advanced, Tab::General}));
        QCOMPARE(tabs.current(), Tab::Advanced);
        QCOMPARE(created, 2);
        QCOMPARE(changed.count(), 2);
        QVERIFY(tabs.page(Tab::Advanced));
        QVERIFY(!tabs.page(Tab::Network));
    }

    void testToggleOpensAndCloses()
    {
        MainTabs tabs;
        auto created = 0;
        setUpTabs(tabs, created);
        tabs.toggle(Tab::Network);
        QVERIFY(tabs.isOpen(Tab::Network));
        tabs.toggle(Tab::Network);
        QVERIFY(!tabs.isOpen(Tab::Network));
        QVERIFY(!tabs.page(Tab::Network));
        tabs.toggle(Tab::Network);
        QCOMPARE(created, 2); // a fresh page each time it opens
    }

    void testClosingCurrentSelectsLeftAndOtherKeepsCurrent()
    {
        MainTabs tabs;
        auto created = 0;
        setUpTabs(tabs, created);
        tabs.open(Tab::General);
        tabs.open(Tab::Network);
        tabs.open(Tab::Advanced);
        tabs.close(Tab::Network); // not the current one
        QCOMPARE(tabs.current(), Tab::Advanced);
        tabs.close(Tab::Advanced); // the current one: the tab on its left
        QCOMPARE(tabs.current(), Tab::General);
        tabs.close(Tab::General);
        QCOMPARE(tabs.current(), Tab::Files);
        QCOMPARE(tabs.openTabs(), (QList<Tab>{Tab::Projects, Tab::Files}));
    }

    void testProjectsTreeAndSavedChoice()
    {
        ProjectsModel model;
        model.setProjects(sample());
        QCOMPARE(model.projectCount(), 5);
        QCOMPARE(model.rowCount(), 3); // 1, 4, 5
        const auto parent = model.indexOf(1, 0); // a parent is of the first column («No.»)
        QCOMPARE(model.rowCount(parent), 2);
        QCOMPARE(model.rowCount(model.indexOf(1, ProjectsModel::Name)), 0); // only the first column has children
        QCOMPARE(model.parent(model.index(1, 0, parent)), parent);
        QCOMPARE(model.chosenIds(), (QList<qint64>{1, 2}));
        QVERIFY(!model.isChanged());
        QCOMPARE(model.project(2)->folderName, u"Planos"_s);
        QCOMPARE(model.indexOf(5, ProjectsModel::Size).data().toString(), u"—"_s);
        QCOMPARE(model.chosenServerBytes(), 5000);
    }

    void testProjectsIgnoreBrokenRowsAndNameFolders()
    {
        ProjectsModel model;
        model.setProjects({project(0, u"Sin id"_s),
                           project(7, u"A: B"_s, 0, true),
                           project(7, u"Repetido"_s),
                           project(8, u"A? B"_s, 0, true),
                           project(9, u"Huérfano"_s, 99)});
        QCOMPARE(model.projectCount(), 3);
        // Two chosen projects that the gateway would name the same get their identifier.
        QCOMPARE(model.project(7)->folderName, u"A- B (P7)"_s);
        QCOMPARE(model.project(8)->folderName, u"A- B (P8)"_s);
        QVERIFY(!model.parent(model.indexOf(9)).isValid()); // a missing parent leaves it at the top
        QCOMPARE(ProjectsModel::folderNameFor(u"  . "_s, u"ID"_s), u"ID"_s);
    }

    void testChoosingCascadesAndClearing()
    {
        ProjectsModel model;
        model.setProjects(sample());
        QSignalSpy summary(&model, &ProjectsModel::summaryChanged);
        const auto parent = model.indexOf(1);
        QCOMPARE(parent.data(Qt::CheckStateRole).toInt(), int(Qt::PartiallyChecked)); // 3 is not chosen
        model.setChosen(1, true);
        QCOMPARE(parent.data(Qt::CheckStateRole).toInt(), int(Qt::Checked));
        QCOMPARE(model.state(3), ProjectsModel::State::AddedOnSave);
        QVERIFY(model.isChanged());
        QVERIFY(model.setData(parent, Qt::Unchecked, Qt::CheckStateRole)); // a click unchecks it with its children
        QCOMPARE(model.chosenIds(), QList<qint64>{});
        QCOMPARE(model.state(2), ProjectsModel::State::RemovedOnSave);
        model.setChosen(4, true);
        model.startFromScratch(); // the first time on a computer: nothing checked, nothing in the folder
        QCOMPARE(model.chosenIds(), QList<qint64>{});
        QVERIFY(!model.isChanged());
        QCOMPARE(model.state(2), ProjectsModel::State::NotSynced); // not «will be removed»: it is not here
        QCOMPARE(model.savedFolderNames(), QStringList{});
        QCOMPARE(model.excludedFolders(), model.excludedFolders(true));
        QCOMPARE(summary.count(), 4);
        QVERIFY(!model.setData(model.indexOf(1, ProjectsModel::Size), Qt::Checked, Qt::CheckStateRole));
    }

    void testExcludedFoldersAreTheProjectsNotSaved()
    {
        ProjectsModel model;
        model.setProjects(sample());
        // Only the saved choice counts: checking without «Sync» does not change what is created.
        model.setChosen(4, true);
        QCOMPARE(model.excludedFolders(), (QStringList{u"Cálculo/"_s, u"Hospital/"_s, u"Obra sur/"_s}));
        QCOMPARE(model.excludedFolders(true), (QStringList{u"Cálculo/"_s, u"Hospital/"_s, u"Obra norte/"_s, u"Obra sur/"_s, u"Planos/"_s}));

        // A folder that holds a saved project's folder is not excluded, or the saved one could not sync.
        auto nested = project(11, u"Hijo"_s, 10, true);
        nested.insert(u"carpeta"_s, u"Padre/Hijo"_s);
        auto holder = project(10, u"Padre"_s);
        holder.insert(u"carpeta"_s, u"Padre"_s);
        model.setProjects({holder, nested, project(12, u"Otro"_s)});
        QCOMPARE(model.excludedFolders(), QStringList{u"Otro/"_s});

        // Two projects with the same folder name, one chosen: the chosen one's folder is not excluded.
        auto chosenTwin = project(21, u"ARQUITECTURA"_s, 0, true);
        chosenTwin.insert(u"carpeta"_s, u"ARQUITECTURA"_s);
        model.setProjects({chosenTwin, project(22, u"ARQUITECTURA"_s), project(23, u"ARQUITECTURA LEAN"_s)});
        QCOMPARE(model.excludedFolders(), QStringList{u"ARQUITECTURA LEAN/"_s});
        QCOMPARE(model.excludedFolders(true), (QStringList{u"ARQUITECTURA LEAN/"_s, u"ARQUITECTURA/"_s}));

        model.setProjects({});
        QVERIFY(model.excludedFolders(true).isEmpty());
    }

    void testFolderWaitsForTheListOfProjectsBeforeItsFirstSync()
    {
        FakeFolder fakeFolder{FileInfo{}};
        auto *folder = FolderMan::instance()->addFolder(&fakeFolder.accountState(), folderDefinition(fakeFolder.localPath()));
        QVERIFY(folder);
        const auto removeFolder = qScopeGuard([folder] {
            FolderMan::instance()->removeFolder(folder);
        });
        QVERIFY(folder->canSync());

        // A new folder waits for the list of projects: no sync, whatever resumes or forces one.
        ProjectsTab::holdUntilFirstChoice(folder);
        QVERIFY(folder->isWaitingForProjects());
        QVERIFY(!folder->syncPaused());
        QVERIFY(!folder->canSync());
        QVERIFY(folder->journalDb()->isWaitingForProjects()); // survives a restart
        folder->setSyncPaused(true);
        folder->setSyncPaused(false);
        FolderMan::instance()->forceSyncForFolder(folder);
        QTest::qWait(50);
        QVERIFY(!folder->isSyncRunning());
        QVERIFY(!FolderMan::instance()->isAnySyncRunning());

        // The control panel says so, and offers nothing to pause, resume or sync.
        SyncControlPanel panel;
        QVERIFY(panel.isWaitingForProjects());
        QVERIFY(!panel.isPaused());
        QLabel *state = nullptr;
        for (auto *label : panel.findChildren<QLabel *>()) {
            if (label->text().contains(u"Waiting for the list of projects of the CDE"_s)) {
                state = label;
            }
        }
        QVERIFY(state);
        auto enabledButtons = 0;
        for (auto *button : panel.findChildren<QToolButton *>()) {
            enabledButtons += button->isEnabled() ? 1 : 0;
        }
        QCOMPARE(enabledButtons, 1); // only the light mode

        // The list came and every project is excluded: the folder may sync.
        folder->setWaitingForProjects(false);
        QVERIFY(folder->canSync());
        QVERIFY(!folder->journalDb()->isWaitingForProjects());
        QVERIFY(!panel.isWaitingForProjects());
        QVERIFY(!state->text().contains(u"Waiting"_s));
    }

    void testStateAndProgress()
    {
        ProjectsModel model;
        model.setProjects(sample());
        const auto banner = [&model](qint64 id) {
            return model.indexOf(id, ProjectsModel::Synced).data().toString();
        };
        QCOMPARE(model.state(4), ProjectsModel::State::NotSynced);
        QCOMPARE(model.progress(4), -1.0);
        QCOMPARE(banner(4), u"Does not sync"_s);
        QCOMPARE(model.state(1), ProjectsModel::State::Ok);
        QCOMPARE(model.progress(1), 100.0);
        QCOMPARE(banner(1), u"Synced 100 %"_s);
        model.setChosen(4, true);
        QCOMPARE(banner(4), u"Adding… 0 s"_s); // just checked
        model.setChosen(2, false);
        QVERIFY(banner(2).startsWith(u"Removing… "_s));
        model.setTransfers({{u"Obra norte"_s, {0, 1000, 0}}});
        QCOMPARE(model.state(1), ProjectsModel::State::Syncing);
        QCOMPARE(model.progress(1), 75.0);
        QCOMPARE(banner(1), u"Syncing 75,0 %"_s);
        model.setFolderState(ProjectsModel::FolderState::Paused);
        QCOMPARE(model.state(1), ProjectsModel::State::Paused);
        QCOMPARE(banner(1), u"Paused"_s);
        model.setTransfers({{u"Obra norte"_s, {0, 0, 2}}});
        QCOMPARE(model.state(1), ProjectsModel::State::Error);
        QCOMPARE(banner(1), u"With errors"_s);
        // More to transfer than the CDE says it weighs: never below 0 %.
        model.setTransfers({{u"Obra norte"_s, {9000, 0, 0}}});
        QCOMPARE(model.progress(1), 0.0);
        model.setFolderState(ProjectsModel::FolderState::Syncing);

        // A run with content goes by bytes, counting what already went of the file being transferred.
        model.setTransfers({{u"Obra norte"_s, {.downBytes = 600, .runBytes = 1000, .movingBytes = 100, .itemsLeft = 2, .runItems = 4}}});
        QCOMPARE(model.progress(1), 50.0);
        QCOMPARE(banner(1), u"Syncing 50,0 %"_s);
        // A run of only folders and placeholders goes by items, and is syncing until the last one.
        model.setTransfers({{u"Obra norte"_s, {.itemsLeft = 1, .runItems = 4}}});
        QCOMPARE(model.state(1), ProjectsModel::State::Syncing);
        QCOMPARE(model.progress(1), 75.0);
        QCOMPARE(banner(1), u"Syncing 75,0 %"_s);
        model.setTransfers({{u"Obra norte"_s, {.runItems = 4}}});
        QCOMPARE(model.state(1), ProjectsModel::State::Ok);
        QCOMPARE(banner(1), u"Synced 100 %"_s);
    }

    void testProgressWeighsBytesAndItems()
    {
        using Transfer = ProjectsModel::Transfer;
        const auto weight = MainWindowMetrics::itemProgressBytes;
        QCOMPARE(ProjectsModel::progressOf({}), -1.0); // nothing of the run there
        QCOMPARE(ProjectsModel::progressOf(Transfer{.itemsLeft = 5, .runItems = 10}), 50.0);
        // Nine placeholders done and one file still to download that weighs as much as ten items: not 0 %, not 90 %.
        auto mixed = Transfer{.downBytes = 10 * weight, .runBytes = 10 * weight, .itemsLeft = 1, .runItems = 10};
        QCOMPARE(ProjectsModel::progressOf(mixed), 45.0);
        mixed.movingBytes = 5 * weight; // half of the file already went
        QCOMPARE(ProjectsModel::progressOf(mixed), 70.0);
        mixed = {.runBytes = 10 * weight, .runItems = 10};
        QCOMPARE(ProjectsModel::progressOf(mixed), 100.0);
        // More moving than left: never past 100 %.
        QCOMPARE(ProjectsModel::progressOf(Transfer{.runBytes = 10, .movingBytes = 50, .runItems = 1}), 100.0);

        // One decimal, rounded down: «100,0» only when it is whole.
        QCOMPARE(ProjectsModel::percentText(99.96), u"99,9"_s);
        QCOMPARE(ProjectsModel::percentText(100.0), u"100,0"_s);
        QCOMPARE(ProjectsModel::percentText(40.35), u"40,3"_s);
        QCOMPARE(ProjectsModel::percentText(-3.0), u"0,0"_s);
    }

    void testSyncedProjectFoldersAreBlue()
    {
        using State = ProjectsModel::State;
        const QColor blue(0x2b, 0x6c, 0xb0); // the blue of the projects; the folders inside them are yellow
        for (const auto state : {State::Ok, State::Checking, State::Syncing, State::Paused, State::Error}) {
            QCOMPARE(ProjectsModel::folderColor(state), blue);
        }
        for (const auto state : {State::NotSynced, State::AddedOnSave, State::RemovedOnSave, State::Removing}) {
            QCOMPARE(ProjectsModel::folderColor(state), MainWindowMetrics::colorFolderOff);
        }
    }

    void testAppliedChoiceShowsProgressUntilTheRunEnds()
    {
        ProjectsModel model;
        model.setProjects(sample());
        const auto banner = [&model](qint64 id) {
            return model.indexOf(id, ProjectsModel::Synced).data().toString();
        };
        const auto busy = [&model](qint64 id) {
            return model.indexOf(id, ProjectsModel::Synced).data(ProjectsModel::BusyRole).toBool();
        };
        QVERIFY(!model.hasWork());
        QVERIFY(!busy(1));

        // Checked or unchecked: under way at once, before the choice is sent.
        model.setChosen(4, true);
        model.setChosen(2, false);
        QVERIFY(model.hasWork());
        QVERIFY(busy(4));
        QVERIFY(busy(2));
        // Waiting for the CDE: no percentage there, the seconds instead.
        static const QRegularExpression seconds(u"^(Adding|Removing)… \\d+ s$"_s);
        QVERIFY2(seconds.match(banner(4)).hasMatch(), qPrintable(banner(4)));
        QVERIFY(banner(4).startsWith(u"Adding…"_s));
        QVERIFY(banner(2).startsWith(u"Removing…"_s));

        // The CDE kept the choice: each one shows its percentage until the sync that does it ends.
        auto applied = sample();
        applied[1] = project(2, u"Planos"_s, 1, false);
        applied[3] = project(4, u"Hospital"_s, 0, true);
        model.setProjects(applied, true);
        QVERIFY(model.hasWork());
        QCOMPARE(model.state(4), ProjectsModel::State::Syncing);
        QCOMPARE(banner(4), u"Waiting for the sync…"_s);
        QVERIFY(busy(4)); // no items counted yet
        QCOMPARE(model.state(2), ProjectsModel::State::Removing);
        QCOMPARE(banner(2), u"Removing…"_s);
        // The run explores the folders: what it found so far, still without a percentage.
        model.setTransfers({}, true);
        QCOMPARE(banner(4), u"Exploring…"_s);
        model.setTransfers({{u"Hospital"_s, {.foundItems = 3}}}, true);
        QCOMPARE(banner(4), u"Exploring… 3 found"_s);
        QVERIFY(busy(4));
        QCOMPARE(model.state(1), ProjectsModel::State::Ok); // not part of the choice

        model.setTransfers({{u"Hospital"_s, {.itemsLeft = 1, .runItems = 4}}, {u"Planos"_s, {.itemsLeft = 1, .runItems = 2}}});
        QCOMPARE(banner(4), u"Syncing 75,0 %"_s);
        QVERIFY(!busy(4));
        QCOMPARE(banner(2), u"Removing 50,0 %"_s);

        // Every item done, but the run has not ended: still under way.
        model.setTransfers({{u"Hospital"_s, {.runItems = 4}}});
        QCOMPARE(model.state(4), ProjectsModel::State::Syncing);
        QCOMPARE(banner(4), u"Syncing 100,0 %"_s);

        model.setTransfers({});
        model.runEnded();
        QVERIFY(!model.hasWork());
        QCOMPARE(model.state(4), ProjectsModel::State::Ok);
        QCOMPARE(banner(4), u"Synced 100 %"_s);
        QCOMPARE(model.state(2), ProjectsModel::State::NotSynced);

        // A list that only arrives (not after a choice) leaves nothing under way.
        model.setProjects(sample());
        QVERIFY(!model.hasWork());
    }

    void testSameTreeKeepsTheRows()
    {
        ProjectsModel model;
        model.setProjects(sample());
        QSignalSpy reset(&model, &QAbstractItemModel::modelReset);
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        QSignalSpy projects(&model, &ProjectsModel::projectsChanged);
        const QPersistentModelIndex child = model.indexOf(2);
        QVERIFY(child.isValid());

        // The answer to a choice brings the same tree: the rows (what is open and selected) stay.
        auto applied = sample();
        applied[3] = project(4, u"Hospital"_s, 0, true);
        model.setProjects(applied, true);
        QCOMPARE(reset.count(), 0);
        QVERIFY(changed.count() > 0);
        QCOMPARE(projects.count(), 1);
        QVERIFY(child.isValid());
        QCOMPARE(child.data().toString(), u"Planos"_s);
        QVERIFY(model.isSaved(4));

        // Another tree: the list starts again.
        model.setProjects({project(7, u"Nueva"_s)});
        QCOMPARE(reset.count(), 1);
        QCOMPARE(projects.count(), 2);
        QVERIFY(!child.isValid());
    }

    void testLocalUsageOnlyForProjectsInTheFolder()
    {
        ProjectsModel model;
        model.setProjects(sample());
        const auto when = QDateTime::currentDateTime();
        model.setLocalUsage({{u"Obra norte"_s, {300, when}}, {u"Hospital"_s, {900, when}}});
        QCOMPARE(model.localUsage(1).bytes, 300);
        QCOMPARE(model.localUsage(4).bytes, 0); // not chosen: what is left on the disk does not count
        QCOMPARE(model.chosenLocalBytes(), 300);
        QCOMPARE(model.indexOf(4, ProjectsModel::Modified).data().toString(), u"—"_s);
        QCOMPARE(model.savedFolderNames(), (QStringList{u"Obra norte"_s, u"Planos"_s}));
    }

    void testFilterKeepsParentsAndCounts()
    {
        ProjectsModel model;
        model.setProjects(sample());
        ProjectsFilterModel filter;
        filter.setSourceModel(&model);
        QCOMPARE(filter.matchingCount(), 5);
        filter.setSearch(u"  plan "_s);
        QCOMPARE(filter.matchingIds(), QList<qint64>{2});
        QCOMPARE(filter.rowCount(), 1); // «Obra norte» shows as context
        QCOMPARE(filter.rowCount(filter.index(0, 0)), 1);
        filter.setSearch({});
        filter.setFilter(ProjectsFilterModel::Filter::InFolder);
        QCOMPARE(filter.matchingIds(), (QList<qint64>{1, 2}));
        filter.setFilter(ProjectsFilterModel::Filter::Downloaded);
        QCOMPARE(filter.matchingCount(), 0);
        model.setLocalUsage({{u"Planos"_s, {10, QDateTime::currentDateTime()}}});
        QCOMPARE(filter.matchingIds(), QList<qint64>{2});
        filter.setFilter(ProjectsFilterModel::Filter::Pending);
        model.setTransfers({{u"Obra norte"_s, {5, 0, 0}}});
        QCOMPARE(filter.matchingIds(), QList<qint64>{1});
        filter.setSearch(u"nada"_s);
        QCOMPARE(filter.rowCount(), 0);
    }

    void testOnlyChecksCountAsEditingTheChoice()
    {
        // Checking applies the choice by itself (see ProjectsTab): a list arriving or a restored choice must not.
        ProjectsModel model;
        QSignalSpy edited(&model, &ProjectsModel::choiceEdited);
        model.setProjects(sample());
        model.startFromScratch();
        model.restoreChoice({1, 2});
        QCOMPARE(edited.count(), 0);
        model.setChosen(4, true);
        QCOMPARE(edited.count(), 1);
        QVERIFY(model.setData(model.indexOf(4, ProjectsModel::Name), Qt::Unchecked, Qt::CheckStateRole)); // a click
        QCOMPARE(edited.count(), 2);
        model.setChosen(QList<qint64>{1, 4}, true); // «Select all» of a list
        QCOMPARE(edited.count(), 3);
        model.setChosen(99, true); // not in the list
        QCOMPARE(edited.count(), 3);
    }

    void testOutlineNumbersFollowTheNames()
    {
        auto projects = sample();
        projects.append(project(6, u"Estructuras"_s, 2)); // a grandchild: Obra norte › Planos › Estructuras
        ProjectsModel model;
        model.setProjects(projects);
        // Roots by name: Hospital, Obra norte, Obra sur; the children of Obra norte by name too: Cálculo, Planos.
        QCOMPARE(model.number(4), u"1"_s);
        QCOMPARE(model.number(1), u"2"_s);
        QCOMPARE(model.number(3), u"2.1"_s);
        QCOMPARE(model.number(2), u"2.2"_s);
        QCOMPARE(model.number(6), u"2.2.1"_s);
        QCOMPARE(model.number(5), u"3"_s);
        QCOMPARE(model.number(99), QString()); // not in the list
        QCOMPARE(model.indexOf(3, ProjectsModel::Number).data().toString(), u"2.1"_s);
        QCOMPARE(model.indexOf(3).row(), 0); // Cálculo before Planos
        QCOMPARE(model.headerData(ProjectsModel::Number, Qt::Horizontal).toString(), u"No."_s);

        // A search shows the number the project has in the whole list.
        ProjectsFilterModel filter;
        filter.setSourceModel(&model);
        filter.setSearch(u"Planos"_s);
        QCOMPARE(filter.matchingIds(), QList<qint64>{2});
        QCOMPARE(model.number(2), u"2.2"_s);

        // The «No.» column sorts as numbers: 2 before 10, 2.1 before 2.10 (as text «10» would go before «2»).
        QJsonArray many;
        for (auto i = 1; i <= 12; ++i) {
            many.append(project(i, u"P%1"_s.arg(i, 2, 10, QLatin1Char('0'))));
        }
        for (auto i = 1; i <= 10; ++i) {
            many.append(project(100 + i, u"H%1"_s.arg(i, 2, 10, QLatin1Char('0')), 2));
        }
        model.setProjects(many);
        model.showAll();
        ProjectsFilterModel sorted;
        sorted.setSourceModel(&model);
        sorted.sort(ProjectsModel::Number, Qt::AscendingOrder);
        QCOMPARE(sorted.index(1, ProjectsModel::Number).data().toString(), u"2"_s);
        QCOMPARE(sorted.index(9, ProjectsModel::Number).data().toString(), u"10"_s);
        const auto two = sorted.index(1, 0);
        QCOMPARE(sorted.index(1, ProjectsModel::Number, two).data().toString(), u"2.2"_s);
        QCOMPARE(sorted.index(9, ProjectsModel::Number, two).data().toString(), u"2.10"_s);
        sorted.sort(ProjectsModel::Number, Qt::DescendingOrder);
        QCOMPARE(sorted.index(0, ProjectsModel::Number).data().toString(), u"12"_s);
    }

    void testListGrowsAPageAtATime()
    {
        // 45 top-level projects, given Z to A, and a child of the last one by name.
        QJsonArray many;
        for (auto i = 45; i >= 1; --i) {
            many.append(project(i, u"Proyecto %1"_s.arg(i, 2, 10, QLatin1Char('0'))));
        }
        many.append(project(100, u"Hijo"_s, 45));
        ProjectsModel model;
        model.setProjects(many);
        QCOMPARE(model.rowCount(), MainWindowMetrics::projectsPageSize);
        QCOMPARE(model.shownRootCount(), 20);
        QCOMPARE(model.index(0, ProjectsModel::Name).data().toString(), u"Proyecto 01"_s); // the top of the list
        QVERIFY(!model.index(20, ProjectsModel::Name).isValid());
        QVERIFY(model.canFetchMore({}));
        QVERIFY(!model.canFetchMore(model.index(0, 0)));

        // The whole list counts even before it is shown: exclusions, totals, «Select all».
        QCOMPARE(model.projectCount(), 46);
        QCOMPARE(model.allIds().size(), 46);
        QCOMPARE(model.excludedFolders(true).size(), 46);
        ProjectsFilterModel filter;
        filter.setSourceModel(&model);
        QCOMPARE(filter.matchingCount(), 46);
        filter.setSearch(u"Hijo"_s);
        QCOMPARE(filter.matchingIds(), QList<qint64>{100});
        model.setChosen(100, true); // a project not shown yet can still be checked
        QVERIFY(model.isChosen(100));

        QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);
        model.fetchMore({});
        QCOMPARE(model.rowCount(), 40);
        QCOMPARE(inserted.count(), 1);
        QCOMPARE(inserted.first().at(1).toInt(), 20);
        QCOMPARE(inserted.first().at(2).toInt(), 39);
        model.fetchMore({});
        QCOMPARE(model.rowCount(), 45); // the last page is shorter
        QVERIFY(!model.canFetchMore({}));
        model.fetchMore({});
        QCOMPARE(inserted.count(), 2);
        QCOMPARE(model.rowCount(model.index(44, 0)), 1); // «Proyecto 45» with its child

        model.setProjects(many); // the same list (the answer to a choice) keeps the pages shown
        QCOMPARE(model.rowCount(), 45);
        auto fewer = many;
        fewer.removeLast();
        model.setProjects(fewer); // another list starts again with one page
        QCOMPARE(model.rowCount(), 20);
        model.setProjects(many);
        model.showAll();
        QCOMPARE(model.rowCount(), 45);
        model.setProjects({});
        QCOMPARE(model.rowCount(), 0);
        QVERIFY(!model.canFetchMore({}));
    }

    void testRestoredChoiceKeepsOnlyProjectsStillListed()
    {
        ProjectsModel model;
        model.setProjects(sample());
        model.setChosen(4, true);
        const auto checks = model.chosenIds(); // 1, 2, 4
        // A newer list without project 4.
        auto newer = sample();
        newer.removeAt(3);
        model.setProjects(newer);
        QSignalSpy summary(&model, &ProjectsModel::summaryChanged);
        model.restoreChoice(checks);
        QCOMPARE(model.chosenIds(), (QList<qint64>{1, 2}));
        QCOMPARE(summary.count(), 1);
        model.restoreChoice({});
        QCOMPARE(model.chosenIds(), QList<qint64>{});
        QVERIFY(model.isChanged());
    }

    void testRecentKeptListIsShownWithoutAskingTheCde()
    {
        FakeFolder fakeFolder{FileInfo{}};
        auto *folder = FolderMan::instance()->addFolder(&fakeFolder.accountState(), folderDefinition(fakeFolder.localPath()));
        QVERIFY(folder);
        FolderMan::instance()->setSyncEnabled(false); // the folder released below must not sync in the test
        const auto cleanUp = qScopeGuard([folder] {
            FolderMan::instance()->removeFolder(folder);
            FolderMan::instance()->setSyncEnabled(true);
        });
        ProjectsTab::holdUntilFirstChoice(folder);
        auto requests = 0;
        fakeFolder.setServerOverride(
            [&requests, &fakeFolder](QNetworkAccessManager::Operation op, const QNetworkRequest &request, QIODevice *) -> QNetworkReply * {
                if (!request.url().path().endsWith(u"cmdc/proyectos"_s)) {
                    return nullptr; // the usual fake server
                }
                ++requests;
                const auto body = QJsonDocument(QJsonObject{{u"proyectos"_s, sample()}}).toJson();
                return new FakePayloadReply(op, request, body, fakeFolder.account()->networkAccessManager());
            });
        // The list kept for this person at this server, received a moment ago.
        const auto path = MainWindowUtils::projectsCachePath(ConfigFile().configPath(), fakeFolder.account()->userIdAtHostWithPort());
        const auto dropKeptList = qScopeGuard([path] {
            QFile::remove(path);
        });
        QVERIFY(MainWindowUtils::saveJsonArray(path, sample()));
        const auto messageOf = [](ProjectsTab &tab) -> QLabel * {
            for (auto *label : tab.findChildren<QLabel *>()) {
                if (label->isVisibleTo(&tab) && !label->text().isEmpty() && label->parentWidget() == &tab) {
                    return label;
                }
            }
            return nullptr;
        };

        // Recent: it is the list. Nothing is asked of the CDE, every project is excluded and the folder goes on.
        ProjectsTab tab;
        tab.setAccount(&fakeFolder.accountState());
        tab.show();
        QVERIFY(tab.projectsModel()->projectCount() > 0);
        QCOMPARE(requests, 0);
        QVERIFY(!folder->isWaitingForProjects());
        auto ok = false;
        QVERIFY(!folder->journalDb()->getSelectiveSyncList(SyncJournalDb::SelectiveSyncBlackList, &ok).isEmpty());
        QVERIFY(ok);
        auto *hint = messageOf(tab);
        QVERIFY(hint);
        QVERIFY(hint->text().startsWith(u"Check the projects you want"_s));
        // Above the list, where it is read, not at the foot.
        auto *view = tab.findChild<QTreeView *>();
        QVERIFY(view);
        tab.layout()->activate();
        QVERIFY(hint->geometry().bottom() <= view->geometry().top());

        // Kept long ago: only a start, the CDE is asked. The wait is said as what it is, without a counter yet.
        {
            QFile kept(path);
            QVERIFY(kept.open(QIODevice::ReadWrite));
            QVERIFY(kept.setFileTime(QDateTime::currentDateTime().addSecs(-2 * 3600), QFileDevice::FileModificationTime));
        }
        ProjectsTab other;
        other.setAccount(&fakeFolder.accountState());
        other.show();
        QCOMPARE(requests, 1);
        auto *waiting = messageOf(other);
        QVERIFY(waiting);
        QCOMPARE(waiting->text(), u"Updating the list of projects to choose from: waiting for the CDE to answer…"_s);
        QTRY_VERIFY(waiting->text().startsWith(u"Check the projects you want"_s)); // the list came
        QVERIFY(QFileInfo(path).lastModified().secsTo(QDateTime::currentDateTime()) < 60); // kept again, as of now

        // Asked for by the person: the CDE is asked whatever the age.
        tab.refreshFromCde();
        QCOMPARE(requests, 2);
    }

    void testListWaitsForTheConnectionAndIsAskedAgainWhenItsAnswerIsLost()
    {
        // The CDE answers the list only once the test lets it; until then a request hangs, as one on its way.
        auto answers = false;
        auto requests = 0;
        auto account = Account::create();
        account->setUrl(QUrl(u"https://cde.example"_s));
        account->setDavUser(u"ana"_s);
        account->setCredentials(new RenewingCredentials(
            [&answers, &requests](QNetworkAccessManager::Operation op, const QNetworkRequest &request, QNetworkAccessManager *qnam) -> QNetworkReply * {
                if (!request.url().path().endsWith(u"cmdc/proyectos"_s)) {
                    return new FakeErrorReply(op, request, qnam, 503);
                }
                ++requests;
                if (!answers) {
                    return new SilentReply(op, request, qnam);
                }
                return new FakePayloadReply(op, request, QJsonDocument(QJsonObject{{u"proyectos"_s, sample()}}).toJson(), qnam);
            }));
        FakeAccountState state(account);
        state.setStateForTesting(AccountState::Disconnected);
        const auto path = MainWindowUtils::projectsCachePath(ConfigFile().configPath(), account->userIdAtHostWithPort());
        QFile::remove(path);
        const auto dropKeptList = qScopeGuard([path] {
            QFile::remove(path);
        });
        ProjectsTab tab;
        const auto message = [&tab]() -> QString {
            for (auto *label : tab.findChildren<QLabel *>()) {
                if (label->isVisibleTo(&tab) && !label->text().isEmpty() && label->parentWidget() == &tab) {
                    return label->text();
                }
            }
            return {};
        };

        // Not connected yet: nothing is sent, and the message says so.
        tab.setAccount(&state);
        tab.show();
        QCOMPARE(requests, 0);
        QCOMPARE(message(), u"Connecting to the CDE to ask for the list of projects…"_s);
        // The CDE answers that it is busy: said with the state Nextcloud gives, still without sending anything.
        state.setStateForTesting(AccountState::ServiceUnavailable);
        QCOMPARE(message(), u"The CDE does not answer yet (Service unavailable): the list of projects is asked for as soon as it connects."_s);
        QCOMPARE(requests, 0);

        // Connected: the list is asked for, and the message says the program waits for the CDE.
        state.setStateForTesting(AccountState::Connected);
        QCOMPARE(requests, 1);
        QCOMPARE(message(), u"Asking the CDE for the list of projects to choose from: waiting for its answer…"_s);

        // Nextcloud renews the network access with the request on its way, which goes without an answer: asked again.
        account->resetNetworkAccessManager();
        QTRY_COMPARE(requests, 2);
        QCOMPARE(message(), u"Asking the CDE for the list of projects to choose from: waiting for its answer…"_s);

        // Lost again: no endless counter, but the reason and «Retry».
        account->resetNetworkAccessManager();
        QTRY_VERIFY(message().contains(u"the connection with the CDE was restarted"_s));
        QVERIFY(message().contains(u"Retry"_s));
        QCOMPARE(requests, 2);

        // «Retry» with the CDE answering: the list comes.
        answers = true;
        QLabel *retry = nullptr;
        for (auto *label : tab.findChildren<QLabel *>()) {
            if (label->text().contains(u"Retry"_s)) {
                retry = label;
            }
        }
        QVERIFY(retry);
        Q_EMIT retry->linkActivated(u"retry"_s);
        QTRY_VERIFY(tab.projectsModel()->projectCount() > 0);
        QCOMPARE(requests, 3);
        QVERIFY(!message().contains(u"Retry"_s));
    }

    void testProjectsCacheRoundTrip()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto path = MainWindowUtils::projectsCachePath(dir.path(), u"admin@cde"_s);
        QVERIFY(path.startsWith(dir.path()));
        QVERIFY(MainWindowUtils::loadJsonArray(path).isEmpty()); // nothing kept yet

        QVERIFY(MainWindowUtils::saveJsonArray(path, sample()));
        QCOMPARE(MainWindowUtils::loadJsonArray(path), sample());
        QVERIFY(MainWindowUtils::saveJsonArray(path, {project(9, u"Solo"_s)})); // replaced whole
        QCOMPARE(MainWindowUtils::loadJsonArray(path).size(), 1);

        QFile broken(path);
        QVERIFY(broken.open(QIODevice::WriteOnly));
        broken.write("{not json");
        broken.close();
        QVERIFY(MainWindowUtils::loadJsonArray(path).isEmpty());
        QVERIFY(!MainWindowUtils::saveJsonArray(dir.filePath(u"missing/cache.json"_s), sample()));
    }

    void testTrackerCountsPerProject()
    {
        ProjectSyncTracker tracker;
        QSignalSpy changed(&tracker, &ProjectSyncTracker::changed);
        auto folderItem = item(u"Obra norte/planos"_s, SyncFileItem::Down, 0, ItemTypeDirectory);
        auto placeholder = item(u"Obra norte/b.dwg"_s, SyncFileItem::Down, 500, ItemTypeVirtualFile);
        auto atRoot = item(u"suelto.txt"_s, SyncFileItem::Up, 70);
        auto down = item(u"Obra norte/a.dwg"_s, SyncFileItem::Down, 300);
        auto up = item(u"Hospital/c.pdf"_s, SyncFileItem::Up, 40);
        auto failed = item(u"Hospital/d.pdf"_s, SyncFileItem::Up, 60);
        tracker.addPending({folderItem, placeholder, atRoot, down, up, failed, nullptr});
        auto transfers = tracker.transfers();
        QCOMPARE(transfers.size(), 2);
        QCOMPARE(transfers.value(u"Obra norte"_s).downBytes, 300);
        QCOMPARE(transfers.value(u"Hospital"_s).upBytes, 100);
        // The folder and the placeholder transfer no bytes, but are items of the run.
        QCOMPARE(transfers.value(u"Obra norte"_s).runBytes, 300);
        QCOMPARE(transfers.value(u"Obra norte"_s).runItems, 3);
        QCOMPARE(transfers.value(u"Obra norte"_s).itemsLeft, 3);

        // What already went of a file being transferred; a placeholder or an unknown file adds nothing.
        ProgressInfo info;
        info.adjustTotalsForFile(*down);
        info.setProgressItem(*down, 120);
        tracker.progress(info);
        QCOMPARE(tracker.transfers().value(u"Obra norte"_s).movingBytes, 120);
        // Under any path: a file, a folder, the project; a name that only starts the same is not inside.
        const auto file = tracker.transferUnder(u"Obra norte/a.dwg"_s);
        QCOMPARE(file.runItems, 1);
        QCOMPARE(file.runBytes, 300);
        QCOMPARE(file.downBytes, 300);
        QCOMPARE(file.movingBytes, 120);
        QCOMPARE(ProjectsModel::progressOf(file), 100.0 * (120 + 0) / (300 + MainWindowMetrics::itemProgressBytes));
        QCOMPARE(tracker.transferUnder(u"Obra norte"_s).runItems, 3);
        QCOMPARE(tracker.transferUnder(u"Obra norte/planos"_s).runItems, 1);
        QCOMPARE(tracker.transferUnder(u"Obra"_s).runItems, 0);
        QCOMPARE(ProjectsModel::progressOf(tracker.transferUnder(u"Obra"_s)), -1.0);
        tracker.progress(info); // the same: no change
        QCOMPARE(changed.count(), 2);

        tracker.complete(down);
        failed->_status = SyncFileItem::NormalError;
        tracker.complete(failed);
        tracker.complete(down); // twice: nothing more to subtract
        transfers = tracker.transfers();
        QCOMPARE(transfers.value(u"Obra norte"_s).downBytes, 0);
        QCOMPARE(transfers.value(u"Obra norte"_s).movingBytes, 0); // completed: counted as done, not as moving
        QCOMPARE(tracker.transferUnder(u"Obra norte/a.dwg"_s).itemsLeft, 0);
        QCOMPARE(ProjectsModel::progressOf(tracker.transferUnder(u"Obra norte/a.dwg"_s)), 100.0);
        QCOMPARE(transfers.value(u"Obra norte"_s).itemsLeft, 2);
        QCOMPARE(transfers.value(u"Hospital"_s).upBytes, 40);
        QCOMPARE(transfers.value(u"Hospital"_s).errors, 1);

        QSignalSpy ended(&tracker, &ProjectSyncTracker::runEnded);
        tracker.finish(); // ended well: complete (100 %) until the next run, the errors stay
        QCOMPARE(ended.count(), 1);
        QCOMPARE(ended.first().first().toBool(), true);
        transfers = tracker.transfers();
        QCOMPARE(transfers.size(), 2);
        QCOMPARE(transfers.value(u"Hospital"_s).upBytes, 0);
        QCOMPARE(transfers.value(u"Hospital"_s).runItems, 2);
        QCOMPARE(transfers.value(u"Hospital"_s).errors, 1);
        QCOMPARE(ProjectsModel::progressOf(transfers.value(u"Obra norte"_s)), 100.0);
        QCOMPARE(tracker.transferUnder(u"Obra norte"_s).runItems, 0); // the run is over

        tracker.addPending({}); // a new run forgets the old errors
        QVERIFY(tracker.transfers().isEmpty());
        tracker.finish(false); // stopped: it says so
        QCOMPARE(ended.last().first().toBool(), false);
        QCOMPARE(changed.count(), 7);
    }

    void testNameNotValidHereIsAWarningNotAnError()
    {
        // A folder of the CDE whose name Windows does not take is not synced, every run. The sync engine says so
        // (SyncResult: no error), and the row of its project, the banner, the «Pending» filter and the control panel
        // say the same: synced, except that one, with why. A true error stays an error.
        const auto badFolder = u"Obra norte/Prueba: qué agente"_s;
        const auto why = u"Los nombres de carpeta que contienen el carácter \":\" no son compatibles"_s;
        ProjectSyncTracker tracker;
#ifdef Q_OS_WIN
        {
            FakeFolder fakeFolder{FileInfo{}};
            fakeFolder.remoteModifier().mkdir(u"Obra norte"_s);
            fakeFolder.remoteModifier().insert(u"Obra norte/a.dwg"_s, 300);
            fakeFolder.remoteModifier().mkdir(badFolder);
            SyncResult result;
            connect(&fakeFolder.syncEngine(), &SyncEngine::aboutToPropagate, &tracker, &ProjectSyncTracker::addPending);
            connect(&fakeFolder.syncEngine(), &SyncEngine::itemCompleted, &tracker, [&tracker, &result](const SyncFileItemPtr &done) {
                tracker.complete(done);
                result.processCompletedItem(done);
            });
            connect(&fakeFolder.syncEngine(), &SyncEngine::finished, &tracker, &ProjectSyncTracker::finish);
            fakeFolder.syncOnce();
            QVERIFY(fakeFolder.currentLocalState().find(u"Obra norte/a.dwg"_s));
            QVERIFY(!fakeFolder.currentLocalState().find(badFolder));
            QCOMPARE(result.numErrorItems(), 0); // what made the panel say «Up to date»
            QCOMPARE(tracker.transfers().value(u"Obra norte"_s).errors, 0);
            QCOMPARE(tracker.transfers().value(u"Obra norte"_s).notSynced, 1);
            QCOMPARE(tracker.notSynced().keys(), QStringList{badFolder});
            QVERIFY(tracker.notSynced().value(badFolder).contains(u':'));
        }
#endif
        // The same from items: one not valid here, one clashing with another name, one that failed.
        auto fine = item(u"Obra norte/a.dwg"_s, SyncFileItem::Down, 300);
        auto invalid = item(badFolder, SyncFileItem::Down, 0, ItemTypeDirectory);
        invalid->_status = SyncFileItem::FileNameInvalid;
        invalid->_errorString = why;
        auto clash = item(u"Obra norte/A.dwg"_s, SyncFileItem::Down, 10);
        clash->_status = SyncFileItem::FileNameClash;
        clash->_errorString = u"Mismo nombre que otro"_s;
        auto failed = item(u"Planos/b.dwg"_s, SyncFileItem::Down, 50);
        failed->_status = SyncFileItem::NormalError;
        failed->_errorString = u"Sin conexión"_s;
        tracker.addPending({fine, invalid, clash, failed});
        for (const auto &done : {fine, invalid, clash, failed}) {
            tracker.complete(done);
        }
        tracker.finish(); // what was not synced stays until the next run, like the errors
        auto transfers = tracker.transfers();
        QCOMPARE(transfers.value(u"Obra norte"_s).notSynced, 2);
        QCOMPARE(transfers.value(u"Obra norte"_s).errors, 0);
        QCOMPARE(transfers.value(u"Planos"_s).notSynced, 0);
        QCOMPARE(transfers.value(u"Planos"_s).errors, 1);
        QCOMPARE(tracker.notSynced().size(), 2);
        QCOMPARE(tracker.notSynced().value(badFolder), why);

        ProjectsModel model;
        model.setProjects(sample()); // 1 «Obra norte» and 2 «Planos» in the folder
        model.setTransfers(transfers);
        QCOMPARE(model.state(1), ProjectsModel::State::NotAllSynced);
        QCOMPARE(model.indexOf(1, ProjectsModel::Synced).data().toString(), u"2 not synced"_s);
        QVERIFY(model.indexOf(1, ProjectsModel::Synced).data(Qt::ToolTipRole).toString().contains(u"Rename them in the CDE"_s));
        QCOMPARE(model.state(2), ProjectsModel::State::Error);
        QCOMPARE(model.indexOf(2, ProjectsModel::Synced).data().toString(), u"With errors"_s);
        // Paused or syncing says so first; once the run ends the warning comes back.
        model.setFolderState(ProjectsModel::FolderState::Paused);
        QCOMPARE(model.state(1), ProjectsModel::State::Paused);
        model.setFolderState(ProjectsModel::FolderState::Ok);
        model.setTransfers({{u"Obra norte"_s, {.downBytes = 10, .runBytes = 10, .itemsLeft = 1, .runItems = 1, .notSynced = 1}}});
        QCOMPARE(model.state(1), ProjectsModel::State::Syncing);
        model.setTransfers(transfers);
        ProjectsFilterModel filter;
        filter.setSourceModel(&model);
        filter.setFilter(ProjectsFilterModel::Filter::Pending);
        QCOMPARE(filter.matchingIds(), (QList<qint64>{1, 2}));

        // The control panel, with the folder up to date as the engine left it.
        FakeFolder fakeFolder{FileInfo{}};
        auto *folder = FolderMan::instance()->addFolder(&fakeFolder.accountState(), folderDefinition(fakeFolder.localPath()));
        QVERIFY(folder);
        FolderMan::instance()->setSyncEnabled(false);
        const auto removeFolder = qScopeGuard([folder] {
            FolderMan::instance()->removeFolder(folder);
            FolderMan::instance()->setSyncEnabled(true);
        });
        folder->setSyncState(SyncResult::Success);
        SyncControlPanel panel;
        const auto labelWith = [&panel](const QString &text) -> QLabel * {
            for (auto *label : panel.findChildren<QLabel *>()) {
                if (label->text().contains(text)) {
                    return label;
                }
            }
            return nullptr;
        };
        auto *state = labelWith(u"Up to date"_s);
        QVERIFY(state);
        QVERIFY(state->text().contains(MainWindowMetrics::colorOk.name()));
        panel.setNotSynced(tracker.notSynced());
        QVERIFY(state->text().contains(u"Up to date"_s));
        QVERIFY(state->text().contains(MainWindowMetrics::colorBarPaused.name())); // amber: a warning, not an error
        QVERIFY(!labelWith(u"With errors"_s));
        auto *line = labelWith(u"2 not synced because of the name"_s);
        QVERIFY(line);
        QVERIFY(line->toolTip().contains(badFolder));
        QVERIFY(line->toolTip().contains(why));
        QVERIFY(line->toolTip().contains(u"Obra norte/A.dwg"_s));

        // The next run forgets them: renamed in the CDE, the folder syncs.
        tracker.addPending({});
        QVERIFY(tracker.notSynced().isEmpty());
        panel.setNotSynced(tracker.notSynced());
        QVERIFY(state->text().contains(MainWindowMetrics::colorOk.name()));
        QVERIFY(!labelWith(u"not synced"_s));
        QVERIFY(line->toolTip().isEmpty());
    }

    void testProjectLeavingThisComputerShowsItsProgress()
    {
        // A project unchecked leaves this computer file by file, in the queue: the «Removing» banner goes through
        // percentages, and the «Activity» tab does not list it as deleted (it stays in the CDE).
        FakeFolder fakeFolder{FileInfo{}};
        fakeFolder.remoteModifier().mkdir(u"Obra norte"_s);
        fakeFolder.remoteModifier().mkdir(u"Obra norte/planos"_s);
        for (const auto &name : {u"Obra norte/a.dwg"_s, u"Obra norte/b.dwg"_s, u"Obra norte/planos/c.dwg"_s, u"Obra norte/planos/d.dwg"_s}) {
            fakeFolder.remoteModifier().insert(name, 100);
        }
        QVERIFY(fakeFolder.syncOnce());

        ProjectSyncTracker tracker;
        FileActivityModel activity;
        FileActivityTracker activityTracker(&activity);
        QList<double> seen;
        connect(&fakeFolder.syncEngine(), &SyncEngine::aboutToPropagate, &tracker, &ProjectSyncTracker::addPending);
        connect(&fakeFolder.syncEngine(), &SyncEngine::itemCompleted, &tracker, [&](const SyncFileItemPtr &done) {
            tracker.complete(done);
            activityTracker.itemCompleted(done);
            seen.append(ProjectsModel::progressOf(tracker.transfers().value(u"Obra norte"_s))); // what the row shows
        });
        fakeFolder.syncEngine().journal()->setSelectiveSyncList(SyncJournalDb::SelectiveSyncBlackList, {u"Obra norte/"_s});
        fakeFolder.syncEngine().journal()->schedulePathForRemoteDiscovery(QByteArrayLiteral("Obra norte/"));
        QVERIFY(fakeFolder.syncOnce());

        QVERIFY(!fakeFolder.currentLocalState().find(u"Obra norte"_s));
        // Four files and «planos», a step each; the project's own folder goes last, when all is already gone.
        QCOMPARE(seen, (QList<double>{20.0, 40.0, 60.0, 80.0, 100.0, 100.0}));
        QVERIFY(activity.activities().isEmpty());
    }

    void testTrackerCountsWhatItExplores()
    {
        ProjectSyncTracker tracker;
        QSignalSpy changed(&tracker, &ProjectSyncTracker::changed);
        auto folderItem = item(u"Obra norte/planos"_s, SyncFileItem::Down, 0, ItemTypeDirectory);
        auto file = item(u"Obra norte/planos/a.dwg"_s, SyncFileItem::Down, 300);
        auto atRoot = item(u"suelto.txt"_s, SyncFileItem::Up, 70);
        auto unchanged = item(u"Obra norte/b.dwg"_s, SyncFileItem::None, 10);

        tracker.discover(file); // not exploring: a run that has not started
        QVERIFY(tracker.transfers().isEmpty());

        tracker.start();
        QVERIFY(tracker.exploring());
        for (const auto &found : {folderItem, file, file, atRoot, unchanged, SyncFileItemPtr()}) {
            tracker.discover(found);
        }
        // Counted once each, only what the run will sync and only inside a project.
        QCOMPARE(tracker.transfers().value(u"Obra norte"_s).foundItems, 2);
        QCOMPARE(tracker.transfers().value(u"Obra norte"_s).runItems, 0);
        QCOMPARE(tracker.transferUnder(u"Obra norte/planos"_s).foundItems, 2);
        QCOMPARE(tracker.transferUnder(u"Obra norte/planos/a.dwg"_s).foundItems, 1);
        QCOMPARE(tracker.transferUnder(u"Obra"_s).foundItems, 0);
        // What is found is announced a moment later, once, not item by item.
        const auto before = changed.count();
        QTRY_COMPARE(changed.count(), before + 1);

        // It starts transferring: the run counts its items, nothing is «found» any more.
        tracker.addPending({folderItem, file});
        QVERIFY(!tracker.exploring());
        QCOMPARE(tracker.transfers().value(u"Obra norte"_s).foundItems, 0);
        QCOMPARE(tracker.transfers().value(u"Obra norte"_s).runItems, 2);
        QCOMPARE(tracker.transferUnder(u"Obra norte/planos"_s).foundItems, 0);

        // Stopped halfway: what it did not transfer is dropped, not shown as complete.
        tracker.complete(folderItem);
        tracker.finish(false);
        QVERIFY(tracker.transfers().isEmpty());

        tracker.start();
        tracker.discover(file);
        tracker.reset(); // another folder: nothing found any more
        QVERIFY(!tracker.exploring());
        QCOMPARE(tracker.transferUnder(u"Obra norte"_s).foundItems, 0);
    }

    void testSearchForChangesSaysWhatIsNotCheckedYet()
    {
        ProjectSyncTracker tracker;
        tracker.setCheckingShowDelay(std::chrono::milliseconds(50));
        const QStringList known{u"Obra norte"_s,
                                u"Obra norte/planos"_s,
                                u"Obra norte/planos/a.dwg"_s,
                                u"Obra norte/planos/b.dwg"_s,
                                u"Obra norte/c.dwg"_s,
                                u"suelto.txt"_s};
        const auto unchanged = [](const QString &file, ItemType type = ItemTypeFile) {
            auto result = item(file, SyncFileItem::None, 10, type);
            result->_instruction = CSYNC_INSTRUCTION_NONE;
            return result;
        };
        QVERIFY(!tracker.checkingProgress(QString(), true)); // no search
        tracker.finish(); // not the first search of the session: that one is shown at once

        tracker.startWith(known);
        QVERIFY(!tracker.checkingProgress(u"Obra norte"_s, true)); // it has not lasted long enough to be shown
        QTRY_VERIFY(tracker.checkingProgress(QString(), true).has_value());
        QCOMPARE(*tracker.checkingProgress(u"Obra norte"_s, true), 0.0);
        QCOMPARE(*tracker.checkingProgress(u"Obra norte/c.dwg"_s, false), -1.0); // a file: no percentage
        QCOMPARE(*tracker.checkingProgress(u"Obra sur"_s, true), -1.0); // nothing noted there

        // What did not change is checked too, once; a folder only after what it holds.
        QList<double> whole;
        const auto check = [&tracker, &whole](const SyncFileItemPtr &found) {
            tracker.discover(found);
            whole.append(*tracker.checkingProgress(QString(), true));
        };
        check(unchanged(u"Obra norte/planos/a.dwg"_s));
        check(unchanged(u"Obra norte/planos/a.dwg"_s));
        QVERIFY(!tracker.checkingProgress(u"Obra norte/planos/a.dwg"_s, false));
        QCOMPARE(*tracker.checkingProgress(u"Obra norte/planos"_s, true), 50.0);
        QCOMPARE(*tracker.checkingProgress(u"Obra norte"_s, true), 25.0);
        check(unchanged(u"Obra norte/planos/b.dwg"_s));
        // All it holds is checked, the folder itself is not: it does not read 100 % yet.
        QCOMPARE(*tracker.checkingProgress(u"Obra norte/planos"_s, true), MainWindowMetrics::checkingPercentCap);
        check(unchanged(u"Obra norte/planos"_s, ItemTypeDirectory));
        QVERIFY(!tracker.checkingProgress(u"Obra norte/planos"_s, true));
        // A new item, not noted by the last sync: more than was expected, still below 100 %.
        check(item(u"Obra norte/nuevo.dwg"_s, SyncFileItem::Down, 30));
        check(unchanged(u"Obra norte/c.dwg"_s));
        QCOMPARE(*tracker.checkingProgress(u"Obra norte"_s, true), MainWindowMetrics::checkingPercentCap);
        QCOMPARE(*tracker.checkingProgress(QString(), true), 500.0 / 6.0); // 5 checked of the 6 noted
        // It never goes back.
        QVERIFY(std::is_sorted(whole.cbegin(), whole.cend()));
        QCOMPARE(tracker.transfers().value(u"Obra norte"_s).foundItems, 1); // what it will sync is still counted

        // The search ends: nothing is being checked any more, whatever was not reached.
        tracker.addPending({});
        QVERIFY(!tracker.checkingProgress(QString(), true));
        QVERIFY(!tracker.checkingProgress(u"suelto.txt"_s, false));

        // Stopped or another folder: the same.
        tracker.startWith(known);
        QTRY_VERIFY(tracker.checkingProgress(QString(), true).has_value());
        tracker.finish(false);
        QVERIFY(!tracker.checkingProgress(u"Obra norte"_s, true));
        tracker.startWith(known);
        QTRY_VERIFY(tracker.checkingProgress(QString(), true).has_value());
        tracker.reset();
        QVERIFY(!tracker.checkingProgress(u"Obra norte"_s, true));
    }

    void testShortSearchForChangesShowsNothing()
    {
        ProjectSyncTracker tracker;
        tracker.finish(); // not the first search of the session
        QSignalSpy changed(&tracker, &ProjectSyncTracker::changed);
        tracker.startWith({u"Obra norte"_s, u"Obra norte/a.dwg"_s});
        auto found = item(u"Obra norte/a.dwg"_s, SyncFileItem::None, 10);
        found->_instruction = CSYNC_INSTRUCTION_NONE;
        tracker.discover(found);
        tracker.addPending({});
        const auto announced = changed.count();
        QTest::qWait(int(MainWindowMetrics::checkingShowDelay.count()) + 200);
        QCOMPARE(changed.count(), announced); // the rows do not turn grey for an instant
        QVERIFY(!tracker.checkingProgress(QString(), true));
        QVERIFY(!tracker.checkingProgress(u"Obra norte"_s, true));
    }

    void testSearchForChangesChecksEverythingTheLastSyncNoted()
    {
        // What the percentage stands on: the search announces every item the last sync noted, changed or not.
        FakeFolder fakeFolder{FileInfo{}};
        fakeFolder.remoteModifier().mkdir(u"Obra norte"_s);
        fakeFolder.remoteModifier().mkdir(u"Obra norte/planos"_s);
        for (const auto &name : {u"Obra norte/a.dwg"_s, u"Obra norte/b.dwg"_s, u"Obra norte/planos/c.dwg"_s, u"suelto.txt"_s}) {
            fakeFolder.remoteModifier().insert(name, 100);
        }
        QVERIFY(fakeFolder.syncOnce());
        fakeFolder.remoteModifier().appendByte(u"Obra norte/a.dwg"_s);
        fakeFolder.localModifier().insert(u"Obra norte/planos/nuevo.dwg"_s, 50);

        QStringList known;
        QVERIFY(fakeFolder.syncJournal().getFilesBelowPath({}, [&known](const SyncJournalFileRecord &record) {
            known.append(record.path());
        }));
        QCOMPARE(known.size(), 6);
        ProjectSyncTracker tracker;
        std::optional<double> whenItStarts;
        std::optional<double> beforeTransferring;
        QStringList notChecked;
        // Connected before the tracker, so it sees the search as the end of it left it, before the transfers.
        connect(&fakeFolder.syncEngine(), &SyncEngine::itemDiscovered, &tracker, [&tracker, &whenItStarts](const SyncFileItemPtr &) {
            if (!whenItStarts) {
                whenItStarts = tracker.checkingProgress(QString(), true);
            }
        });
        connect(&fakeFolder.syncEngine(), &SyncEngine::aboutToPropagate, &tracker, [&](const SyncFileItemVector &) {
            beforeTransferring = tracker.checkingProgress(QString(), true);
            for (const auto &path : std::as_const(known)) {
                if (tracker.checkingProgress(path, false)) {
                    notChecked.append(path);
                }
            }
        });
        tracker.follow(&fakeFolder.syncEngine(), &fakeFolder.syncJournal());
        // Followed and not searched yet in this session: nothing is known to be up to date, with no percentage.
        QCOMPARE(tracker.checkingProgress(QString(), true), std::optional<double>(-1.0));
        QCOMPARE(tracker.checkingProgress(u"Obra norte"_s, true), std::optional<double>(-1.0));
        QCOMPARE(tracker.checkingProgress(u"suelto.txt"_s, false), std::optional<double>(-1.0));
        // The first search of the session is shown at once, whatever checkingShowDelay.
        QVERIFY(fakeFolder.syncOnce());

        // The search was already under way, with what the journal noted, when it checked the first item.
        QVERIFY(whenItStarts.has_value());
        QCOMPARE(*whenItStarts, 0.0);

        QCOMPARE(notChecked, QStringList());
        QVERIFY(beforeTransferring.has_value());
        QCOMPARE(*beforeTransferring, MainWindowMetrics::checkingPercentCap); // all of it, and still not 100 %
        QVERIFY(!tracker.checkingProgress(QString(), true));
        QCOMPARE(fakeFolder.currentLocalState(), fakeFolder.currentRemoteState());

        // The next search waits checkingShowDelay before showing anything: a short one shows nothing.
        std::optional<double> nextSearch{0.0};
        connect(&fakeFolder.syncEngine(), &SyncEngine::aboutToPropagate, &tracker, [&tracker, &nextSearch](const SyncFileItemVector &) {
            nextSearch = tracker.checkingProgress(QString(), true);
        });
        fakeFolder.remoteModifier().appendByte(u"Obra norte/b.dwg"_s);
        QVERIFY(fakeFolder.syncOnce());
        QVERIFY(!nextSearch.has_value());

        // Another folder: before its first search, nothing of it is known again; no folder, nothing at all.
        tracker.follow(&fakeFolder.syncEngine(), &fakeFolder.syncJournal());
        QCOMPARE(tracker.checkingProgress(QString(), true), std::optional<double>(-1.0));
        tracker.follow(nullptr, nullptr);
        QVERIFY(!tracker.checkingProgress(QString(), true));
    }

    void testProjectBeingCheckedSaysSo()
    {
        ProjectsModel model;
        model.setProjects(sample());
        std::optional<double> checking;
        model.setCheckingOf([&checking](const QString &) {
            return checking;
        });
        const auto synced = [&model](qint64 id, int role = Qt::DisplayRole) {
            return model.indexOf(id, ProjectsModel::Synced).data(role);
        };
        QCOMPARE(model.state(1), ProjectsModel::State::Ok);

        checking = 45.25;
        model.setTransfers({}, true);
        QCOMPARE(model.state(1), ProjectsModel::State::Checking);
        QCOMPARE(model.progress(1), 45.25);
        QCOMPARE(synced(1).toString(), u"Checking 45,2 %"_s);
        QCOMPARE(synced(1, ProjectsModel::StateRole).value<ProjectsModel::State>(), ProjectsModel::State::Checking);
        QVERIFY(!synced(1, ProjectsModel::BusyRole).toBool());
        QVERIFY(model.hasWork());
        QCOMPARE(model.state(4), ProjectsModel::State::NotSynced); // not in the folder: nothing to check
        // Changes found inside while it is still being checked: it is still being checked.
        model.setTransfers({{u"Obra norte"_s, {.foundItems = 2}}}, true);
        QCOMPARE(model.state(1), ProjectsModel::State::Checking);
        // Nothing noted there: no percentage, the banner moves.
        checking = -1.0;
        model.setTransfers({}, true);
        QCOMPARE(synced(1).toString(), u"Checking…"_s);
        QCOMPARE(model.progress(1), 0.0);
        QVERIFY(synced(1, ProjectsModel::BusyRole).toBool());
        // Errors and a pause say so first.
        model.setTransfers({{u"Obra norte"_s, {.errors = 1}}}, true);
        QCOMPARE(model.state(1), ProjectsModel::State::Error);
        model.setFolderState(ProjectsModel::FolderState::Paused);
        model.setTransfers({}, true);
        QCOMPARE(model.state(1), ProjectsModel::State::Paused);
        model.setFolderState(ProjectsModel::FolderState::Syncing);

        // Checked: what the search found, or up to date.
        checking.reset();
        model.setTransfers({{u"Obra norte"_s, {.foundItems = 2}}}, true);
        QCOMPARE(model.state(1), ProjectsModel::State::Syncing);
        model.setTransfers({}, false);
        QCOMPARE(model.state(1), ProjectsModel::State::Ok);
        QCOMPARE(synced(1).toString(), u"Synced 100 %"_s);
    }

    void testControlPanelBarFollowsTheSearchForChanges()
    {
        FakeFolder fakeFolder{FileInfo{}};
        auto *folder = FolderMan::instance()->addFolder(&fakeFolder.accountState(), folderDefinition(fakeFolder.localPath()));
        QVERIFY(folder);
        FolderMan::instance()->setSyncEnabled(false);
        const auto removeFolder = qScopeGuard([folder] {
            FolderMan::instance()->removeFolder(folder);
            FolderMan::instance()->setSyncEnabled(true);
        });
        folder->setSyncState(SyncResult::SyncPrepare);
        SyncControlPanel panel;
        const auto *bar = panel.progressBar();
        QVERIFY(bar->isHidden()); // searching, but not long enough to be shown

        panel.setChecking(45.6);
        QVERIFY(!bar->isHidden());
        QCOMPARE(bar->maximum(), 100);
        QCOMPARE(bar->value(), 45);
        // Nothing noted to compare with: it moves without a percentage.
        panel.setChecking(-1.0);
        QVERIFY(!bar->isHidden());
        QCOMPARE(bar->maximum(), 0);
        // Paused: no bar.
        folder->setSyncPaused(true);
        panel.refresh();
        QVERIFY(bar->isHidden());
        folder->setSyncPaused(false);
        panel.setChecking(70.0);
        QVERIFY(!bar->isHidden());
        QCOMPARE(bar->maximum(), 100);
        QCOMPARE(bar->value(), 70);
        // The search ended.
        panel.setChecking(std::nullopt);
        QVERIFY(bar->isHidden());
    }

    void testWindowOpenedAfterTheFirstSyncIsNotStillChecking()
    {
        FakeFolder fakeFolder{FileInfo{}};
        auto *folder = FolderMan::instance()->addFolder(&fakeFolder.accountState(), folderDefinition(fakeFolder.localPath()));
        QVERIFY(folder);
        FolderMan::instance()->setSyncEnabled(false);
        const auto removeFolder = qScopeGuard([folder] {
            FolderMan::instance()->removeFolder(folder);
            FolderMan::instance()->setSyncEnabled(true);
        });
        const auto checkingAt = [folder](SyncResult::Status status) {
            folder->setSyncState(status);
            ProjectSyncTracker tracker; // a window opened now
            tracker.setFolder(folder);
            return tracker.checkingProgress(u"Obra norte"_s, true);
        };
        // Before the first sync of the session, or while it runs: checking.
        QCOMPARE(checkingAt(SyncResult::NotYetStarted), std::optional<double>(-1.0));
        QCOMPARE(checkingAt(SyncResult::SyncPrepare), std::optional<double>(-1.0));
        // That sync already over, well or not: what it left, not «Checking» until the next one.
        for (const auto status : {SyncResult::Success, SyncResult::Problem, SyncResult::Error, SyncResult::SetupError}) {
            QCOMPARE(checkingAt(status), std::nullopt);
        }
        // Paused: no search is coming.
        folder->setSyncPaused(true);
        QCOMPARE(checkingAt(SyncResult::NotYetStarted), std::nullopt);
        folder->setSyncPaused(false);
    }

    void testFoldersInsideAProjectAreYellow()
    {
        // The icons are drawn from the resources of the program, not loaded here: the colour they are drawn in.
        QCOMPARE(ProjectFilesModel::folderColor(), MainWindowMetrics::colorSubfolder);
        QCOMPARE(MainWindowMetrics::colorSubfolder, QColor(0xe0, 0xa8, 0x30)); // yellow
        for (const auto state : {ProjectsModel::State::Ok, ProjectsModel::State::Checking, ProjectsModel::State::Syncing}) {
            QVERIFY(ProjectsModel::folderColor(state) != ProjectFilesModel::folderColor()); // the projects stay blue
        }
    }

    void testColumnWidthsCanBeChangedAndAreKept()
    {
        const auto key = u"testColumns"_s;
        const auto forget = qScopeGuard([&key] {
            ConfigFile::settingsWithGroup(u"MainWindowColumns"_s)->remove(key);
        });
        ConfigFile::settingsWithGroup(u"MainWindowColumns"_s)->remove(key);
        QStandardItemModel model(1, 4);
        const auto makeView = [&model, &key](QTreeView &view) {
            view.setModel(&model);
            view.resize(600, 200);
            MainWindowUtils::keepColumnWidths(view.header(), 1, 210, key);
        };
        {
            QTreeView view;
            makeView(view);
            auto *header = view.header();
            for (auto column = 0; column < header->count(); ++column) {
                QCOMPARE(header->sectionResizeMode(column), QHeaderView::Interactive); // the name too
            }
            QVERIFY(header->stretchLastSection());
            QCOMPARE(header->sectionSize(1), 210);
            header->resizeSection(0, 70);
            header->resizeSection(1, 333);
            QTRY_VERIFY(ConfigFile::settingsWithGroup(u"MainWindowColumns"_s)->contains(key)); // once the dragging stops
        }
        {
            QTreeView view; // the next time
            makeView(view);
            QCOMPARE(view.header()->sectionSize(0), 70);
            QCOMPARE(view.header()->sectionSize(1), 333);
        }
        // Widths kept for other columns, or too narrow to be seen, are left aside.
        ConfigFile::settingsWithGroup(u"MainWindowColumns"_s)->setValue(key, QVariantList{50, 60});
        {
            QTreeView view;
            makeView(view);
            QCOMPARE(view.header()->sectionSize(1), 210);
        }
        ConfigFile::settingsWithGroup(u"MainWindowColumns"_s)->setValue(key, QVariantList{0, 300, 40, 40});
        {
            QTreeView view;
            makeView(view);
            QVERIFY(view.header()->sectionSize(0) > 0);
            QCOMPARE(view.header()->sectionSize(1), 300);
        }
    }

    void testFilesShowTheirVersionInTheCde()
    {
        // As the gateway gives it, in its own property; the column shows it as the CDE names it.
        QCOMPARE(ProjectFilesModel::entryFromDav(u"a.dwg"_s, {{u"version"_s, u"3"_s}}).version, u"3"_s);
        QCOMPARE(ProjectFilesModel::entryFromDav(u"a.dwg"_s, {{u"version"_s, u" 12 "_s}}).version, u"12"_s);
        QVERIFY(ProjectFilesModel::entryFromDav(u"b.dwg"_s, {}).version.isEmpty()); // an older gateway: nothing
        QVERIFY(ProjectFilesModel::entryFromDav(u"Planos"_s, {{u"resourcetype"_s, u"<d:collection/>"_s}, {u"version"_s, u"2"_s}})
                    .version.isEmpty()); // folders have none
        QCOMPARE(ProjectFilesModel::versionText(u"3"_s), u"V3"_s);
        QVERIFY(ProjectFilesModel::versionText(QString()).isEmpty());

        ProjectFilesModel model;
        model.setRoot(u"Obra"_s);
        model.setEntries(u"Obra"_s,
                         {{.name = u"Planos"_s, .isFolder = true}, {.name = u"a.dwg"_s, .bytes = 10, .version = u"3"_s}, {.name = u"b.dwg"_s, .bytes = 10}});
        QCOMPARE(model.headerData(ProjectFilesModel::Version, Qt::Horizontal).toString(), u"Version"_s);
        const auto version = [&model](const QString &name) {
            const auto found = model.match(model.index(0, ProjectFilesModel::Name), Qt::DisplayRole, name, 1, Qt::MatchExactly);
            return found.isEmpty() ? u"?"_s : found.first().siblingAtColumn(ProjectFilesModel::Version).data().toString();
        };
        QCOMPARE(version(u"a.dwg"_s), u"V3"_s);
        QCOMPARE(version(u"b.dwg"_s), QString());
        QCOMPARE(version(u"Planos"_s), QString());
    }

    void testProjectFilesListTheVersionsAndShowOpensTheFile()
    {
        FakeFolder fakeFolder{FileInfo{}};
        fakeFolder.remoteModifier().mkdir(u"Obra norte"_s);
        fakeFolder.remoteModifier().mkdir(u"Obra norte/Planos"_s);
        fakeFolder.remoteModifier().insert(u"Obra norte/a.dwg"_s, 100);
        QVERIFY(fakeFolder.syncOnce());
        // The CDE lists the project's folder with each file's version; c.dwg is in the CDE only, not on this computer.
        QByteArray askedBody;
        auto versionOfA = u"3"_s;
        auto afterChanges = false; // the CDE after a run that added, deleted and moved
        auto listings = 0;
        fakeFolder.setServerOverride([&](QNetworkAccessManager::Operation op, const QNetworkRequest &request, QIODevice *body) -> QNetworkReply * {
            const auto path = request.url().path();
            if (!path.endsWith(u"/Obra norte"_s) && !path.endsWith(u"/Obra norte/"_s)) {
                return nullptr;
            }
            ++listings;
            askedBody = body ? body->peek(body->size()) : QByteArray();
            const auto folder = QString(path.endsWith(u'/') ? path : QString(path + u'/'));
            const auto entry = [&folder](const QString &name, const QString &props) {
                return u"<d:response><d:href>%1</d:href><d:propstat><d:prop>%2</d:prop><d:status>HTTP/1.1 200 OK</d:status></d:propstat></d:response>"_s.arg(
                    QString::fromUtf8(QUrl::toPercentEncoding(QString(folder + name), "/")),
                    props);
            };
            const auto file = u"<d:resourcetype/><d:getcontentlength>100</d:getcontentlength>"_s;
            const auto collection = u"<d:resourcetype><d:collection/></d:resourcetype>"_s;
            const auto xml = u"<?xml version=\"1.0\"?><d:multistatus xmlns:d=\"DAV:\" xmlns:cm=\"http://cmeducativa.es/ns\">"_s + entry(QString(), collection)
                + (afterChanges ? entry(u"Actas/"_s, collection) : QString()) + entry(u"Planos/"_s, collection)
                + (afterChanges ? entry(u"b.dwg"_s, QString(file + u"<cm:version>1</cm:version>"_s))
                                : QString(entry(u"a.dwg"_s, QString(file + u"<cm:version>%1</cm:version>"_s.arg(versionOfA)))
                                          + entry(u"c.dwg"_s, QString(file + u"<cm:version>1</cm:version>"_s))))
                + u"</d:multistatus>"_s;
            return new FakePropfindReply(xml.toUtf8(), op, request, fakeFolder.account().data());
        });

        auto definition = folderDefinition(fakeFolder.localPath());
        definition.targetPath = u"/"_s; // the account's files, where the project's folder is
        auto *folder = FolderMan::instance()->addFolder(&fakeFolder.accountState(), definition);
        QVERIFY(folder);
        FolderMan::instance()->setSyncEnabled(false);
        const auto removeFolder = qScopeGuard([folder] {
            FolderMan::instance()->removeFolder(folder);
            FolderMan::instance()->setSyncEnabled(true);
        });
        ProjectsModel projects;
        projects.setProjects(sample()); // 1 «Obra norte», in the folder
        ProjectSyncTracker tracker;
        FileActivityModel activity;
        ProjectFilesTab tab(&projects, &tracker, &activity);
        QStringList shown;
        tab.setFileManagerOpener([&shown](const QString &path) {
            shown.append(path);
        });
        tab.setFolder(folder);
        tab.showProject(1);
        QTreeView *view = nullptr;
        for (auto *candidate : tab.findChildren<QTreeView *>()) {
            if (qobject_cast<ProjectFilesModel *>(candidate->model())) {
                view = candidate;
            }
        }
        QVERIFY(view);
        auto *panel = tab.findChild<FileDetailPanel *>();
        QVERIFY(panel);
        QTRY_COMPARE(view->model()->rowCount(), 3);
        QVERIFY(askedBody.contains("xmlns=\"http://cmeducativa.es/ns\""));
        QVERIFY(askedBody.contains("<version "));
        const auto select = [view](const QString &name) {
            const auto found = view->model()->match(view->model()->index(0, ProjectFilesModel::Name), Qt::DisplayRole, name, 1, Qt::MatchExactly);
            QVERIFY(!found.isEmpty());
            view->setCurrentIndex(found.first());
        };
        const auto versionOf = [view](const QString &name) {
            const auto found = view->model()->match(view->model()->index(0, ProjectFilesModel::Name), Qt::DisplayRole, name, 1, Qt::MatchExactly);
            return found.isEmpty() ? u"?"_s : found.first().siblingAtColumn(ProjectFilesModel::Version).data().toString();
        };
        QCOMPARE(versionOf(u"a.dwg"_s), u"V3"_s);
        QCOMPARE(versionOf(u"c.dwg"_s), u"V1"_s);
        QCOMPARE(versionOf(u"Planos"_s), QString());

        // «Show»: the file itself in its folder of this computer.
        const auto root = QDir(fakeFolder.localPath()).absolutePath();
        select(u"a.dwg"_s);
        QVERIFY(panel->canShow());
        panel->clickShow();
        QCOMPARE(shown, QStringList{QString(root + u"/Obra norte/a.dwg"_s)});
        QVERIFY(QFileInfo::exists(shown.last()));
        // A folder, itself.
        select(u"Planos"_s);
        panel->clickShow();
        QCOMPARE(shown.last(), QString(root + u"/Obra norte/Planos"_s));
        // A file not on this computer yet: its nearest folder that is.
        select(u"c.dwg"_s);
        panel->clickShow();
        QCOMPARE(shown.last(), QString(root + u"/Obra norte"_s));
        QCOMPARE(shown.size(), 3);

        // A sync run brings a new version of a.dwg: the folder is asked for again and the row is brought up to date.
        const auto listed = listings;
        versionOfA = u"4"_s;
        // The run is only announced here: the folder itself, which would wrap up a real one, stays out of it.
        QObject::disconnect(&folder->syncEngine(), nullptr, folder, nullptr);
        const auto completed = [folder](const QString &file) {
            auto item = SyncFileItemPtr::create();
            item->_file = file;
            item->_type = ItemTypeFile;
            Q_EMIT folder->syncEngine().itemCompleted(item, ErrorCategory::NoError);
        };
        completed(u"Obra norte/a.dwg"_s);
        completed(u"Otra obra/x.dwg"_s); // another project
        Q_EMIT folder->syncEngine().finished(true);
        QTRY_COMPARE(versionOf(u"a.dwg"_s), u"V4"_s);
        QCOMPARE(listings, listed + 1);
        QCOMPARE(view->model()->rowCount(), 3); // the same rows
        // A run that brought nothing to this project asks for nothing.
        Q_EMIT folder->syncEngine().finished(true);
        QTest::qWait(100);
        QCOMPARE(listings, listed + 1);

        // A run that adds the folder Actas and the file b.dwg, deletes c.dwg (selected) and moves a.dwg to another
        // project: the folder a.dwg left is asked for again and the rows are what the CDE lists now, in order.
        afterChanges = true;
        auto moved = SyncFileItemPtr::create();
        moved->_file = u"Obra norte/a.dwg"_s;
        moved->_renameTarget = u"Otra obra/a.dwg"_s;
        moved->_type = ItemTypeFile;
        Q_EMIT folder->syncEngine().itemCompleted(moved, ErrorCategory::NoError);
        Q_EMIT folder->syncEngine().finished(true);
        const auto names = [view] {
            QStringList result;
            for (auto row = 0; row < view->model()->rowCount(); ++row) {
                result.append(QString(view->model()->index(row, ProjectFilesModel::Number).data().toString() + u' '
                                      + view->model()->index(row, ProjectFilesModel::Name).data().toString()));
            }
            return result;
        };
        QTRY_COMPARE(names(), (QStringList{u"1 Actas"_s, u"2 Planos"_s, u"3 b.dwg"_s}));
        QCOMPARE(listings, listed + 2);
        QCOMPARE(tab.itemCount(), 3);
        QCOMPARE(versionOf(u"b.dwg"_s), u"V1"_s);
    }

    void testProjectFilesShowWhatIsBeingChecked()
    {
        using State = ProjectFilesModel::State;
        QHash<QString, ProjectFilesModel::Status> states;
        ProjectFilesModel model;
        model.setStateProvider([&states](const QString &path, bool) {
            return states.value(path);
        });
        model.setRoot(u"Obra"_s);
        model.fetchMore({});
        states.insert(u"Obra/Planos"_s, {.state = State::Checking, .progress = 60.0});
        states.insert(u"Obra/a.dwg"_s, {.state = State::Checking});
        states.insert(u"Obra/b.dwg"_s, {.state = State::Synced});
        model.setEntries(u"Obra"_s, {entry(u"Planos"_s, true), entry(u"a.dwg"_s), entry(u"b.dwg"_s)});
        const auto synced = [&model](int row, int role = Qt::DisplayRole) {
            return model.index(row, ProjectFilesModel::Synced).data(role);
        };
        QCOMPARE(synced(0).toString(), u"Checking 60,0 %"_s);
        QCOMPARE(synced(0, ProjectsModel::StateRole).value<ProjectsModel::State>(), ProjectsModel::State::Checking);
        QCOMPARE(synced(0, ProjectsModel::ProgressRole).toDouble(), 60.0);
        QCOMPARE(synced(1).toString(), u"Checking…"_s); // a file: no percentage
        QCOMPARE(synced(1, ProjectsModel::ProgressRole).toDouble(), 0.0);
        QCOMPARE(synced(1, Qt::ToolTipRole).toString(), u"Checking for changes since the last sync"_s);
        QCOMPARE(synced(2).toString(), u"Synced"_s);
        QVERIFY(!model.index(0, ProjectFilesModel::Name).data(Qt::DecorationRole).value<QIcon>().isNull());

        // The search reaches it.
        states.insert(u"Obra/a.dwg"_s, {.state = State::Synced});
        model.refreshStates();
        QCOMPARE(synced(1).toString(), u"Synced"_s);
    }

    void testBarLayoutIsProportional()
    {
        const auto rects = SegmentedBar::layout({{30, Qt::red, {}}, {70, Qt::blue, {}}}, 200, 200, 4);
        QCOMPARE(rects.size(), 2);
        QCOMPARE(rects.at(0).x(), 0.0);
        QCOMPARE(rects.at(0).width(), 30.0);
        QCOMPARE(rects.at(1).x(), 30.0 + MainWindowMetrics::barGap);
        QCOMPARE(rects.at(1).width(), 70.0);
        QCOMPARE(rects.at(1).height(), 4.0);
    }

    void testBarLayoutKeepsTinySegmentsVisibleAndEmptyOnesFlat()
    {
        const auto rects = SegmentedBar::layout({{0.001, Qt::red, {}}, {0, Qt::blue, {}}}, 100, 100, 4);
        QCOMPARE(rects.at(0).width(), double(MainWindowMetrics::barGap));
        QCOMPARE(rects.at(1).width(), 0.0);
    }

    void testBarLayoutWithoutTotalAndOverflow()
    {
        for (const auto &rect : SegmentedBar::layout({{10, Qt::red, {}}}, 0, 100, 4)) {
            QCOMPARE(rect.width(), 0.0);
        }
        const auto rects = SegmentedBar::layout({{90, Qt::red, {}}, {90, Qt::blue, {}}}, 100, 100, 4);
        QVERIFY(rects.at(1).right() <= 100.0);
    }

    void testProjectOfTakesTheFirstFolder()
    {
        QCOMPARE(MainWindowUtils::projectFolderOf(u"Obra norte/planos/a.dwg"_s), u"Obra norte"_s);
        QCOMPARE(MainWindowUtils::projectFolderOf(u"/Obra norte/a.dwg"_s), u"Obra norte"_s);
        QCOMPARE(MainWindowUtils::projectFolderOf(u"suelto.txt"_s), QString());
        QCOMPARE(MainWindowUtils::projectFolderOf(QString()), QString());
    }

    void testActivityComesOnlyFromFileTransfers()
    {
        using Action = FileActivity::Action;
        using Status = FileActivity::Status;
        const auto from = [](const SyncFileItemPtr &i) {
            return FileActivity::fromSyncItem(*i);
        };

        auto upload = item(u"Obra norte/a.dwg"_s, SyncFileItem::Up, 500);
        QCOMPARE(from(upload)->action, Action::Upload);
        QCOMPARE(from(upload)->status, Status::Done);
        QCOMPARE(from(upload)->bytes, 500);
        upload->_instruction = CSYNC_INSTRUCTION_SYNC;
        QCOMPARE(from(upload)->action, Action::Change);

        auto download = item(u"Obra norte/b.pdf"_s, SyncFileItem::Down, 700);
        QCOMPARE(from(download)->action, Action::Download);
        download->_instruction = CSYNC_INSTRUCTION_REMOVE;
        QCOMPARE(from(download)->action, Action::Delete);

        auto renamed = item(u"Obra norte/viejo.txt"_s, SyncFileItem::Up, 1);
        renamed->_instruction = CSYNC_INSTRUCTION_RENAME;
        renamed->_renameTarget = u"Obra norte/nuevo.txt"_s;
        QCOMPARE(from(renamed)->path, u"Obra norte/nuevo.txt"_s);

        auto failed = item(u"Obra norte/c.ifc"_s, SyncFileItem::Down, 9);
        failed->_status = SyncFileItem::NormalError;
        failed->_errorString = u"Sin conexión"_s;
        QCOMPARE(from(failed)->status, Status::Error);
        QCOMPARE(from(failed)->message, u"Sin conexión"_s);
        failed->_status = SyncFileItem::Conflict;
        QCOMPARE(from(failed)->status, Status::Conflict);

        // Not file activity: folders, placeholders just listed, ignored files and metadata only.
        QVERIFY(!from(item(u"Obra norte/sub"_s, SyncFileItem::Down, 0, ItemTypeDirectory)));
        QVERIFY(!from(item(u"Obra norte/d.dwg"_s, SyncFileItem::Down, 10, ItemTypeVirtualFile)));
        auto ignored = item(u"Obra norte/~lock"_s, SyncFileItem::Up, 1);
        ignored->_status = SyncFileItem::FileIgnored;
        QVERIFY(!from(ignored));
        auto metadata = item(u"Obra norte/e.dwg"_s, SyncFileItem::Down, 1);
        metadata->_instruction = CSYNC_INSTRUCTION_UPDATE_METADATA;
        QVERIFY(!from(metadata));
    }

    void testActivityJsonRoundTrip()
    {
        FileActivity activity;
        activity.path = u"Obra norte/Planos/a.dwg"_s;
        activity.action = FileActivity::Action::Download;
        activity.status = FileActivity::Status::Error;
        activity.bytes = 1234;
        activity.time = QDateTime(QDate(2026, 12, 13), QTime(10, 20, 30));
        activity.message = u"Sin conexión"_s;
        QCOMPARE(FileActivity::fromJson(activity.toJson()), activity);

        auto noPath = activity.toJson();
        noPath.remove(u"path"_s);
        QVERIFY(!FileActivity::fromJson(noPath));
        auto badAction = activity.toJson();
        badAction.insert(u"action"_s, u"teleport"_s);
        QVERIFY(!FileActivity::fromJson(badAction));
        auto badTime = activity.toJson();
        badTime.insert(u"time"_s, u"ayer"_s);
        QVERIFY(!FileActivity::fromJson(badTime));
    }

    void testActivityKeepsOneRowPerFileAndALimit()
    {
        FileActivityModel model;
        QSignalSpy changed(&model, &FileActivityModel::activitiesChanged);
        const auto start = QDateTime(QDate(2026, 12, 1), QTime(8, 0));
        const auto activity = [&](const QString &path, int minutes, FileActivity::Status status = FileActivity::Status::Done) {
            FileActivity a;
            a.path = path;
            a.status = status;
            a.time = start.addSecs(60LL * minutes);
            return a;
        };

        model.record(activity(u"Obra norte/a.dwg"_s, 0, FileActivity::Status::InProgress));
        model.record(activity(u"Obra norte/a.dwg"_s, 1)); // the same file: its row changes
        model.record(activity(u"Obra norte/b.dwg"_s, 2));
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(model.activities().first().status, FileActivity::Status::Done);
        QCOMPARE(changed.count(), 3);
        model.record(activity(QString(), 3)); // no path: nothing
        QCOMPARE(model.rowCount(), 2);

        // In progress rows go when the run ends, and are not kept between sessions.
        model.record(activity(u"Obra norte/c.dwg"_s, 4, FileActivity::Status::InProgress));
        QCOMPARE(model.toJson().size(), 2);
        model.dropUnfinished();
        QCOMPARE(model.rowCount(), 2);

        // Above the limit the oldest makes room.
        for (auto i = 0; i < MainWindowMetrics::fileActivityLimit; ++i) {
            model.record(activity(u"Obra norte/n%1.dwg"_s.arg(i), 10 + i));
        }
        QCOMPARE(model.rowCount(), MainWindowMetrics::fileActivityLimit);
        const auto paths = [&model] {
            QStringList list;
            for (const auto &a : model.activities()) {
                list.append(a.path);
            }
            return list;
        }();
        QVERIFY(!paths.contains(u"Obra norte/a.dwg"_s));
        QVERIFY(!paths.contains(u"Obra norte/b.dwg"_s));
        QVERIFY(paths.contains(u"Obra norte/n0.dwg"_s));

        // What is read back skips broken rows and repeated files.
        auto kept = model.toJson();
        kept.append(QJsonObject{{u"path"_s, u"x"_s}});
        FileActivityModel other;
        other.setJson(kept);
        QCOMPARE(other.rowCount(), MainWindowMetrics::fileActivityLimit);
    }

    void testActivityProjectColumnUsesTheList()
    {
        ProjectsModel projects;
        projects.setProjects(sample());
        FileActivityModel model;
        model.setProjects(&projects);
        FileActivity a;
        a.time = QDateTime::currentDateTime();
        for (const auto &path : {u"Planos/E-01.dwg"_s, u"Otra carpeta/x.pdf"_s, u"suelto.txt"_s}) {
            a.path = path;
            model.record(a);
        }
        const auto column = [&model](int row, int role = Qt::DisplayRole) {
            return model.data(model.index(row, FileActivityModel::Project), role).toString();
        };
        // By name: 1 Hospital, 2 Obra norte (2.1 Cálculo, 2.2 Planos), 3 Obra sur.
        QCOMPARE(column(0), u"2.2 · Obra norte › Planos"_s);
        QCOMPARE(column(1), u"Otra carpeta"_s); // not in the list: its folder
        QCOMPARE(column(2), QString());
        QCOMPARE(model.data(model.index(0, FileActivityModel::Name)).toString(), u"E-01.dwg"_s);

        // A new list renames the projects.
        projects.setProjects({project(7, u"Planos"_s)});
        QCOMPARE(column(0), u"1 · Planos"_s);
    }

    void testProjectForPathPrefersTheSavedFolder()
    {
        auto chosen = project(1, u"Arquitectura A"_s, 0, true);
        chosen.insert(u"carpeta"_s, u"ARQUITECTURA"_s);
        auto other = project(2, u"Arquitectura B"_s);
        other.insert(u"carpeta"_s, u"ARQUITECTURA"_s);
        auto nested = project(3, u"Detalles"_s, 1, true);
        nested.insert(u"carpeta"_s, u"ARQUITECTURA/Detalles"_s);
        ProjectsModel model;
        model.setProjects({other, chosen, nested});
        QCOMPARE(model.projectForPath(u"ARQUITECTURA/plano.dwg"_s), 1);
        QCOMPARE(model.projectForPath(u"ARQUITECTURA/Detalles/d.dwg"_s), 3); // the deepest folder
        QCOMPARE(model.projectForPath(u"ARQUITECTURA2/plano.dwg"_s), 0); // a longer name is another folder
        QCOMPARE(model.projectForPath(u"OTRA/plano.dwg"_s), 0);
    }

    void testActivitySyncedColumnUsesTheBanner()
    {
        FileActivityModel model;
        const auto row = [&model](FileActivity::Action action, FileActivity::Status status, double progress = 0.0) {
            FileActivity a;
            a.path = u"Obra norte/a.dwg"_s;
            a.action = action;
            a.status = status;
            a.progress = progress;
            a.message = u"motivo"_s;
            a.time = QDateTime::currentDateTime();
            model.record(a);
            const auto index = model.index(0, FileActivityModel::Synced);
            return std::tuple{index.data(ProjectsModel::StateRole).value<ProjectsModel::State>(),
                              index.data().toString(),
                              index.data(ProjectsModel::ProgressRole).toDouble(),
                              index.data(Qt::ToolTipRole).toString()};
        };
        using A = FileActivity::Action;
        using S = FileActivity::Status;
        using State = ProjectsModel::State;
        QCOMPARE(std::get<0>(row(A::Upload, S::Done)), State::Ok);
        QCOMPARE(std::get<1>(row(A::Upload, S::Done)), u"100 %"_s);
        QCOMPARE(std::get<0>(row(A::Delete, S::Done)), State::NotSynced);
        QCOMPARE(std::get<1>(row(A::Delete, S::Done)), u"Deleted"_s);
        const auto [state, text, progress, tip] = row(A::Download, S::InProgress, 40.4);
        QCOMPARE(state, State::Syncing);
        QCOMPARE(text, u"40,4 %"_s);
        QCOMPARE(progress, 40.4);
        QCOMPARE(tip, u"Downloading"_s);
        QCOMPARE(std::get<0>(row(A::Change, S::Error)), State::Error);
        QCOMPARE(std::get<3>(row(A::Change, S::Error)), u"motivo"_s);
        QCOMPARE(std::get<0>(row(A::Change, S::Conflict)), State::Paused);
        QCOMPARE(std::get<1>(row(A::Change, S::Conflict)), u"Conflict"_s);
    }

    void testActivityTrackerRecordsAndKeepsTheHistory()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto path = MainWindowUtils::activityHistoryPath(dir.path(), u"admin@cde"_s);
        FileActivityModel model;
        {
            FileActivityTracker tracker(&model);
            tracker.setHistoryPath(path);
            QCOMPARE(model.rowCount(), 0);

            tracker.itemCompleted(item(u"Obra norte"_s, SyncFileItem::Down, 0, ItemTypeDirectory)); // a folder: nothing
            tracker.itemCompleted(item(u"Obra norte/a.dwg"_s, SyncFileItem::Up, 100));
            QCOMPARE(model.rowCount(), 1);

            // A file being transferred shows its progress, until it completes or the run ends.
            ProgressInfo info;
            const auto big = item(u"Obra norte/big.ifc"_s, SyncFileItem::Down, 1000);
            info.adjustTotalsForFile(*big);
            info.setProgressItem(*big, 250);
            tracker.progress(info);
            QCOMPARE(model.rowCount(), 2);
            QCOMPARE(model.activities().last().status, FileActivity::Status::InProgress);
            QCOMPARE(model.activities().last().progress, 25.0);
            tracker.runFinished();
            QCOMPARE(model.rowCount(), 1);

            // Opened in the Explorer: in progress while it downloads, then downloaded.
            tracker.hydrationProgress(u"Obra norte/abierto.pdf"_s, 75, 300);
            QCOMPARE(model.activities().at(1).status, FileActivity::Status::InProgress);
            QCOMPARE(model.activities().at(1).progress, 25.0);
            tracker.hydrationProgress(u"Obra norte/abierto.pdf"_s, 900, 300); // never past 100 %
            QCOMPARE(model.activities().at(1).progress, 100.0);
            tracker.hydrationProgress(u"Obra norte/abierto.pdf"_s, 10, 0); // size unknown
            QCOMPARE(model.activities().at(1).progress, 0.0);
            tracker.fileHydrated(u"Obra norte/abierto.pdf"_s, 300);
            QCOMPARE(model.activities().at(1).status, FileActivity::Status::Done);
            tracker.hydrationFailed(u"Obra norte/roto.pdf"_s, u"Error 404"_s);
            QCOMPARE(model.rowCount(), 3);
            QCOMPARE(model.activities().at(1).action, FileActivity::Action::Download);
            QCOMPARE(model.activities().at(1).bytes, 300);
            QCOMPARE(model.activities().at(2).status, FileActivity::Status::Error);
            QCOMPARE(model.activities().at(2).message, u"Error 404"_s);
            QVERIFY(!QFile::exists(path)); // written a moment after the last change…
        } // …or when the tracker goes
        QVERIFY(QFile::exists(path));

        FileActivityModel again;
        FileActivityTracker tracker(&again);
        tracker.setHistoryPath(path);
        QCOMPARE(again.rowCount(), 3);
        QCOMPARE(again.activities().at(2).message, u"Error 404"_s);
        tracker.setHistoryPath(QString()); // no account: nothing shown
        QCOMPARE(again.rowCount(), 0);
    }

    static ProjectFilesModel::Entry entry(const QString &name, bool folder = false, qint64 bytes = 10)
    {
        return {name, folder, bytes, QDateTime(QDate(2026, 12, 1), QTime(9, 0))};
    }

    void testProjectFilesListFoldersFirstAndNumberThem()
    {
        ProjectFilesModel model;
        QSignalSpy requested(&model, &ProjectFilesModel::listingRequested);
        QCOMPARE(model.rowCount(), 0);
        QVERIFY(!model.canFetchMore({})); // no project

        model.setRoot(u"Obra norte"_s);
        QVERIFY(model.canFetchMore({}));
        model.fetchMore({});
        QCOMPARE(requested.count(), 1);
        QCOMPARE(requested.first().first().toString(), u"Obra norte"_s);
        QVERIFY(!model.canFetchMore({})); // asked once, until it answers
        QVERIFY(!model.isLoaded(u"Obra norte"_s));

        model.setEntries(u"Obra norte"_s, {entry(u"memoria.docx"_s), entry(u"Planos"_s, true), entry(u"acta.pdf"_s), entry(u"Calculos"_s, true)});
        QCOMPARE(model.rowCount(), 4);
        QCOMPARE(model.rootEntryCount(), 4);
        const auto text = [&model](int row, int column, const QModelIndex &parent = {}) {
            return model.index(row, column, parent).data().toString();
        };
        // Folders first, then files, each by name.
        QCOMPARE(text(0, ProjectFilesModel::Name), u"Calculos"_s);
        QCOMPARE(text(1, ProjectFilesModel::Name), u"Planos"_s);
        QCOMPARE(text(2, ProjectFilesModel::Name), u"acta.pdf"_s);
        QCOMPARE(text(3, ProjectFilesModel::Number), u"4"_s);
        QCOMPARE(model.pathOf(model.index(1, 0)), u"Obra norte/Planos"_s);

        // A folder shows its arrow and asks for its contents when it is opened; its items are numbered under it.
        const auto planos = model.index(1, 0);
        QVERIFY(model.hasChildren(planos));
        QVERIFY(!model.hasChildren(model.index(2, 0))); // a file
        QVERIFY(model.canFetchMore(planos));
        model.fetchMore(planos);
        QCOMPARE(requested.last().first().toString(), u"Obra norte/Planos"_s);
        model.setEntries(u"Obra norte/Planos"_s, {entry(u"E-02.dwg"_s), entry(u"E-01.dwg"_s)});
        QCOMPARE(model.rowCount(planos), 2);
        QCOMPARE(text(0, ProjectFilesModel::Number, planos), u"2.1"_s);
        QCOMPARE(text(1, ProjectFilesModel::Name, planos), u"E-02.dwg"_s);
        QCOMPARE(model.parent(model.index(0, ProjectFilesModel::Name, planos)), model.index(1, 0));

        // An empty folder loses its arrow; a listing for another project is ignored.
        model.fetchMore(model.index(0, 0));
        model.setEntries(u"Obra norte/Calculos"_s, {});
        QVERIFY(!model.hasChildren(model.index(0, 0)));
        model.setEntries(u"Otra obra"_s, {entry(u"x.pdf"_s)});
        QCOMPARE(model.rowCount(), 4);

        // A failed listing is asked for again.
        model.setRoot(u"Hospital"_s);
        model.fetchMore({});
        model.setFailed(u"Hospital"_s);
        QVERIFY(model.canFetchMore({}));
    }

    void testProjectFilesFollowWhatTheCdeListsAfterASync()
    {
        ProjectFilesModel model;
        const auto rows = [&model](const QModelIndex &parent = {}) {
            QStringList result;
            for (auto row = 0; row < model.rowCount(parent); ++row) {
                result.append(QString(model.index(row, ProjectFilesModel::Number, parent).data().toString() + u' '
                                      + model.index(row, ProjectFilesModel::Name, parent).data().toString()));
            }
            return result;
        };
        model.setRoot(u"Obra"_s);
        model.fetchMore({});
        model.setEntries(u"Obra"_s, {entry(u"B"_s, true), entry(u"D"_s, true), entry(u"m.pdf"_s)});
        model.fetchMore(model.index(0, ProjectFilesModel::Number)); // children hang from the first column
        model.setEntries(u"Obra/B"_s, {entry(u"b1.dwg"_s), entry(u"b2.dwg"_s)});
        const QPersistentModelIndex openB = model.index(0, ProjectFilesModel::Number);
        QCOMPARE(rows(), (QStringList{u"1 B"_s, u"2 D"_s, u"3 m.pdf"_s}));
        QCOMPARE(rows(openB), (QStringList{u"1.1 b1.dwg"_s, u"1.2 b2.dwg"_s}));

        // After a sync run the CDE lists A and a.pdf, new; no longer D; and m.pdf in its version 2.
        auto newer = entry(u"m.pdf"_s);
        newer.version = u"2"_s;
        QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);
        QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);
        QSignalSpy reset(&model, &QAbstractItemModel::modelReset);
        model.updateEntries(u"Obra"_s, {entry(u"A"_s, true), entry(u"B"_s, true), entry(u"a.pdf"_s), newer});
        QCOMPARE(rows(), (QStringList{u"1 A"_s, u"2 B"_s, u"3 a.pdf"_s, u"4 m.pdf"_s}));
        // Row by row, so that the view keeps what is open and selected: D out; A and a.pdf in, each in its place.
        QCOMPARE(reset.count(), 0);
        QCOMPARE(removed.count(), 1);
        QCOMPARE(removed.first().at(1).toInt(), 1);
        QCOMPARE(inserted.count(), 2);
        QCOMPARE(model.rootEntryCount(), 4);
        QCOMPARE(model.index(3, ProjectFilesModel::Version).data().toString(), u"V2"_s);
        QVERIFY(!model.isLoaded(u"Obra/A"_s)); // listed when it is opened
        // B stays as it was, open with its contents, numbered after its new place.
        QVERIFY(openB.isValid());
        QCOMPARE(openB.row(), 1);
        QVERIFY(model.isLoaded(u"Obra/B"_s));
        QCOMPARE(rows(openB), (QStringList{u"2.1 b1.dwg"_s, u"2.2 b2.dwg"_s}));

        // A folder that goes takes what it holds; a name that is now a file is a new row.
        model.updateEntries(u"Obra"_s, {entry(u"A"_s), entry(u"m.pdf"_s)});
        QCOMPARE(rows(), (QStringList{u"1 A"_s, u"2 m.pdf"_s}));
        QVERIFY(!openB.isValid());
        QVERIFY(!model.isLoaded(u"Obra/B"_s));
        QVERIFY(!model.isFolder(model.index(0, ProjectFilesModel::Name)));
        // The listing of the folder that went, arriving late, changes nothing.
        model.updateEntries(u"Obra/B"_s, {entry(u"b3.dwg"_s)});
        QCOMPARE(rows(), (QStringList{u"1 A"_s, u"2 m.pdf"_s}));
        // Not listed: nothing changes.
        model.updateEntries(u"Otra"_s, {entry(u"x.pdf"_s)});
        QCOMPARE(model.rootEntryCount(), 2);
        // Everything gone.
        model.updateEntries(u"Obra"_s, {});
        QCOMPARE(model.rowCount(), 0);
        QCOMPARE(model.rootEntryCount(), 0);

        // Past the rows the view has, a new item comes with the next page; before them it is shown at once.
        QList<ProjectFilesModel::Entry> many;
        for (auto i = 0; i < MainWindowMetrics::projectsPageSize + 5; ++i) {
            many.append(entry(u"f%1.pdf"_s.arg(i, 3, 10, QLatin1Char('0'))));
        }
        model.setRoot(u"Grande"_s);
        model.fetchMore({});
        model.setEntries(u"Grande"_s, many);
        QCOMPARE(model.rowCount(), MainWindowMetrics::projectsPageSize);
        many.append(entry(u"zz.pdf"_s));
        many.append(entry(u"Carpeta"_s, true));
        model.updateEntries(u"Grande"_s, many);
        QCOMPARE(model.rowCount(), MainWindowMetrics::projectsPageSize + 1);
        QCOMPARE(model.rootEntryCount(), MainWindowMetrics::projectsPageSize + 7);
        QCOMPARE(model.index(0, ProjectFilesModel::Name).data().toString(), u"Carpeta"_s);
        while (model.canFetchMore({})) {
            model.fetchMore({});
        }
        QCOMPARE(model.rowCount(), MainWindowMetrics::projectsPageSize + 7);
        const auto last = model.rowCount() - 1;
        QCOMPARE(model.index(last, ProjectFilesModel::Name).data().toString(), u"zz.pdf"_s);
        QCOMPARE(model.index(last, ProjectFilesModel::Number).data().toString(), QString::number(last + 1));
    }

    void testProjectFilesGrowAPageAtATime()
    {
        ProjectFilesModel model;
        model.setRoot(u"Obra"_s);
        model.fetchMore({});
        QList<ProjectFilesModel::Entry> many;
        for (auto i = 0; i < MainWindowMetrics::projectsPageSize + 5; ++i) {
            many.append(entry(u"f%1.pdf"_s.arg(i, 2, 10, QLatin1Char('0'))));
        }
        model.setEntries(u"Obra"_s, many);
        QCOMPARE(model.rowCount(), MainWindowMetrics::projectsPageSize);
        QVERIFY(model.canFetchMore({}));
        model.fetchMore({});
        QCOMPARE(model.rowCount(), MainWindowMetrics::projectsPageSize + 5);
        QVERIFY(!model.canFetchMore({}));
        QCOMPARE(model.rootEntryCount(), MainWindowMetrics::projectsPageSize + 5);
    }

    void testProjectFilesShowTheStateNow()
    {
        using State = ProjectFilesModel::State;
        QHash<QString, ProjectFilesModel::Status> states;
        ProjectFilesModel model;
        model.setStateProvider([&states](const QString &path, bool) {
            return states.value(path);
        });
        model.setRoot(u"Obra"_s);
        model.fetchMore({});
        states.insert(u"Obra/Planos"_s, {State::Synced, 0.0, {}});
        states.insert(u"Obra/a.dwg"_s, {State::Syncing, 40.4, {}});
        states.insert(u"Obra/b.dwg"_s, {State::CloudOnly, 0.0, {}});
        states.insert(u"Obra/c.dwg"_s, {State::Error, 0.0, u"Sin conexión"_s});
        states.insert(u"Obra/d.dwg"_s, {State::Synced, 0.0, {}});
        model.setEntries(u"Obra"_s, {entry(u"Planos"_s, true), entry(u"a.dwg"_s), entry(u"b.dwg"_s), entry(u"c.dwg"_s), entry(u"d.dwg"_s), entry(u"e.dwg"_s)});
        const auto synced = [&model](int row, int role = Qt::DisplayRole) {
            return model.index(row, ProjectFilesModel::Synced).data(role);
        };
        using Banner = ProjectsModel::State;
        QCOMPARE(synced(0).toString(), u"Synced"_s); // a folder
        QCOMPARE(synced(0, ProjectsModel::StateRole).value<Banner>(), Banner::Ok);
        QCOMPARE(synced(1).toString(), u"Syncing 40,4 %"_s);
        QCOMPARE(synced(1, ProjectsModel::ProgressRole).toDouble(), 40.4);
        QCOMPARE(synced(2).toString(), u"Synced"_s); // synced, not downloaded
        QCOMPARE(synced(2, ProjectsModel::StateRole).value<Banner>(), Banner::Ok);
        QCOMPARE(synced(3, ProjectsModel::StateRole).value<Banner>(), Banner::Error);
        QCOMPARE(synced(3, Qt::ToolTipRole).toString(), u"Sin conexión"_s);
        QCOMPARE(synced(4).toString(), u"Synced"_s); // a file, downloaded
        QCOMPARE(synced(5).toString(), u"Does not sync"_s); // nothing known
        QCOMPARE(model.index(0, ProjectFilesModel::Size).data().toString(), u"0 KB"_s);
        QVERIFY(!model.index(0, ProjectFilesModel::Name).data(Qt::DecorationRole).value<QIcon>().isNull());

        // Unchecking the project: everything stops syncing, and only what changed is repainted.
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        states.clear();
        states.insert(u"Obra/e.dwg"_s, {}); // it was not synced already
        model.refreshStates();
        QCOMPARE(changed.count(), 5);
        QCOMPARE(synced(0).toString(), u"Does not sync"_s);
        model.refreshStates();
        QCOMPARE(changed.count(), 5); // nothing changed

        // Syncing, before the run has counted it: no percentage yet.
        states.insert(u"Obra/Planos"_s, {.state = State::Syncing});
        model.refreshStates();
        QCOMPARE(synced(0).toString(), u"Pending"_s);
        QCOMPARE(synced(0, ProjectsModel::ProgressRole).toDouble(), 0.0);
        states.insert(u"Obra/Planos"_s, {.state = State::Syncing, .progress = 0.0});
        model.refreshStates();
        QCOMPARE(synced(0).toString(), u"Syncing 0,0 %"_s);
        // A file opened in the Explorer, downloaded on its own.
        states.insert(u"Obra/d.dwg"_s, {.state = State::Syncing, .progress = 37.25, .downloading = true});
        model.refreshStates();
        QCOMPARE(synced(4).toString(), u"Downloading 37,2 %"_s);
        QCOMPARE(synced(4, Qt::ToolTipRole).toString(), u"Downloading"_s);
        QCOMPARE(synced(4, ProjectsModel::ProgressRole).toDouble(), 37.25);
    }

    void testProjectFilesHaveCheckBoxesThatOnlyAsk()
    {
        using State = ProjectFilesModel::State;
        QHash<QString, ProjectFilesModel::Status> states;
        ProjectFilesModel model;
        model.setStateProvider([&states](const QString &path, bool) {
            return states.value(path);
        });
        model.setRoot(u"Obra"_s);
        model.fetchMore({});
        states.insert(u"Obra/Planos"_s, {.state = State::Synced, .checkable = true, .check = Qt::PartiallyChecked});
        states.insert(u"Obra/a.dwg"_s, {.state = State::CloudOnly, .checkable = true, .check = Qt::Unchecked});
        model.setEntries(u"Obra"_s, {entry(u"Planos"_s, true), entry(u"a.dwg"_s), entry(u"b.dwg"_s)});
        QSignalSpy asked(&model, &ProjectFilesModel::checkRequested);
        const auto name = [&model](int row) {
            return model.index(row, ProjectFilesModel::Name);
        };

        QCOMPARE(name(0).data(Qt::CheckStateRole).toInt(), static_cast<int>(Qt::PartiallyChecked));
        QVERIFY(model.flags(name(0)).testFlag(Qt::ItemIsUserCheckable));
        QVERIFY(!model.flags(model.index(0, ProjectFilesModel::Size)).testFlag(Qt::ItemIsUserCheckable));
        // A partly checked folder asks to be checked: everything inside it syncs again.
        QVERIFY(model.setData(name(0), Qt::Checked, Qt::CheckStateRole));
        QCOMPARE(asked.count(), 1);
        QCOMPARE(asked.last().at(0).toString(), u"Obra/Planos"_s);
        QCOMPARE(asked.last().at(1).toBool(), true);
        QCOMPARE(asked.last().at(2).toBool(), true);
        // An unchecked file asks to sync again; the box itself does not change until the state says so.
        QVERIFY(model.setData(name(1), Qt::Checked, Qt::CheckStateRole));
        QCOMPARE(asked.last().at(1).toBool(), false);
        QCOMPARE(asked.last().at(2).toBool(), true);
        QCOMPARE(name(1).data(Qt::CheckStateRole).toInt(), static_cast<int>(Qt::Unchecked));
        // Not checkable (a project that does not sync here): no box, and clicking does nothing.
        QVERIFY(!name(2).data(Qt::CheckStateRole).isValid());
        QVERIFY(!model.flags(name(2)).testFlag(Qt::ItemIsUserCheckable));
        QVERIFY(!model.setData(name(2), Qt::Checked, Qt::CheckStateRole));
        QVERIFY(!model.setData(name(0), u"x"_s, Qt::EditRole));
        QCOMPARE(asked.count(), 2);

        // The new state repaints the box.
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        states[u"Obra/a.dwg"_s].check = Qt::Checked;
        model.refreshStates();
        QCOMPARE(changed.count(), 1);
        QCOMPARE(name(1).data(Qt::CheckStateRole).toInt(), static_cast<int>(Qt::Checked));
    }

    void testProjectFilesListFoldersAhead()
    {
        ProjectFilesModel model;
        QSignalSpy requested(&model, &ProjectFilesModel::listingRequested);
        model.setRoot(u"Obra"_s);
        model.fetchMore({});
        model.setEntries(u"Obra"_s, {entry(u"A"_s, true), entry(u"B"_s, true), entry(u"C"_s, true), entry(u"x.pdf"_s)});
        requested.clear();

        // The first folders of the project are asked for ahead (files are not), only once.
        model.prefetchChildren({}, 2);
        QCOMPARE(requested.count(), 2);
        QCOMPARE(requested.at(0).first().toString(), u"Obra/A"_s);
        QCOMPARE(requested.at(1).first().toString(), u"Obra/B"_s);
        model.prefetchChildren({}, 10);
        QCOMPARE(requested.count(), 3); // only «C» was left
        QVERIFY(!model.canFetchMore(model.index(0, 0))); // opening «A» does not ask again

        // Its answer is there when it opens; an opened folder lists its own folders ahead.
        model.setEntries(u"Obra/A"_s, {entry(u"A1"_s, true), entry(u"a.txt"_s)});
        QCOMPARE(model.rowCount(model.index(0, 0)), 2);
        model.prefetchChildren(model.index(0, 0), 10);
        QCOMPARE(requested.last().first().toString(), u"Obra/A/A1"_s);
        model.prefetchChildren(model.index(3, 0), 10); // a file: nothing
        QCOMPARE(requested.count(), 4);
    }

    void testCheckBoxSaysWhetherItSyncsHere()
    {
        QStringList list{u"Obra/Grande/g001.txt/"_s, u"Obra/Planos/"_s};
        list.sort();
        using Tab = ProjectFilesTab;
        QCOMPARE(Tab::checkStateIn(list, u"Obra/Grande/g000.txt"_s, false), Qt::Checked); // synced, downloaded or not
        QCOMPARE(Tab::checkStateIn(list, u"Obra/Grande/g001.txt"_s, false), Qt::Unchecked); // a file left out
        QCOMPARE(Tab::checkStateIn(list, u"Obra/Grande"_s, true), Qt::PartiallyChecked);
        QCOMPARE(Tab::checkStateIn(list, u"Obra/Planos"_s, true), Qt::Unchecked);
        QCOMPARE(Tab::checkStateIn(list, u"Obra/Planos/a.dwg"_s, false), Qt::Unchecked); // inside a folder left out
        QCOMPARE(Tab::checkStateIn(list, u"Obra/Plan"_s, true), Qt::Checked); // only a similar name
        QCOMPARE(Tab::checkStateIn({}, u"Obra/C"_s, true), Qt::Checked);
    }

    void testInnerExclusionsSurviveAChoice()
    {
        ProjectsModel model;
        model.setProjects(sample());
        const auto projects = model.excludedFolders();
        QVERIFY(!projects.isEmpty());
        // A folder unchecked inside «Obra norte» stays; an old project entry and a duplicate do not come back twice.
        const auto merged =
            model.withInnerExclusions(projects, {u"Obra norte/Planos viejos/"_s, u"Hospital/"_s, projects.first(), u"Obra norte/Planos viejos/"_s});
        QCOMPARE(merged.count(u"Obra norte/Planos viejos/"_s), 1);
        QCOMPARE(merged.count(projects.first()), 1);
        QCOMPARE(merged.size(), projects.size() + 1);
        QVERIFY(merged.startsWith(projects.first()));
        QCOMPARE(model.withInnerExclusions(projects, {}), projects);
    }

    // A project checked in «Projects» syncs with its subprojects and all their files: what was unchecked inside them
    // goes, until the choice is applied. Other projects keep theirs; checked from its contents, its own stay out.
    void testCheckedProjectSyncsWithAllItsFiles()
    {
        const auto inFolder = [](QJsonObject object, const QString &folder) {
            object.insert(u"carpeta"_s, folder);
            return object;
        };
        ProjectsModel model;
        model.setProjects({inFolder(project(1, u"Obra norte"_s), u"Obra norte"_s),
                           inFolder(project(2, u"Planos"_s, 1), u"Obra norte/Planos"_s),
                           inFolder(project(4, u"Hospital"_s), u"Hospital"_s)});
        const QStringList inner{u"Obra norte/Fotos/"_s, u"Obra norte/Planos/viejo.dwg/"_s, u"Hospital/Borradores/"_s};
        QCOMPARE(model.withInnerExclusions({}, inner), inner);
        QVERIFY(model.wholeChoice().isEmpty());

        model.setChosen(1, true);
        auto whole = model.wholeChoice();
        std::sort(whole.begin(), whole.end());
        QCOMPARE(whole, (QList<qint64>{1, 2}));
        QCOMPARE(model.withInnerExclusions({}, inner), QStringList{u"Hospital/Borradores/"_s});

        model.forgetWholeChoice(whole);
        QCOMPARE(model.withInnerExclusions({}, inner), inner);

        model.setChosen(1, false);
        QVERIFY(model.wholeChoice().isEmpty());
        model.setChosen(1, true);
        model.keepInnerExclusionsOf(1);
        QCOMPARE(model.wholeChoice(), QList<qint64>{2});
        QCOMPARE(model.withInnerExclusions({}, inner), (QStringList{u"Obra norte/Fotos/"_s, u"Hospital/Borradores/"_s}));
    }

    void testExploredProjectSyncsOnlyWhatIsChecked()
    {
        using Tab = ProjectFilesTab;
        QCOMPARE(Tab::explorePath(u"ana maría"_s, 42), u"remote.php/dav/cmdc-explorar/ana maría/42"_s);

        // The project «Obra» as listed: Planos (with a.dwg, b.dwg and Viejos), Fotos and leeme.txt.
        const QHash<QString, QStringList> tree{
            {u"Obra"_s, {u"Obra/Planos"_s, u"Obra/Fotos"_s, u"Obra/leeme.txt"_s}},
            {u"Obra/Planos"_s, {u"Obra/Planos/a.dwg"_s, u"Obra/Planos/b.dwg"_s, u"Obra/Planos/Viejos"_s}},
        };
        const auto children = [&tree](const QString &folder) {
            return tree.value(folder);
        };

        // Nothing is checked at first: nothing would sync.
        QCOMPARE(Tab::wantedState({}, u"Obra/Planos"_s, true), Qt::Unchecked);
        QCOMPARE(Tab::exclusionsFor({}, u"Obra"_s, children), (QStringList{u"Obra/Planos/"_s, u"Obra/Fotos/"_s, u"Obra/leeme.txt/"_s}));

        // A folder checked: it and all it holds.
        auto wanted = Tab::withWanted({}, u"Obra/Planos"_s, true, children);
        QCOMPARE(wanted, QStringList{u"Obra/Planos"_s});
        QCOMPARE(Tab::wantedState(wanted, u"Obra/Planos/a.dwg"_s, false), Qt::Checked);
        QCOMPARE(Tab::wantedState(wanted, u"Obra/Fotos"_s, true), Qt::Unchecked);
        QCOMPARE(Tab::exclusionsFor(wanted, u"Obra"_s, children), (QStringList{u"Obra/Fotos/"_s, u"Obra/leeme.txt/"_s}));
        // Checking inside a checked folder changes nothing.
        QCOMPARE(Tab::withWanted(wanted, u"Obra/Planos/a.dwg"_s, true, children), wanted);

        // Unchecked inside it: the rest of the folder stays checked, the folder shows partly checked.
        wanted = Tab::withWanted(wanted, u"Obra/Planos/b.dwg"_s, false, children);
        QCOMPARE(wanted, (QStringList{u"Obra/Planos/a.dwg"_s, u"Obra/Planos/Viejos"_s}));
        QCOMPARE(Tab::wantedState(wanted, u"Obra/Planos"_s, true), Qt::PartiallyChecked);
        QCOMPARE(Tab::wantedState(wanted, u"Obra/Planos/b.dwg"_s, false), Qt::Unchecked);
        QCOMPARE(Tab::exclusionsFor(wanted, u"Obra"_s, children), (QStringList{u"Obra/Planos/b.dwg/"_s, u"Obra/Fotos/"_s, u"Obra/leeme.txt/"_s}));

        // A file checked on its own; a partly checked folder checked again is whole again.
        wanted = Tab::withWanted(wanted, u"Obra/leeme.txt"_s, true, children);
        QCOMPARE(Tab::exclusionsFor(wanted, u"Obra"_s, children), (QStringList{u"Obra/Planos/b.dwg/"_s, u"Obra/Fotos/"_s}));
        wanted = Tab::withWanted(wanted, u"Obra/Planos"_s, true, children);
        QCOMPARE(Tab::exclusionsFor(wanted, u"Obra"_s, children), QStringList{u"Obra/Fotos/"_s});
        // Everything unchecked again: nothing wanted.
        wanted = Tab::withWanted(wanted, u"Obra/Planos"_s, false, children);
        wanted = Tab::withWanted(wanted, u"Obra/leeme.txt"_s, false, children);
        QVERIFY(wanted.isEmpty());

        // In a project that syncs, a box writes the selective sync list itself: unchecked, whole; checked, nothing of it.
        QCOMPARE(Tab::withChecked({u"Obra/Planos/x.dwg/"_s, u"Otra/"_s}, u"Obra/Planos"_s, false), (QStringList{u"Otra/"_s, u"Obra/Planos/"_s}));
        QCOMPARE(Tab::withChecked({u"Obra/Planos/"_s}, u"Obra/Planos"_s, true), QStringList{});

        // Relative to the project's folder (not another project's, not the folder itself), then under the CDE's name.
        const auto relative = Tab::relativeTo({u"Obra/Fotos/"_s, u"Obra/Planos/b.dwg/"_s, u"Obra norte/Planos/"_s, u"Obra/"_s}, u"Obra"_s);
        QCOMPARE(relative, (QStringList{u"Fotos/"_s, u"Planos/b.dwg/"_s}));
        QCOMPARE(ProjectsModel::innerExclusions(u"Padre/Obra (OB-1)"_s, relative),
                 (QStringList{u"Padre/Obra (OB-1)/Fotos/"_s, u"Padre/Obra (OB-1)/Planos/b.dwg/"_s}));
        QVERIFY(ProjectsModel::innerExclusions(QString(), relative).isEmpty());
        QVERIFY(ProjectsModel::innerExclusions(u"Obra"_s, {}).isEmpty());

        // The choice that checks the project keeps them.
        ProjectsModel model;
        model.setProjects(sample());
        const auto projects = model.excludedFolders();
        const auto inner = ProjectsModel::innerExclusions(u"Obra norte"_s, relative);
        const auto merged = model.withInnerExclusions(projects, inner);
        for (const auto &entry : inner) {
            QCOMPARE(merged.count(entry), 1);
        }
    }

    void testProjectFilesKnowWhatEachFolderHolds()
    {
        ProjectFilesModel model;
        model.setRoot(u"Obra"_s);
        QVERIFY(model.childPaths(u"Obra"_s).isEmpty()); // not listed yet
        model.fetchMore({});
        model.setEntries(u"Obra"_s, {entry(u"Planos"_s, true), entry(u"a.dwg"_s)});
        QCOMPARE(model.childPaths(u"Obra"_s), (QStringList{u"Obra/Planos"_s, u"Obra/a.dwg"_s}));
        QVERIFY(model.childPaths(u"Obra/Planos"_s).isEmpty());
        QVERIFY(model.childPaths(u"Otra"_s).isEmpty());
    }

    void testFileDetailPanelOffersWhatCanBeDone()
    {
        FileDetailPanel panel;
        QVERIFY(!panel.isShowingItem());
        panel.setItem({.name = u"a.dwg"_s, .isFolder = false, .inFolder = true});
        QVERIFY(panel.isShowingItem());
        QVERIFY(panel.canShow());
        // «Show» is its only action: the CDE is opened from the projects.
        QCOMPARE(panel.findChildren<QPushButton *>().size(), 1);
        // A folder can be shown too; a project that does not sync here has nothing to show.
        panel.setItem({.name = u"Planos"_s, .isFolder = true, .inFolder = true});
        QVERIFY(panel.canShow());
        panel.setItem({.name = u"Planos"_s, .isFolder = true, .inFolder = false});
        QVERIFY(!panel.canShow());
        // «Show» only asks.
        panel.setItem({.name = u"a.dwg"_s, .inFolder = true});
        QSignalSpy show(&panel, &FileDetailPanel::showRequested);
        panel.clickShow();
        QCOMPARE(show.count(), 1);
        panel.clear();
        QVERIFY(!panel.isShowingItem());
    }

    void testProjectDetailPanelOnlyShowsTheFolder()
    {
        ProjectsModel model;
        model.setProjects(sample()); // 1 «Obra norte» in the folder, 4 «Hospital» not chosen
        ProjectDetailPanel panel;
        QVERIFY(!panel.canShow());
        // «Show» is its only action, for a project in the folder.
        panel.setProject(&model, 1);
        QCOMPARE(panel.projectId(), 1);
        const auto buttons = panel.findChildren<QPushButton *>();
        QCOMPARE(buttons.size(), 1);
        QCOMPARE(buttons.first()->text(), u"Show"_s);
        QVERIFY(panel.canShow());
        QSignalSpy show(&panel, &ProjectDetailPanel::showRequested);
        panel.clickShow();
        QCOMPARE(show.count(), 1);
        QCOMPARE(show.first().first().toLongLong(), 1);
        // Not in the folder: nothing to show, and a click asks for nothing.
        panel.setProject(&model, 4);
        QVERIFY(!panel.canShow());
        panel.clickShow();
        QCOMPARE(show.count(), 1);
        // Unknown: the empty state.
        panel.setProject(&model, 99);
        QCOMPARE(panel.projectId(), 0);
        QVERIFY(!panel.canShow());
    }

    void testNearestExistingFolderIsShown()
    {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(u"Obra/A"_s));
        QFile file(QDir(dir.path()).filePath(u"Obra/A/a.txt"_s));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        const auto root = QDir::cleanPath(dir.path());
        QCOMPARE(MainWindowUtils::nearestExisting(dir.path(), u"Obra/A/a.txt"_s), QString(root + u"/Obra/A/a.txt"_s));
        // Not on the disk yet (inside a folder on demand): its nearest folder.
        QCOMPARE(MainWindowUtils::nearestExisting(dir.path(), u"Obra/A/sub/b.txt"_s), QString(root + u"/Obra/A"_s));
        QCOMPARE(MainWindowUtils::nearestExisting(dir.path(), u"Otra/x.txt"_s), root);
        QCOMPARE(MainWindowUtils::nearestExisting(dir.path(), QString()), root);
    }

    void testProjectFilesWithoutFolderAreEmptyNotFailed()
    {
        // A project the CDE has no folder for is shown as listed and empty, and is not asked for again.
        ProjectFilesModel model;
        QSignalSpy requested(&model, &ProjectFilesModel::listingRequested);
        model.setRoot(u"1-CMEDUCATIVA"_s);
        model.fetchMore({});
        model.setEntries(u"1-CMEDUCATIVA"_s, {});
        QVERIFY(model.isLoaded(u"1-CMEDUCATIVA"_s));
        QCOMPARE(model.rootEntryCount(), 0);
        QCOMPARE(model.rowCount(), 0);
        QVERIFY(!model.canFetchMore({}));
        QCOMPARE(requested.count(), 1);
    }

    void testProjectFilesAreListedAgainWhenTheChoiceChanges()
    {
        // When a list of projects arrives.
        QVERIFY(ProjectFilesTab::needsRelisting(false, true, true, false, false)); // its folder could not be read
        QVERIFY(ProjectFilesTab::needsRelisting(false, false, true, true, false)); // another folder name
        QVERIFY(ProjectFilesTab::needsRelisting(false, false, false, false, true)); // unchecked: the CDE took its folder away
        QVERIFY(ProjectFilesTab::needsRelisting(false, false, true, false, true)); // checked: the CDE gave it its folder
        QVERIFY(!ProjectFilesTab::needsRelisting(false, false, true, false, false)); // nothing changed
        // After a sync run: only a checked project whose folder could not be read.
        QVERIFY(ProjectFilesTab::needsRelisting(true, true, true, false, false));
        QVERIFY(!ProjectFilesTab::needsRelisting(true, true, false, false, false));
        QVERIFY(!ProjectFilesTab::needsRelisting(true, false, true, true, true));
    }

    void testAbortedListingsAreAllAborted()
    {
        // The CDE never answers: the listings are aborted, and each one ends while it is aborted.
        auto *qnam = new FakeQNAM({});
        qnam->setOverride([qnam](QNetworkAccessManager::Operation operation, const QNetworkRequest &request, QIODevice *) -> QNetworkReply * {
            return new FakeHangingReply(operation, request, qnam);
        });
        auto account = Account::create();
        account->setUrl(QUrl(u"https://example.invalid"_s));
        account->setCredentials(new FakeCredentials{qnam});

        // More than the project's folder and the folders listed ahead: aborting them all must not skip any.
        const auto listings = 50;
        QHash<QString, QPointer<LsColJob>> jobs;
        auto ended = 0;
        for (auto i = 0; i < listings; ++i) {
            const auto path = QString(u"P/"_s + QString::number(i));
            auto *job = new LsColJob(account, path);
            // As the tab does: an ended listing leaves the listings in progress.
            connect(job, &LsColJob::finishedWithError, this, [&jobs, &ended, path] {
                jobs.remove(path);
                ++ended;
            });
            jobs.insert(path, job);
            job->start();
        }

        ProjectFilesTab::abortListings(jobs);
        QCOMPARE(ended, listings);
        QVERIFY(jobs.isEmpty());

        ProjectFilesTab::abortListings(jobs); // nothing left: nothing happens
        QCOMPARE(ended, listings);
    }

    void testSlowListingSaysWhyItWaits()
    {
        const auto loading = ProjectFilesTab::loadingMessage(std::chrono::milliseconds(0));
        QCOMPARE(ProjectFilesTab::loadingMessage(MainWindowMetrics::filesSlowListing - std::chrono::milliseconds(1)), loading);
        const auto slow = ProjectFilesTab::loadingMessage(MainWindowMetrics::filesSlowListing);
        QVERIFY(slow != loading);
        QVERIFY(slow.startsWith(loading));
        QVERIFY(slow.contains(u"sync"_s));
    }

    void testProjectFilesReadTheListingOfTheCde()
    {
        const auto folder = ProjectFilesModel::entryFromDav(u"Planos"_s, {{u"resourcetype"_s, u"<d:collection/>"_s}, {u"size"_s, u"1500"_s}});
        QVERIFY(folder.isFolder);
        QCOMPARE(folder.bytes, 1500);
        const auto file = ProjectFilesModel::entryFromDav(
            u"a.dwg"_s,
            {{u"resourcetype"_s, QString()}, {u"getcontentlength"_s, u"2048"_s}, {u"getlastmodified"_s, u"Sun, 13 Dec 2026 10:20:30 GMT"_s}});
        QVERIFY(!file.isFolder);
        QCOMPARE(file.bytes, 2048);
        QCOMPARE(file.modified, QDateTime(QDate(2026, 12, 13), QTime(10, 20, 30), QTimeZone::UTC));
        const auto broken = ProjectFilesModel::entryFromDav(u"b"_s, {{u"getcontentlength"_s, u"-5"_s}, {u"getlastmodified"_s, u"ayer"_s}});
        QCOMPARE(broken.bytes, 0);
        QVERIFY(!broken.modified.isValid());
        QVERIFY(broken.version.isEmpty());

        const auto dav = u"/remote.php/dav/files/ana/Obra norte"_s;
        QCOMPARE(ProjectFilesModel::childName(dav, dav), QString()); // the folder itself
        QCOMPARE(ProjectFilesModel::childName(dav + u"/Planos/"_s, dav), u"Planos"_s);
        QCOMPARE(ProjectFilesModel::childName(dav + u"/a b.dwg"_s, dav + u'/'), u"a b.dwg"_s);
        QCOMPARE(ProjectFilesModel::childName(dav + u"/Planos/x.dwg"_s, dav), QString()); // deeper
        QCOMPARE(ProjectFilesModel::childName(u"/remote.php/dav/files/ana/Obra norte 2/x"_s, dav), QString());
    }

    void testPasswordFieldShowsWhatIsTypedOnlyWhileTheEyeIsPressed()
    {
        QWidget parent;
        auto *field = MainWindowUtils::passwordField(&parent);
        auto *eye = field->findChild<QAction *>(u"showPassword"_s);
        QVERIFY(eye && eye->isCheckable() && !eye->isChecked());
        QCOMPARE(field->echoMode(), QLineEdit::Password);
        QCOMPARE(eye->toolTip(), u"Show the password"_s);
        const auto hiddenIcon = eye->icon().cacheKey();

        eye->trigger();
        QCOMPARE(field->echoMode(), QLineEdit::Normal);
        QCOMPARE(eye->toolTip(), u"Hide the password"_s);
        QVERIFY(eye->icon().cacheKey() != hiddenIcon);

        eye->trigger();
        QCOMPARE(field->echoMode(), QLineEdit::Password);
        QCOMPARE(eye->toolTip(), u"Show the password"_s);

        // The fields of the account setup that take a password all have the eye: the CDE, the proxy and the certificate.
        AccountWizardController controller;
        AccountSetupTab tab(&controller);
        QCOMPARE(tab.findChildren<QAction *>(u"showPassword"_s).size(), 3);
    }

    void testFileMenuLogsOutOnlyTheSelectedAccount()
    {
        const auto addAccount = [](const QString &user) {
            auto account = Account::create();
            account->setUrl(QUrl(u"https://cde.example"_s));
            account->setDavUser(user);
            account->setCredentials(new FakeCredentials{new FakeQNAM({})});
            return QPointer<AccountState>(AccountManager::instance()->addAccount(account));
        };
        const auto fileAction = [](MainWindow &window, const QString &text) -> QAction * {
            for (auto *menu : window.menuBar()->findChildren<QMenu *>()) {
                for (auto *action : menu->actions()) {
                    if (action->text() == text) {
                        return action;
                    }
                }
            }
            return nullptr;
        };
        // Answers the question of the account panel, the next time it is asked, with the button of @p role.
        const auto answerNext = [](QMessageBox::ButtonRole role) {
            QTimer::singleShot(0, [role] {
                for (auto *widget : QApplication::topLevelWidgets()) {
                    if (auto *box = qobject_cast<QMessageBox *>(widget); box && box->isVisible()) {
                        for (auto *button : box->buttons()) {
                            if (box->buttonRole(button) == role) {
                                button->click();
                                return;
                            }
                        }
                    }
                }
            });
        };

        MainWindow window;
        auto *logOut = fileAction(window, u"Log out"_s);
        QVERIFY(logOut);
        const auto others = AccountManager::instance()->accounts().size(); // accounts other tests leave behind
        QCOMPARE(logOut->isEnabled(), others > 0); // nothing to log out of without an account
        QVERIFY(logOut->shortcut().isEmpty()); // removing the account is not for a key combination

        auto ana = addAccount(u"ana"_s);
        auto bea = addAccount(u"bea"_s);
        const auto removeAccounts = qScopeGuard([ana, bea] {
            for (const auto &state : {ana, bea}) {
                if (state) {
                    AccountManager::instance()->deleteAccount(state);
                }
            }
        });
        QVERIFY(logOut->isEnabled());
        auto *panel = window.findChild<AccountPanel *>();
        QVERIFY(panel);
        panel->selectAccount(bea);
        QCOMPARE(panel->currentAccount(), bea.data());

        // «Cancel» keeps every account.
        answerNext(QMessageBox::RejectRole);
        logOut->trigger();
        QCOMPARE(AccountManager::instance()->accounts().size(), others + 2);
        QVERIFY(bea);

        // «Log out» removes the account selected in the panel, and only that one.
        answerNext(QMessageBox::AcceptRole);
        logOut->trigger();
        QCOMPARE(AccountManager::instance()->accounts().size(), others + 1);
        QTRY_VERIFY(!bea); // let go once the jobs on their way are done: nothing keeps it
        QVERIFY(ana);
        QVERIFY(AccountManager::instance()->accounts().contains(AccountStatePtr(ana.data())));
        QVERIFY(panel->currentAccount());
        QVERIFY(logOut->isEnabled());
    }

    void testRemovedAccountIsLetGo()
    {
        // The model of users of the tray keeps a reference to every account; removed from the window, the account
        // must not live on in it, checking the connection every 32 s and asking for credentials it no longer has.
        auto *users = UserModel::instance();
        Q_EMIT AccountManager::instance()->accountListInitialized(); // as at start-up: from now on it follows the accounts
        const auto before = users->rowCount();
        auto account = Account::create();
        account->setUrl(QUrl(u"https://cde.example"_s));
        account->setDavUser(u"ana"_s);
        account->setCredentials(new FakeCredentials{new FakeQNAM({})});
        auto *state = AccountManager::instance()->addAccount(account);
        QCOMPARE(users->rowCount(), before + 1);
        QPointer<AccountState> gone = state;
        AccountManager::instance()->deleteAccount(state);
        QCOMPARE(users->rowCount(), before);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(gone.isNull());
    }

    void testAddingAnAccountDoesNotOpenTheTrayPopup()
    {
        // Nextcloud opened its account popup next to the tray icon after every account added. The main window took
        // its place: it opens when the wizard finishes, and the popup must stay closed.
        auto *tray = Systray::instance();
        QSignalSpy opened(tray, &Systray::isOpenChanged);
        QSignalSpy settings(tray, &Systray::openSettings);
        auto account = Account::create();
        account->setUrl(QUrl(u"https://cde.example"_s));
        account->setDavUser(u"ana"_s);
        account->setCredentials(new FakeCredentials{new FakeQNAM({})});
        auto *state = AccountManager::instance()->addAccount(account);
        QVERIFY(!tray->isOpen());
        QCOMPARE(opened.count(), 0);
        QCOMPARE(settings.count(), 0);
        AccountManager::instance()->deleteAccount(state);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }

    void testChosenProjectIsKeptOnThisComputer()
    {
        // A project chosen is wanted on this computer: once its folder exists it is fixed «always local», so its files
        // download without anyone opening them. Decided once per project: what the person frees afterwards stays free,
        // and a project that leaves is decided again when it comes back.
        FakeFolder fakeFolder{FileInfo{}};
        auto definition = folderDefinition(fakeFolder.localPath());
        definition.virtualFilesMode = Vfs::WithSuffix;
        auto *folder = FolderMan::instance()->addFolder(&fakeFolder.accountState(), definition);
        QVERIFY(folder);
        QVERIFY(folder->virtualFilesEnabled());
        FolderMan::instance()->setSyncEnabled(false); // the folder is scheduled below; it must not sync in the test
        const auto cleanUp = qScopeGuard([folder] {
            FolderMan::instance()->removeFolder(folder);
            FolderMan::instance()->setSyncEnabled(true);
        });
        const auto path = MainWindowUtils::projectsCachePath(ConfigFile().configPath(), fakeFolder.account()->userIdAtHostWithPort());
        const auto dropKeptList = qScopeGuard([path] {
            QFile::remove(path);
        });
        QVERIFY(MainWindowUtils::saveJsonArray(path, sample())); // 1 «Obra norte» and 2 «Planos» chosen
        QVERIFY(QDir(folder->path()).mkpath(u"Obra norte"_s)); // created by an earlier run; «Planos» not yet
        auto *journal = folder->journalDb();
        journal->keyValueStoreSet(u"cmdc_choice_applied"_s, 1); // this computer applied a choice already
        const auto pinOf = [journal](const QString &name) {
            const auto pin = journal->internalPinStates().rawForPath(name.toUtf8());
            return pin ? *pin : PinState::Unspecified;
        };
        const auto decided = [journal](const QString &name) {
            return journal->keyValueStoreGetInt(u"cmdc_kept_on_pc/"_s + name, 0) == 1;
        };

        ProjectsTab tab;
        tab.setAccount(&fakeFolder.accountState());
        tab.show();
        QVERIFY(tab.projectsModel()->isSaved(1));
        QCOMPARE(pinOf(u"Obra norte"_s), PinState::AlwaysLocal);
        QVERIFY(decided(u"Obra norte"_s));
        QCOMPARE(pinOf(u"Planos"_s), PinState::Inherited); // not created yet
        QVERIFY(!decided(u"Planos"_s));
        QCOMPARE(pinOf(u"Hospital"_s), PinState::Inherited); // not chosen

        // The run created «Planos»: kept at its end.
        QVERIFY(QDir(folder->path()).mkpath(u"Planos"_s));
        Q_EMIT folder->syncEngine().finished(true);
        QCOMPARE(pinOf(u"Planos"_s), PinState::AlwaysLocal);
        QVERIFY(decided(u"Planos"_s));

        // Freed by the person («Free up local space» in the Explorer): it stays free at the end of the next run.
        QVERIFY(folder->vfs().setPinState(u"Obra norte"_s, PinState::OnlineOnly));
        Q_EMIT folder->syncEngine().finished(true);
        QCOMPARE(pinOf(u"Obra norte"_s), PinState::OnlineOnly);

        // «Obra norte» leaves this computer: decided again when it comes back; «Planos» keeps its decision.
        auto left = sample();
        left[0] = project(1, u"Obra norte"_s, 0, false, 4000);
        QVERIFY(MainWindowUtils::saveJsonArray(path, left));
        ProjectsTab other;
        other.setAccount(&fakeFolder.accountState());
        other.show();
        QVERIFY(!other.projectsModel()->isSaved(1));
        QVERIFY(!decided(u"Obra norte"_s));
        QVERIFY(decided(u"Planos"_s));
    }

    void testKeptProjectDownloadsAndWaitsForTheServer()
    {
        // What the window relies on, from the sync engine of Nextcloud: a folder fixed «always local» downloads its
        // placeholders and what comes later; without server the run fails and nothing is lost; back, it downloads.
        FakeFolder fakeFolder{FileInfo{}};
        auto vfs = QSharedPointer<Vfs>(createVfsFromPlugin(Vfs::WithSuffix).release());
        QVERIFY(vfs);
        fakeFolder.switchToVfs(vfs);
        fakeFolder.syncJournal().internalPinStates().setForPath("", PinState::Unspecified);
        fakeFolder.remoteModifier().mkdir(u"Obra norte"_s);
        fakeFolder.remoteModifier().insert(u"Obra norte/a.dwg"_s, 300);
        QVERIFY(fakeFolder.syncOnce());
        QVERIFY(fakeFolder.currentLocalState().find("Obra norte/a.dwg" APPLICATION_DOTVIRTUALFILE_SUFFIX)); // only in the cloud
        QVERIFY(!fakeFolder.currentLocalState().find(u"Obra norte/a.dwg"_s));

        QVERIFY(vfs->setPinState(u"Obra norte"_s, PinState::AlwaysLocal));
        // The server does not answer: the run fails, the placeholder stays, nothing is lost.
        fakeFolder.setServerOverride([&fakeFolder](QNetworkAccessManager::Operation op, const QNetworkRequest &request, QIODevice *) -> QNetworkReply * {
            return new FakeErrorReply(op, request, fakeFolder.account()->networkAccessManager(), 500);
        });
        QVERIFY(!fakeFolder.syncOnce());
        QVERIFY(fakeFolder.currentLocalState().find("Obra norte/a.dwg" APPLICATION_DOTVIRTUALFILE_SUFFIX));
        QVERIFY(!fakeFolder.currentLocalState().find(u"Obra norte/a.dwg"_s));

        // Back: the placeholder downloads, and a file that comes later downloads at once, without a placeholder.
        fakeFolder.setServerOverride(nullptr);
        fakeFolder.remoteModifier().insert(u"Obra norte/b.dwg"_s, 200);
        QVERIFY(fakeFolder.syncOnce());
        const auto *a = fakeFolder.currentLocalState().find(u"Obra norte/a.dwg"_s);
        QVERIFY(a);
        QCOMPARE(a->size, 300);
        QVERIFY(!fakeFolder.currentLocalState().find("Obra norte/a.dwg" APPLICATION_DOTVIRTUALFILE_SUFFIX));
        QVERIFY(fakeFolder.currentLocalState().find(u"Obra norte/b.dwg"_s));
        QVERIFY(!fakeFolder.currentLocalState().find("Obra norte/b.dwg" APPLICATION_DOTVIRTUALFILE_SUFFIX));

        // Freed: placeholders again, the files stay in the cloud.
        QVERIFY(vfs->setPinState(u"Obra norte"_s, PinState::OnlineOnly));
        QVERIFY(fakeFolder.syncOnce());
        QVERIFY(fakeFolder.currentLocalState().find("Obra norte/a.dwg" APPLICATION_DOTVIRTUALFILE_SUFFIX));
        QVERIFY(!fakeFolder.currentLocalState().find(u"Obra norte/a.dwg"_s));
        QVERIFY(fakeFolder.currentRemoteState().find(u"Obra norte/a.dwg"_s));
    }

    void testDownloadOfAPlaceholderCountsBytesForTheFileAndTheProject()
    {
        // The two bars: the file's by its own bytes, the project's by every file's bytes; a placeholder weighs nothing.
        ProjectSyncTracker tracker;
        auto hydrate = item(u"Obra norte/a.dwg"_s, SyncFileItem::Down, 300, ItemTypeVirtualFileDownload);
        hydrate->_instruction = CSYNC_INSTRUCTION_SYNC;
        auto placeholder = item(u"Obra norte/b.dwg"_s, SyncFileItem::Down, 500, ItemTypeVirtualFile);
        tracker.addPending({hydrate, placeholder});
        QCOMPARE(tracker.transfers().value(u"Obra norte"_s).downBytes, 300);
        QCOMPARE(tracker.transfers().value(u"Obra norte"_s).runItems, 2);

        ProgressInfo info;
        info.adjustTotalsForFile(*hydrate);
        info.setProgressItem(*hydrate, 150);
        tracker.progress(info);
        const auto file = tracker.transferUnder(u"Obra norte/a.dwg"_s);
        QCOMPARE(file.movingBytes, 150);
        const auto half = ProjectsModel::progressOf(file);
        QVERIFY(half > 0.0 && half < 100.0);
        QVERIFY(ProjectsModel::progressOf(tracker.transferUnder(u"Obra norte"_s)) < half); // the placeholder still to do

        tracker.complete(hydrate);
        QCOMPARE(ProjectsModel::progressOf(tracker.transferUnder(u"Obra norte/a.dwg"_s)), 100.0);
        QVERIFY(ProjectsModel::progressOf(tracker.transferUnder(u"Obra norte"_s)) < 100.0);
        tracker.complete(placeholder);
        QCOMPARE(ProjectsModel::progressOf(tracker.transferUnder(u"Obra norte"_s)), 100.0);
    }

    void testFolderStepSaysThatTheFolderHasContent()
    {
        // A folder that already has files is kept and said, in the folder step, as a notice and not as an error.
        const auto restore = plainWizardTheme();
        AccountWizardController controller;
        AccountSetupTab tab(&controller);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkpath(u"CMEDUCATIVA CONSTRUCTORA"_s));
        AccountWizardControllerTestAccess::setLocalSyncFolderPicker(controller, [&dir](const QString &, const QString &, const auto &completion) {
            completion(dir.path(), QByteArray());
        });
        AccountWizardControllerTestAccess::setCurrentStep(controller, AccountWizardController::SyncOptionsStep);
        controller.chooseLocalSyncFolder();

        QLabel *notice = nullptr;
        for (auto *label : tab.findChildren<QLabel *>()) {
            if (label->text().startsWith(u"This folder already has files"_s)) {
                notice = label;
            }
        }
        QVERIFY(notice);
        QVERIFY(notice->isVisibleTo(&tab));
        QVERIFY(controller.localSyncFolderError().isEmpty());
        for (auto *label : tab.findChildren<QLabel *>()) { // and the error of Nextcloud is nowhere
            QVERIFY2(!label->text().startsWith(u"Please choose an empty"_s), qPrintable(label->text()));
        }
        QVERIFY(controller.localSyncFolderHasContent());
    }

    void testFolderWithContentIsMergedWithTheCde()
    {
        // What the notice promises, from the sync engine of Nextcloud: the files already in the folder are kept and
        // compared with the CDE. The same: in sync, nothing transferred. Only here: uploaded with its project. Changed
        // in both places: the CDE's stays, this computer's becomes a conflict copy, and the copy goes to the CDE too, so
        // both sides have both. In a project not chosen: kept here, neither uploaded nor removed.
        FakeFolder fakeFolder{FileInfo{}};
        auto gets = QStringList();
        fakeFolder.setServerOverride([&gets](QNetworkAccessManager::Operation op, const QNetworkRequest &request, QIODevice *) -> QNetworkReply * {
            if (op == QNetworkAccessManager::GetOperation) {
                gets.append(request.url().fileName());
            }
            return nullptr;
        });
        auto &local = fakeFolder.localModifier();
        auto &remote = fakeFolder.remoteModifier();
        auto mtime = QDateTime::currentDateTimeUtc().addDays(-4);
        mtime.setMSecsSinceEpoch(mtime.toMSecsSinceEpoch() / 1000 * 1000);

        local.mkdir(u"Obra norte"_s);
        remote.mkdir(u"Obra norte"_s);
        local.insert(u"Obra norte/igual.dwg"_s, 64, 'W');
        remote.insert(u"Obra norte/igual.dwg"_s, 64, 'W');
        local.setModTime(u"Obra norte/igual.dwg"_s, mtime);
        remote.setModTime(u"Obra norte/igual.dwg"_s, mtime);
        remote.find(u"Obra norte/igual.dwg"_s)->checksums = "SHA1:" + QCryptographicHash::hash(QByteArray(64, 'W'), QCryptographicHash::Sha1).toHex();
        local.insert(u"Obra norte/solo_aqui.dwg"_s, 64, 'A');
        remote.insert(u"Obra norte/solo_cde.dwg"_s, 64, 'C');
        local.insert(u"Obra norte/distinto.dwg"_s, 64, 'L');
        remote.insert(u"Obra norte/distinto.dwg"_s, 64, 'R');
        local.setModTime(u"Obra norte/distinto.dwg"_s, mtime);
        remote.setModTime(u"Obra norte/distinto.dwg"_s, mtime.addDays(1));
        local.mkdir(u"Hospital"_s);
        local.insert(u"Hospital/mio.dwg"_s, 64, 'H');
        fakeFolder.syncJournal().setSelectiveSyncList(SyncJournalDb::SelectiveSyncBlackList, {u"Hospital/"_s});

        QVERIFY(fakeFolder.syncOnce());
        auto localState = fakeFolder.currentLocalState();
        auto remoteState = fakeFolder.currentRemoteState();
        QVERIFY(!gets.contains(u"igual.dwg"_s)); // the same: nothing transferred
        QVERIFY(remoteState.find(u"Obra norte/solo_aqui.dwg"_s)); // only here: uploaded
        QVERIFY(localState.find(u"Obra norte/solo_cde.dwg"_s)); // only in the CDE: downloaded
        const auto *distinto = localState.find(u"Obra norte/distinto.dwg"_s);
        QVERIFY(distinto);
        QCOMPARE(distinto->contentChar, 'R'); // the CDE's stays
        const auto *localCopy = findConflict(localState, u"Obra norte/distinto.dwg"_s);
        QVERIFY(localCopy); // this computer's: a conflict copy
        QCOMPARE(localCopy->contentChar, 'L');
        QVERIFY(findConflict(remoteState, u"Obra norte/distinto.dwg"_s)); // and in the CDE too
        QVERIFY(localState.find(u"Hospital/mio.dwg"_s)); // not chosen: kept here
        QVERIFY(!remoteState.find(u"Hospital"_s)); // and not uploaded
    }

    void testTimeTextShowsLocalTime()
    {
        const auto local = QDateTime(QDate::currentDate(), QTime(12, 34));
        // A sync result keeps its time in UTC: it reads as the time of this computer.
        QCOMPARE(MainWindowUtils::timeText(local.toUTC()), MainWindowUtils::timeText(local));
        QVERIFY(MainWindowUtils::timeText(local).endsWith(u"12:34"_s));
        const auto older = QDateTime(QDate(2020, 5, 6), QTime(7, 8));
        QCOMPARE(MainWindowUtils::timeText(older.toUTC()), u"06/05/2020 07:08"_s);
    }

    void testSizeTextUsesSpanishDecimals()
    {
        QCOMPARE(MainWindowUtils::sizeText(1500000000), u"1,5 GB"_s);
        QCOMPARE(MainWindowUtils::sizeText(25000000000), u"25 GB"_s);
        QCOMPARE(MainWindowUtils::sizeText(3400000), u"3 MB"_s);
        QCOMPARE(MainWindowUtils::sizeText(0), u"0 KB"_s);
    }
};

QTEST_MAIN(TestMainWindow)
#include "testmainwindow.moc"
