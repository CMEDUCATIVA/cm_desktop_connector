/*
 * SPDX-FileCopyrightText: 2018 Nextcloud GmbH and Nextcloud contributors
 * SPDX-FileCopyrightText: 2012 ownCloud GmbH
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef OWNCLOUDSETUPWIZARD_H
#define OWNCLOUDSETUPWIZARD_H

#include <QObject>
#include <QWidget>
#include <QPointer>
#include <QUrl>

class QQuickWindow;

namespace OCC {

class AccountWizardController;

/**
 * @brief The OwncloudSetupWizard class
 * @ingroup gui
 */
class OwncloudSetupWizard : public QObject
{
    Q_OBJECT
public:
    /** Run the wizard */
    static void runWizard(QObject *obj, const char *amember, QWidget *parent = nullptr, bool forceRestart = false);
    static void runWizardForLoginFlow(QObject *obj, const char *amember, const QUrl &serverUrl, QWidget *parent = nullptr);
    static bool bringWizardToFrontIfVisible();
    /**
     * Starts the wizard without a window of its own, for a page that shows it (the «New account» tab of the main
     * window, UI-87), and returns its controller. While such a wizard is open, it is returned again instead of being
     * restarted, unless @p loginFlowServerUrl asks for the login flow of a server. Returns nullptr when the login flow
     * cannot start. The controller is deleted when the wizard finishes.
     */
    static AccountWizardController *runInPage(QObject *obj, const char *amember, const QUrl &loginFlowServerUrl = {});

Q_SIGNALS:
    // overall dialog close signal.
    void ownCloudWizardDone(int);

private:
    explicit OwncloudSetupWizard(QObject *parent = nullptr);
    ~OwncloudSetupWizard() override;
    bool startQmlWizard();
    bool startQmlWizardForLoginFlow(const QUrl &serverUrl);
    void finish(int result);
    void finishForClosedWindow();

    AccountWizardController *_qmlController = nullptr;
    QPointer<QQuickWindow> _qmlWizardWindow;
    bool _finished = false;
};
}

#endif // OWNCLOUDSETUPWIZARD_H
