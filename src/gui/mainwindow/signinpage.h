/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "creds/flow2auth.h"

#include <QPointer>
#include <QWidget>

#include <memory>

class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;

namespace OCC
{

class AccountState;
class DetermineAuthTypeJob;
class HttpCredentialsGui;
class WebFlowCredentials;

/**
 * @brief The body of the main window while the current account is logged out or the CDE asks for its credentials
 * (UI-87).
 *
 * The same form as the sign-in step of the new account, in the same place: the user and password of the account, or
 * «Open the browser» when the CDE signs in that way. The credentials classes ask here, through the CredentialsPrompt
 * of the window, instead of opening their dialog or browser window; what the user types goes back to them and the
 * account reconnects on its own.
 *
 * The form is chosen as the new account does it, with DetermineAuthTypeJob: a CDE that takes a user and password
 * gets the password form even though Nextcloud keeps every account as «webflow» credentials once it is saved. The
 * browser is only opened when the user asks for it.
 *
 * A password typed before the credentials ask for it (the account was logged out by the user) is kept and given as
 * soon as they do. Asked again after giving one means the CDE did not accept it.
 */
class SignInPage : public QWidget
{
    Q_OBJECT

public:
    explicit SignInPage(QWidget *parent = nullptr);
    ~SignInPage() override;

    /** The account to sign in; nullptr clears the page. A request still waiting for another account is given up. */
    void setAccount(AccountState *account);
    [[nodiscard]] AccountState *account() const;

    /** @p credentials of the account want a password: a password typed already goes at once. */
    void askPassword(HttpCredentialsGui *credentials);
    /** @p credentials of the account want to sign in again: the CDE says whether with a password or in the browser. */
    void askBrowserSignIn(WebFlowCredentials *credentials);
    void focusInput();

private:
    enum class Mode {
        Password,
        Browser,
    };

    /** The button: signs the account in with the password, or opens the browser. */
    void submit();
    void deliverPassword();
    void startFlow();
    void giveUpRequests();
    void refresh();
    void setBusy(bool busy, const QString &status);
    void onFlowResult(OCC::Flow2Auth::Result result, const QString &errorString, const QString &user, const QString &appPassword);
    void onFlowStatus(OCC::Flow2Auth::PollStatus status);

    QPointer<AccountState> _account;
    QPointer<HttpCredentialsGui> _passwordRequest;
    QPointer<WebFlowCredentials> _browserRequest;
    QPointer<DetermineAuthTypeJob> _authType; // asks the CDE which form the browser request needs
    std::unique_ptr<Flow2Auth> _flow;
    Mode _mode = Mode::Password;
    QString _pendingPassword;
    bool _delivered = false; // a password was given; asked again means the CDE did not accept it
    bool _busy = false;
    bool _waitingForBrowser = false;

    QLabel *_title = nullptr;
    QLabel *_description = nullptr;
    QLineEdit *_user = nullptr;
    QLineEdit *_password = nullptr;
    QLabel *_copyLink = nullptr;
    QLabel *_status = nullptr;
    QProgressBar *_busyBar = nullptr;
    QLabel *_error = nullptr;
    QPushButton *_primary = nullptr;
};

} // namespace OCC
