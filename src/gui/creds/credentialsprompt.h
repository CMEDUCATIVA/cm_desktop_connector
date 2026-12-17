/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

namespace OCC
{

class Account;
class HttpCredentialsGui;
class WebFlowCredentials;

/**
 * @brief Asks the user for the credentials of an account in place of the dialogs of the credentials classes.
 *
 * CM Desktop Connector registers one so that a logged-out account, or a session the CDE no longer accepts, is signed
 * in again in the body of the main window (UI-87) instead of in the password dialog of HttpCredentialsGui or the
 * browser window of WebFlowCredentials. Those classes ask the current prompt first; when there is none, or it
 * declines, they open their own dialog as before.
 *
 * The prompt answers later through HttpCredentialsGui::setPasswordFromUser() or
 * WebFlowCredentials::setCredentialsFromUser(), or gives up with giveUpAsking().
 */
class CredentialsPrompt
{
public:
    virtual ~CredentialsPrompt() = default;

    /** Asks the password of @p account for @p credentials. False lets the credentials open their dialog. */
    virtual bool askPassword(Account *account, HttpCredentialsGui *credentials) = 0;
    /** Asks a sign-in in the browser to @p account for @p credentials. False lets the credentials open their window. */
    virtual bool askBrowserSignIn(Account *account, WebFlowCredentials *credentials) = 0;

    [[nodiscard]] static CredentialsPrompt *current();
    /** The prompt the credentials classes ask from now on; nullptr goes back to their dialogs. Not owned. */
    static void setCurrent(CredentialsPrompt *prompt);
};

} // namespace OCC
