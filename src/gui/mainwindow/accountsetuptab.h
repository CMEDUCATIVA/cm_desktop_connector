/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QPointer>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QRadioButton;
class QSpinBox;
class QStackedWidget;

namespace OCC
{

class AccountWizardController;

/**
 * @brief The «New account» tab of the main window (UI-87): the account wizard inside the window body.
 *
 * Three steps, named in the footer («Step 1 of 3 · Server»): the address of the CDE, with the proxy and the client
 * certificate under «Advanced options»; the sign-in in the browser (or a user and password when the server asks for
 * them); the folder of the projects and the options of the computer. «Back» and the button of the step are at the
 * bottom right.
 *
 * The page only shows the state of the AccountWizardController and passes the user's input to it: the controller does
 * the work and reports the end with its finished() signal. The page does not own it.
 */
class AccountSetupTab : public QWidget
{
    Q_OBJECT

public:
    /** The number of the step (1 to 3) that @p step of the controller is part of. */
    [[nodiscard]] static int stepNumber(int step);

    explicit AccountSetupTab(AccountWizardController *controller, QWidget *parent = nullptr);

    [[nodiscard]] AccountWizardController *controller() const;
    /** «Step 2 of 3 · Sign in». */
    [[nodiscard]] QString stepText() const;

private:
    [[nodiscard]] QWidget *serverPage();
    [[nodiscard]] QWidget *browserPage();
    [[nodiscard]] QWidget *basicAuthPage();
    [[nodiscard]] QWidget *folderPage();
    void refresh();
    void refreshProxy();
    void refreshFolder();
    void primaryClicked();
    void showAdvanced(bool shown);
    void askAboutSecureConnection(const QString &host, bool retryHttpOnly);

    QPointer<AccountWizardController> _controller;
    QStackedWidget *_pages = nullptr;
    QWidget *_server = nullptr;
    QWidget *_browser = nullptr;
    QWidget *_basic = nullptr;
    QWidget *_folder = nullptr;

    QLineEdit *_serverUrl = nullptr;
    QComboBox *_serverChoice = nullptr;
    QLabel *_advancedLink = nullptr;
    QWidget *_advanced = nullptr;
    QGroupBox *_proxyBox = nullptr;
    QRadioButton *_proxySystem = nullptr;
    QRadioButton *_proxyNone = nullptr;
    QRadioButton *_proxyManual = nullptr;
    QWidget *_proxyManualFields = nullptr;
    QComboBox *_proxyType = nullptr;
    QLineEdit *_proxyHost = nullptr;
    QSpinBox *_proxyPort = nullptr;
    QCheckBox *_proxyAuth = nullptr;
    QLineEdit *_proxyUser = nullptr;
    QLineEdit *_proxyPassword = nullptr;
    QLabel *_proxyLocalhost = nullptr;
    QLineEdit *_certificatePath = nullptr;
    QLineEdit *_certificatePassword = nullptr;
    QPushButton *_certificateUse = nullptr;
    QLabel *_certificateError = nullptr;

    QLabel *_basicTitle = nullptr;
    QLabel *_basicDescription = nullptr;
    QLineEdit *_basicUser = nullptr;
    QLineEdit *_basicPassword = nullptr;

    QLineEdit *_folderPath = nullptr;
    QLabel *_folderSpace = nullptr;
    QLabel *_folderError = nullptr;
    QLabel *_folderNotice = nullptr; // the folder already has files: kept and merged
    QCheckBox *_launchOnStartup = nullptr;
    QCheckBox *_explorerPane = nullptr;
    QCheckBox *_askLarge = nullptr;
    QSpinBox *_largeMb = nullptr;
    QCheckBox *_askExternal = nullptr;

    QLabel *_status = nullptr;
    QProgressBar *_busy = nullptr;
    QLabel *_error = nullptr;
    QLabel *_step = nullptr;
    QPushButton *_back = nullptr;
    QPushButton *_primary = nullptr;
};

} // namespace OCC
