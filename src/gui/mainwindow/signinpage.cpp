/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "signinpage.h"
#include "account.h"
#include "accountstate.h"
#include "creds/httpcredentialsgui.h"
#include "creds/webflowcredentials.h"
#include "mainwindowmetrics.h"
#include "mainwindowutils.h"
#include "networkjobs.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace OCC
{

namespace Metrics = MainWindowMetrics;
using MainWindowUtils::errorLabel;
using MainWindowUtils::mutedLabel;
using MainWindowUtils::pageHeading;
using MainWindowUtils::passwordField;
using MainWindowUtils::showError;

SignInPage::SignInPage(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(Metrics::panelMargin, Metrics::setupTopMargin, Metrics::panelMargin, Metrics::panelMargin);
    auto *column = new QWidget(this);
    column->setFixedWidth(Metrics::setupColumnWidth);
    auto *columnLayout = new QVBoxLayout(column);
    columnLayout->setContentsMargins(0, 0, 0, 0);
    columnLayout->setSpacing(Metrics::setupSpacing);

    columnLayout->addWidget(pageHeading(u"person"_s, &_title, &_description));
    _user = new QLineEdit(column);
    _user->setReadOnly(true);
    _user->setPlaceholderText(tr("User"));
    _user->setAccessibleName(tr("User"));
    _password = passwordField(column);
    _password->setPlaceholderText(tr("Password"));
    _password->setAccessibleName(tr("Password"));
    connect(_password, &QLineEdit::returnPressed, this, &SignInPage::submit);
    _copyLink = mutedLabel(tr("<a href=\"copy\">Copy the link</a> if the browser did not open."), column);
    _copyLink->setAlignment(Qt::AlignHCenter);
    _copyLink->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
    connect(_copyLink, &QLabel::linkActivated, this, [this] {
        if (_flow) {
            _flow->copyLinkToClipboard();
        }
    });
    _status = mutedLabel({}, column);
    _status->setAlignment(Qt::AlignHCenter);
    _busyBar = new QProgressBar(column);
    _busyBar->setRange(0, 0); // no total: it only shows that something is under way
    _busyBar->setTextVisible(false);
    _busyBar->setFixedHeight(Metrics::setupBusyHeight);
    _error = errorLabel(column);
    _primary = new QPushButton(column);
    _primary->setDefault(true);
    connect(_primary, &QPushButton::clicked, this, &SignInPage::submit);

    columnLayout->addWidget(_user);
    columnLayout->addWidget(_password);
    columnLayout->addWidget(_copyLink);
    columnLayout->addWidget(_status);
    columnLayout->addWidget(_busyBar);
    columnLayout->addWidget(_error);
    columnLayout->addWidget(_primary, 0, Qt::AlignRight);
    columnLayout->addStretch();
    layout->addStretch();
    layout->addWidget(column);
    layout->addStretch();
    refresh();
}

SignInPage::~SignInPage()
{
    giveUpRequests();
}

void SignInPage::setAccount(AccountState *account)
{
    if (_account == account) {
        return;
    }
    giveUpRequests();
    if (_account) {
        disconnect(_account, nullptr, this, nullptr);
    }
    _account = account;
    _mode = Mode::Password;
    _pendingPassword.clear();
    _password->clear();
    _delivered = false;
    _busy = false;
    _waitingForBrowser = false;
    showError(_error, {});
    if (_account) {
        connect(_account, &AccountState::stateChanged, this, [this](AccountState::State state) {
            if (state == AccountState::Connected) {
                _pendingPassword.clear();
                _password->clear();
                _delivered = false;
            }
            if (state == AccountState::Connected || state == AccountState::SignedOut) {
                _busy = false;
                _waitingForBrowser = false;
            }
            refresh();
        });
    }
    refresh();
}

AccountState *SignInPage::account() const
{
    return _account;
}

void SignInPage::askPassword(HttpCredentialsGui *credentials)
{
    giveUpRequests(); // of another kind, if any
    _mode = Mode::Password;
    _passwordRequest = credentials;
    if (!_pendingPassword.isEmpty()) {
        deliverPassword();
        return;
    }
    if (_delivered) {
        _delivered = false;
        showError(_error, tr("The CDE did not accept the user or password."));
    }
    setBusy(false, {});
    focusInput();
}

void SignInPage::askBrowserSignIn(WebFlowCredentials *credentials)
{
    if (_browserRequest == credentials && (_authType || _flow)) {
        return; // already being answered
    }
    giveUpRequests();
    _browserRequest = credentials;
    if (!_account) {
        return;
    }
    // The form the new account would show for this CDE: a user and password, or the browser.
    setBusy(true, tr("Connecting to the CDE…"));
    _authType = new DetermineAuthTypeJob(_account->account(), this);
    connect(_authType, &DetermineAuthTypeJob::authType, this, [this, credentials](DetermineAuthTypeJob::AuthType type) {
        if (_browserRequest != credentials) {
            return; // given up meanwhile
        }
        _authType = nullptr;
        if (type == DetermineAuthTypeJob::LoginFlowV2) {
            _mode = Mode::Browser;
            _pendingPassword.clear();
            setBusy(false, {});
            focusInput();
            return;
        }
        _mode = Mode::Password;
        if (!_pendingPassword.isEmpty()) {
            deliverPassword();
            return;
        }
        if (_delivered) {
            _delivered = false;
            showError(_error, tr("The CDE did not accept the user or password."));
        }
        setBusy(false, {});
        focusInput();
    });
    _authType->start();
}

void SignInPage::focusInput()
{
    if (_mode == Mode::Browser) {
        _primary->setFocus();
    } else {
        _password->setFocus();
    }
}

void SignInPage::submit()
{
    if (!_account || !_primary->isEnabled()) {
        return;
    }
    showError(_error, {});
    if (_mode == Mode::Browser) {
        if (_flow) {
            _flow->openBrowser();
        } else if (_browserRequest) {
            startFlow();
        } else if (_account->isSignedOut()) {
            setBusy(true, tr("Connecting to the CDE…"));
            _account->signIn(); // the credentials ask here
        }
        return;
    }
    const auto password = _password->text();
    if (password.isEmpty()) {
        showError(_error, tr("Type the password."));
        _password->setFocus();
        return;
    }
    _pendingPassword = password;
    setBusy(true, tr("Checking the password…"));
    if (_passwordRequest || _browserRequest) {
        deliverPassword();
    } else if (_account->isSignedOut()) {
        _account->account()->resetRejectedCertificates();
        _account->signIn(); // the credentials ask here, and the password goes at once
    }
}

void SignInPage::deliverPassword()
{
    const auto password = std::exchange(_pendingPassword, {});
    _delivered = true;
    setBusy(true, tr("Checking the password…"));
    if (auto *request = _passwordRequest.data()) {
        _passwordRequest = nullptr;
        request->setPasswordFromUser(password);
    } else if (auto *request = _browserRequest.data()) {
        _browserRequest = nullptr;
        request->setCredentialsFromUser(_user->text(), password);
    }
    // Logged out by the user, or by the CDE refusing a request meanwhile: the account only reconnects on signIn().
    if (_account && _account->isSignedOut()) {
        _account->signIn();
    }
}

void SignInPage::startFlow()
{
    _flow = std::make_unique<Flow2Auth>(_account->account().data(), this);
    // Queued: the flow must not be deleted from inside its own signal.
    connect(_flow.get(), &Flow2Auth::result, this, &SignInPage::onFlowResult, Qt::QueuedConnection);
    connect(_flow.get(), &Flow2Auth::statusChanged, this, [this](Flow2Auth::PollStatus status) {
        onFlowStatus(status);
    });
    _flow->start(); // fetches a token and opens the browser
}

void SignInPage::giveUpRequests()
{
    _flow.reset();
    if (_authType) {
        _authType->deleteLater();
        _authType = nullptr;
    }
    if (auto *request = _passwordRequest.data()) {
        _passwordRequest = nullptr;
        request->giveUpAsking();
    }
    if (auto *request = _browserRequest.data()) {
        _browserRequest = nullptr;
        request->giveUpAsking();
    }
}

void SignInPage::onFlowResult(Flow2Auth::Result result, const QString &errorString, const QString &user, const QString &appPassword)
{
    switch (result) {
    case Flow2Auth::NotSupported:
        showError(_error, tr("The browser could not be opened: copy the link and open it yourself."));
        break;
    case Flow2Auth::Error:
        _waitingForBrowser = false;
        setBusy(false, {});
        showError(_error, errorString);
        break;
    case Flow2Auth::LoggedIn:
        _waitingForBrowser = false;
        _flow.release()->deleteLater();
        _delivered = true;
        setBusy(true, tr("Connecting to the CDE…"));
        if (auto *request = _browserRequest.data()) {
            _browserRequest = nullptr;
            request->setCredentialsFromUser(user, appPassword);
        }
        if (_account && _account->isSignedOut()) {
            _account->signIn();
        }
        break;
    }
}

void SignInPage::onFlowStatus(Flow2Auth::PollStatus status)
{
    switch (status) {
    case Flow2Auth::statusPollCountdown:
    case Flow2Auth::statusPollNow:
        _waitingForBrowser = true;
        setBusy(false, tr("Waiting for you to sign in in the browser…"));
        break;
    case Flow2Auth::statusFetchToken:
        _waitingForBrowser = false;
        setBusy(true, tr("Connecting to the CDE…"));
        break;
    case Flow2Auth::statusCopyLinkToClipboard:
        _waitingForBrowser = true;
        setBusy(false, tr("Link copied."));
        break;
    }
}

void SignInPage::setBusy(bool busy, const QString &status)
{
    _busy = busy;
    _status->setText(status);
    refresh();
}

void SignInPage::refresh()
{
    const auto browser = _mode == Mode::Browser;
    const auto signedOut = _account && _account->isSignedOut();
    _title->setText(signedOut ? tr("Session closed") : tr("Sign in again"));
    _description->setText(browser ? tr("Your browser opens the page of the CDE. Sign in there and come back here.")
                                  : tr("Type the password of your user in the CDE."));
    if (_account) {
        const auto *credentials = _account->account()->credentials();
        const auto user = credentials && !credentials->user().isEmpty() ? credentials->user() : _account->account()->davUser();
        _user->setText(user);
    } else {
        _user->clear();
    }
    _user->setVisible(!browser);
    _password->setVisible(!browser);
    _password->setEnabled(!_busy);
    _copyLink->setVisible(browser && _flow);
    _primary->setText(browser ? tr("Open the browser") : tr("Sign in"));
    _primary->setEnabled(_account && !_busy);
    _status->setVisible((_busy || _waitingForBrowser) && !_status->text().isEmpty());
    _busyBar->setVisible(_busy || _waitingForBrowser);
}

} // namespace OCC
