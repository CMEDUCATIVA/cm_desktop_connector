/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "accountsetuptab.h"
#include "mainwindowmetrics.h"
#include "mainwindowutils.h"
#include "wizard/accountwizardcontroller.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace OCC
{

namespace Metrics = MainWindowMetrics;
using Controller = AccountWizardController;
using MainWindowUtils::errorLabel;
using MainWindowUtils::mutedLabel;
using MainWindowUtils::pageHeading;
using MainWindowUtils::passwordField;
using MainWindowUtils::setTextIfIdle;
using MainWindowUtils::showError;

namespace
{

// The proxy modes of the controller, in the order of its proxyMode property.
constexpr auto proxyModeNone = 0;
constexpr auto proxyModeSystem = 1;
constexpr auto proxyModeManual = 2;

} // namespace

int AccountSetupTab::stepNumber(int step)
{
    switch (step) {
    case Controller::ServerStep:
        return 1;
    case Controller::BrowserAuthStep:
    case Controller::BasicAuthStep:
        return 2;
    default:
        return 3;
    }
}

AccountSetupTab::AccountSetupTab(AccountWizardController *controller, QWidget *parent)
    : QWidget(parent)
    , _controller(controller)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *body = new QWidget(this);
    auto *bodyLayout = new QHBoxLayout(body);
    bodyLayout->setContentsMargins(Metrics::panelMargin, Metrics::setupTopMargin, Metrics::panelMargin, Metrics::panelMargin);
    auto *column = new QWidget(body);
    column->setFixedWidth(Metrics::setupColumnWidth);
    auto *columnLayout = new QVBoxLayout(column);
    columnLayout->setContentsMargins(0, 0, 0, 0);
    columnLayout->setSpacing(Metrics::setupSpacing);

    _pages = new QStackedWidget(column);
    _server = serverPage();
    _browser = browserPage();
    _basic = basicAuthPage();
    _folder = folderPage();
    for (auto *page : {_server, _browser, _basic, _folder}) {
        _pages->addWidget(page);
    }

    auto *statusRow = new QWidget(column);
    auto *statusLayout = new QVBoxLayout(statusRow);
    statusLayout->setContentsMargins(0, 0, 0, 0);
    _status = mutedLabel({}, statusRow);
    _status->setAlignment(Qt::AlignHCenter);
    _busy = new QProgressBar(statusRow);
    _busy->setRange(0, 0); // no total: it only shows that something is under way
    _busy->setTextVisible(false);
    _busy->setFixedHeight(Metrics::setupBusyHeight);
    statusLayout->addWidget(_status);
    statusLayout->addWidget(_busy);
    _error = errorLabel(column);

    columnLayout->addWidget(_pages);
    columnLayout->addWidget(statusRow);
    columnLayout->addWidget(_error);
    columnLayout->addStretch();
    bodyLayout->addStretch();
    bodyLayout->addWidget(column);
    bodyLayout->addStretch();

    auto *footer = new QWidget(this);
    footer->setObjectName(u"setupFooter"_s);
    footer->setStyleSheet(u"#setupFooter{background:#fafafa;border-top:1px solid #d9d9d9}"_s);
    auto *footerLayout = new QHBoxLayout(footer);
    footerLayout->setContentsMargins(Metrics::panelMargin, Metrics::panelSpacing, Metrics::panelMargin, Metrics::panelSpacing);
    _step = mutedLabel({}, footer);
    _back = new QPushButton(tr("Back"), footer);
    _primary = new QPushButton(footer);
    _primary->setDefault(true);
    footerLayout->addWidget(_step, 1);
    footerLayout->addWidget(_back);
    footerLayout->addWidget(_primary);

    layout->addWidget(body, 1);
    layout->addWidget(footer);

    connect(_back, &QPushButton::clicked, controller, &Controller::goBack);
    connect(_primary, &QPushButton::clicked, this, &AccountSetupTab::primaryClicked);

    connect(controller, &Controller::currentStepChanged, this, [this] {
        // The folder step offers only virtual files when it can (as the wizard window did when its page opened).
        if (_controller && _controller->currentStep() == Controller::SyncOptionsStep && _controller->canUseVirtualFiles()
            && _controller->syncMode() != Controller::VirtualFiles) {
            _controller->setSyncMode(Controller::VirtualFiles);
        }
        refresh();
    });
    for (const auto signal : {&Controller::serverUrlChanged,
                              &Controller::serverUrlEditableChanged,
                              &Controller::overrideServerSelectionChanged,
                              &Controller::busyChanged,
                              &Controller::authPollingChanged,
                              &Controller::errorTextChanged,
                              &Controller::authStatusTextChanged,
                              &Controller::basicAuthChanged,
                              &Controller::publicShareSetupChanged,
                              &Controller::canFinishChanged}) {
        connect(controller, signal, this, &AccountSetupTab::refresh);
    }
    connect(controller, &Controller::proxySettingsChanged, this, &AccountSetupTab::refreshProxy);
    connect(controller, &Controller::clientCertificateChanged, this, &AccountSetupTab::refreshProxy);
    for (const auto signal : {&Controller::localSyncFolderChanged,
                              &Controller::localSyncFolderErrorChanged,
                              &Controller::localSyncFolderHasContentChanged,
                              &Controller::localSyncFolderFreeSpaceChanged,
                              &Controller::localSyncFolderRequiredChanged,
                              &Controller::startupOptionsChanged,
                              &Controller::askBeforeLargeFoldersChanged,
                              &Controller::largeFolderThresholdMbChanged,
                              &Controller::askBeforeExternalStorageChanged}) {
        connect(controller, signal, this, &AccountSetupTab::refreshFolder);
    }
    connect(controller, &Controller::clientCertificateDialogRequested, this, [this] {
        showAdvanced(true);
        _certificatePath->setFocus();
    });
    connect(controller, &Controller::secureConnectionFailed, this, &AccountSetupTab::askAboutSecureConnection);

    refresh();
    refreshProxy();
    refreshFolder();

    if (controller->startLoginFlowAutomatically() && controller->currentStep() == Controller::ServerStep) {
        QMetaObject::invokeMethod(controller, &Controller::submitServerUrl, Qt::QueuedConnection);
    }
}

AccountWizardController *AccountSetupTab::controller() const
{
    return _controller;
}

QString AccountSetupTab::stepText() const
{
    if (!_controller) {
        return {};
    }
    const auto number = stepNumber(_controller->currentStep());
    const QStringList names{tr("Server"), tr("Sign in"), tr("Folder and options")};
    //: %1 is the number of the step of the new account, %2 the number of steps (3), %3 its name, for example
    //: «Step 1 of 3 · Server»
    return tr("Step %1 of %2 · %3").arg(number).arg(names.size()).arg(names.at(number - 1));
}

QWidget *AccountSetupTab::serverPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    QLabel *title = nullptr;
    QLabel *description = nullptr;
    layout->addWidget(pageHeading(u"globe"_s, &title, &description));
    title->setText(tr("Connect to your CDE"));
    description->setText(tr("Type the address of the CDE you use in the browser."));

    layout->addWidget(new QLabel(tr("CDE address"), page));
    _serverUrl = new QLineEdit(page);
    _serverUrl->setPlaceholderText(_controller->serverUrlPlaceholder());
    _serverUrl->setAccessibleName(tr("CDE address"));
    _serverChoice = new QComboBox(page);
    _serverChoice->setAccessibleName(tr("CDE address"));
    layout->addWidget(_serverUrl);
    layout->addWidget(_serverChoice);
    connect(_serverUrl, &QLineEdit::textEdited, _controller, &Controller::setServerUrl);
    connect(_serverUrl, &QLineEdit::returnPressed, this, &AccountSetupTab::primaryClicked);
    connect(_serverChoice, &QComboBox::activated, _controller, &Controller::setOverrideServerIndex);

    _advancedLink = new QLabel(page);
    _advancedLink->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
    connect(_advancedLink, &QLabel::linkActivated, this, [this] {
        showAdvanced(!_advanced->isVisible());
    });
    layout->addWidget(_advancedLink);

    _advanced = new QWidget(page);
    auto *advancedLayout = new QVBoxLayout(_advanced);
    advancedLayout->setContentsMargins(0, 0, 0, 0);

    _proxyBox = new QGroupBox(tr("Proxy"), _advanced);
    auto *proxyLayout = new QVBoxLayout(_proxyBox);
    _proxySystem = new QRadioButton(tr("Use the system proxy"), _proxyBox);
    _proxyNone = new QRadioButton(tr("No proxy"), _proxyBox);
    _proxyManual = new QRadioButton(tr("Specify the proxy manually"), _proxyBox);
    _proxyManualFields = new QWidget(_proxyBox);
    auto *manualLayout = new QFormLayout(_proxyManualFields);
    manualLayout->setContentsMargins(Metrics::setupIndent, 0, 0, 0);
    _proxyType = new QComboBox(_proxyManualFields);
    _proxyType->addItems({tr("HTTP(S) proxy"), tr("SOCKS5 proxy")});
    auto *hostRow = new QWidget(_proxyManualFields);
    auto *hostLayout = new QHBoxLayout(hostRow);
    hostLayout->setContentsMargins(0, 0, 0, 0);
    _proxyHost = new QLineEdit(hostRow);
    _proxyHost->setAccessibleName(tr("Proxy server"));
    _proxyPort = new QSpinBox(hostRow);
    _proxyPort->setRange(1, Metrics::setupMaximumPort);
    _proxyPort->setAccessibleName(tr("Port"));
    hostLayout->addWidget(_proxyHost, 1);
    hostLayout->addWidget(_proxyPort);
    _proxyAuth = new QCheckBox(tr("The proxy asks for a user and password"), _proxyManualFields);
    _proxyUser = new QLineEdit(_proxyManualFields);
    _proxyPassword = passwordField(_proxyManualFields);
    manualLayout->addRow(tr("Type"), _proxyType);
    manualLayout->addRow(tr("Server"), hostRow);
    manualLayout->addRow(_proxyAuth);
    manualLayout->addRow(tr("User"), _proxyUser);
    manualLayout->addRow(tr("Password"), _proxyPassword);
    _proxyLocalhost = mutedLabel(tr("The proxy is not used with a CDE on this computer (localhost)."), _proxyBox);
    for (auto *widget : std::initializer_list<QWidget *>{_proxySystem, _proxyNone, _proxyManual, _proxyManualFields, _proxyLocalhost}) {
        proxyLayout->addWidget(widget);
    }
    const auto chooseMode = [this](int mode) {
        _controller->setProxyMode(mode);
        if (mode == proxyModeManual) {
            _controller->setManualProxyType(_proxyType->currentIndex());
        }
    };
    connect(_proxyNone, &QRadioButton::clicked, this, [chooseMode] {
        chooseMode(proxyModeNone);
    });
    connect(_proxySystem, &QRadioButton::clicked, this, [chooseMode] {
        chooseMode(proxyModeSystem);
    });
    connect(_proxyManual, &QRadioButton::clicked, this, [chooseMode] {
        chooseMode(proxyModeManual);
    });
    connect(_proxyType, &QComboBox::activated, _controller, &Controller::setManualProxyType);
    connect(_proxyHost, &QLineEdit::textEdited, _controller, &Controller::setProxyHost);
    connect(_proxyPort, &QSpinBox::valueChanged, _controller, &Controller::setProxyPort);
    connect(_proxyAuth, &QCheckBox::toggled, _controller, &Controller::setProxyAuthenticationRequired);
    connect(_proxyUser, &QLineEdit::textEdited, _controller, &Controller::setProxyUser);
    connect(_proxyPassword, &QLineEdit::textEdited, _controller, &Controller::setProxyPassword);

    auto *certificateBox = new QGroupBox(tr("Client certificate"), _advanced);
    auto *certificateLayout = new QVBoxLayout(certificateBox);
    auto *pathRow = new QWidget(certificateBox);
    auto *pathLayout = new QHBoxLayout(pathRow);
    pathLayout->setContentsMargins(0, 0, 0, 0);
    _certificatePath = new QLineEdit(pathRow);
    _certificatePath->setReadOnly(true);
    _certificatePath->setPlaceholderText(tr("Certificate file (PKCS#12)"));
    auto *choose = new QPushButton(tr("Choose…"), pathRow);
    pathLayout->addWidget(_certificatePath, 1);
    pathLayout->addWidget(choose);
    _certificatePassword = passwordField(certificateBox);
    _certificatePassword->setPlaceholderText(tr("Certificate password"));
    _certificateUse = new QPushButton(tr("Use this certificate"), certificateBox);
    _certificateError = errorLabel(certificateBox);
    certificateLayout->addWidget(pathRow);
    certificateLayout->addWidget(_certificatePassword);
    certificateLayout->addWidget(_certificateUse, 0, Qt::AlignRight);
    certificateLayout->addWidget(_certificateError);
    connect(choose, &QPushButton::clicked, _controller, &Controller::chooseClientCertificate);
    connect(_certificatePassword, &QLineEdit::textEdited, _controller, &Controller::setClientCertificatePassword);
    connect(_certificateUse, &QPushButton::clicked, _controller, [this] {
        _controller->submitClientCertificate();
    });

    advancedLayout->addWidget(_proxyBox);
    advancedLayout->addWidget(certificateBox);
    layout->addWidget(_advanced);
    layout->addStretch();
    showAdvanced(false);
    return page;
}

QWidget *AccountSetupTab::browserPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    QLabel *title = nullptr;
    QLabel *description = nullptr;
    layout->addWidget(pageHeading(u"person"_s, &title, &description));
    title->setText(tr("Sign in to the CDE"));
    description->setText(tr("Your browser opens the page of the CDE. Sign in there and come back here."));
    auto *copy = mutedLabel(tr("<a href=\"copy\">Copy the link</a> if the browser did not open."), page);
    copy->setAlignment(Qt::AlignHCenter);
    copy->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
    connect(copy, &QLabel::linkActivated, _controller, &Controller::copyLoginLink);
    layout->addWidget(copy);
    layout->addStretch();
    return page;
}

QWidget *AccountSetupTab::basicAuthPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(pageHeading(u"person"_s, &_basicTitle, &_basicDescription));
    _basicUser = new QLineEdit(page);
    _basicUser->setPlaceholderText(tr("User"));
    _basicPassword = passwordField(page);
    _basicPassword->setPlaceholderText(tr("Password"));
    layout->addWidget(_basicUser);
    layout->addWidget(_basicPassword);
    connect(_basicUser, &QLineEdit::textEdited, _controller, &Controller::setBasicAuthUser);
    connect(_basicPassword, &QLineEdit::textEdited, _controller, &Controller::setBasicAuthPassword);
    for (auto *edit : {_basicUser, _basicPassword}) {
        connect(edit, &QLineEdit::returnPressed, this, &AccountSetupTab::primaryClicked);
    }
    layout->addStretch();
    return page;
}

QWidget *AccountSetupTab::folderPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    QLabel *title = nullptr;
    QLabel *description = nullptr;
    layout->addWidget(pageHeading(u"file-directory"_s, &title, &description));
    title->setText(tr("Where to keep your projects"));
    description->setText(tr("The projects you check download to this computer; the others take no space."));

    layout->addWidget(new QLabel(tr("Folder"), page));
    auto *pathRow = new QWidget(page);
    auto *pathLayout = new QHBoxLayout(pathRow);
    pathLayout->setContentsMargins(0, 0, 0, 0);
    _folderPath = new QLineEdit(pathRow);
    _folderPath->setReadOnly(true);
    _folderPath->setAccessibleName(tr("Folder"));
    auto *choose = new QPushButton(tr("Choose…"), pathRow);
    pathLayout->addWidget(_folderPath, 1);
    pathLayout->addWidget(choose);
    _folderSpace = mutedLabel({}, page);
    _folderNotice = mutedLabel(tr("This folder already has files: they are kept and compared with the CDE. What is the same is "
                                  "in sync; what is only here uploads when you check its project; a file changed in both places "
                                  "keeps both versions."),
                               page);
    _folderNotice->setVisible(false);
    _folderError = errorLabel(page);
    layout->addWidget(pathRow);
    layout->addWidget(_folderSpace);
    layout->addWidget(_folderNotice);
    layout->addWidget(_folderError);
    connect(choose, &QPushButton::clicked, _controller, &Controller::chooseLocalSyncFolder);

    auto *computer = new QGroupBox(tr("This computer"), page);
    auto *computerLayout = new QVBoxLayout(computer);
    _launchOnStartup = new QCheckBox(tr("Start with Windows"), computer);
    _explorerPane = new QCheckBox(tr("Show in the Explorer navigation pane"), computer);
    computerLayout->addWidget(_launchOnStartup);
    computerLayout->addWidget(_explorerPane);
    connect(_launchOnStartup, &QCheckBox::toggled, _controller, &Controller::setLaunchOnStartup);
    connect(_explorerPane, &QCheckBox::toggled, _controller, &Controller::setShowInExplorerNavigationPane);

    auto *ask = new QGroupBox(tr("Before syncing"), page);
    auto *askLayout = new QVBoxLayout(ask);
    auto *largeRow = new QWidget(ask);
    auto *largeLayout = new QHBoxLayout(largeRow);
    largeLayout->setContentsMargins(0, 0, 0, 0);
    _askLarge = new QCheckBox(tr("Ask before syncing folders larger than"), largeRow);
    _largeMb = new QSpinBox(largeRow);
    _largeMb->setRange(1, Metrics::setupMaximumFolderMb);
    //: The unit after the size limit of «Ask before syncing folders larger than», megabytes
    _largeMb->setSuffix(tr(" MB"));
    _largeMb->setAccessibleName(tr("Size limit"));
    largeLayout->addWidget(_askLarge);
    largeLayout->addWidget(_largeMb);
    largeLayout->addStretch();
    _askExternal = new QCheckBox(tr("Ask before syncing external storage"), ask);
    askLayout->addWidget(largeRow);
    askLayout->addWidget(_askExternal);
    connect(_askLarge, &QCheckBox::toggled, _controller, &Controller::setAskBeforeLargeFolders);
    connect(_largeMb, &QSpinBox::valueChanged, _controller, &Controller::setLargeFolderThresholdMb);
    connect(_askExternal, &QCheckBox::toggled, _controller, &Controller::setAskBeforeExternalStorage);
    largeRow->setVisible(_controller->showLargeFolderConfirmation());
    _askExternal->setVisible(_controller->showExternalStorageConfirmation());
    ask->setVisible(_controller->showLargeFolderConfirmation() || _controller->showExternalStorageConfirmation());
    _explorerPane->setVisible(_controller->explorerNavigationPaneAvailable());

    layout->addWidget(computer);
    layout->addWidget(ask);
    layout->addStretch();
    return page;
}

void AccountSetupTab::refresh()
{
    if (!_controller) {
        return;
    }
    const auto step = _controller->currentStep();
    const auto busy = _controller->busy();
    switch (step) {
    case Controller::ServerStep:
        _pages->setCurrentWidget(_server);
        _primary->setText(tr("Continue"));
        _primary->setEnabled(!busy);
        break;
    case Controller::BrowserAuthStep:
        _pages->setCurrentWidget(_browser);
        _primary->setText(tr("Open the browser"));
        _primary->setEnabled(!busy);
        break;
    case Controller::BasicAuthStep:
        _pages->setCurrentWidget(_basic);
        _primary->setText(tr("Connect"));
        _primary->setEnabled(!busy && _controller->basicAuthValid());
        break;
    default:
        _pages->setCurrentWidget(_folder);
        _primary->setText(tr("Finish"));
        _primary->setEnabled(!busy && _controller->canFinish());
        break;
    }
    _back->setEnabled(step != Controller::ServerStep && !busy);
    _step->setText(stepText());

    // Server
    const auto choice = _controller->overrideServerSelectionRequired();
    _serverUrl->setVisible(!choice);
    _serverChoice->setVisible(choice);
    _serverUrl->setReadOnly(!_controller->serverUrlEditable());
    _serverUrl->setEnabled(!busy);
    _serverChoice->setEnabled(!busy);
    setTextIfIdle(_serverUrl, _controller->serverUrl());
    if (choice) {
        const QSignalBlocker blocker(_serverChoice);
        if (_serverChoice->count() != _controller->overrideServerNames().size()) {
            _serverChoice->clear();
            _serverChoice->addItems(_controller->overrideServerNames());
        }
        _serverChoice->setCurrentIndex(_controller->overrideServerIndex());
    }

    // User and password
    const auto share = _controller->publicShareSetup();
    _basicTitle->setText(share ? tr("Connect a shared link") : tr("Type your user and password"));
    _basicDescription->setText(share ? tr("Type the password of the link if it has one.") : tr("Type the user and password of this CDE."));
    _basicUser->setVisible(!share);
    setTextIfIdle(_basicUser, _controller->basicAuthUser());
    setTextIfIdle(_basicPassword, _controller->basicAuthPassword());
    _basicUser->setEnabled(!busy);
    _basicPassword->setEnabled(!busy);

    // What is under way, and what went wrong
    const auto waitingForBrowser = step == Controller::BrowserAuthStep && _controller->authPolling() && !busy;
    const auto status = waitingForBrowser ? tr("Waiting for you to sign in in the browser…") : _controller->authStatusText();
    _status->setText(status);
    _status->setVisible((busy || waitingForBrowser) && !status.isEmpty());
    _busy->setVisible(busy || waitingForBrowser);
    showError(_error, _controller->errorText());
}

void AccountSetupTab::refreshProxy()
{
    if (!_controller) {
        return;
    }
    _proxyBox->setVisible(_controller->proxySettingsAvailable());
    const auto mode = _controller->proxyMode();
    const QSignalBlocker blockType(_proxyType);
    const QSignalBlocker blockPort(_proxyPort);
    const QSignalBlocker blockAuth(_proxyAuth);
    _proxyNone->setChecked(mode == proxyModeNone);
    _proxySystem->setChecked(mode == proxyModeSystem);
    _proxyManual->setChecked(mode == proxyModeManual);
    _proxyManualFields->setVisible(mode == proxyModeManual);
    _proxyType->setCurrentIndex(_controller->manualProxyType());
    setTextIfIdle(_proxyHost, _controller->proxyHost());
    _proxyPort->setValue(_controller->proxyPort());
    _proxyAuth->setChecked(_controller->proxyAuthenticationRequired());
    _proxyUser->setEnabled(_controller->proxyAuthenticationRequired());
    _proxyPassword->setEnabled(_controller->proxyAuthenticationRequired());
    setTextIfIdle(_proxyUser, _controller->proxyUser());
    setTextIfIdle(_proxyPassword, _controller->proxyPassword());
    _proxyLocalhost->setVisible(mode == proxyModeManual && _controller->showProxyLocalhostWarning());

    _certificatePath->setText(_controller->clientCertificatePath());
    setTextIfIdle(_certificatePassword, _controller->clientCertificatePassword());
    _certificateUse->setEnabled(_controller->clientCertificateValid());
    showError(_certificateError, _controller->clientCertificateError());
}

void AccountSetupTab::refreshFolder()
{
    if (!_controller) {
        return;
    }
    const auto required = _controller->localSyncFolderRequired();
    _folderPath->setText(_controller->localSyncFolderDisplay());
    _folderPath->setEnabled(required);
    const auto space = _controller->localSyncFolderFreeSpace();
    _folderSpace->setText(space);
    _folderSpace->setVisible(required && !space.isEmpty());
    _folderNotice->setVisible(required && _controller->localSyncFolderHasContent());
    showError(_folderError, _controller->localSyncFolderError());

    const QSignalBlocker blockStartup(_launchOnStartup);
    const QSignalBlocker blockPane(_explorerPane);
    const QSignalBlocker blockLarge(_askLarge);
    const QSignalBlocker blockMb(_largeMb);
    const QSignalBlocker blockExternal(_askExternal);
    _launchOnStartup->setChecked(_controller->launchOnStartup());
    _explorerPane->setChecked(_controller->showInExplorerNavigationPane());
    _askLarge->setChecked(_controller->askBeforeLargeFolders());
    _largeMb->setValue(_controller->largeFolderThresholdMb());
    _largeMb->setEnabled(_controller->askBeforeLargeFolders());
    _askExternal->setChecked(_controller->askBeforeExternalStorage());
}

void AccountSetupTab::primaryClicked()
{
    if (!_controller || !_primary->isEnabled()) {
        return;
    }
    switch (_controller->currentStep()) {
    case Controller::ServerStep:
        _controller->submitServerUrl();
        break;
    case Controller::BrowserAuthStep:
        _controller->openBrowserLogin();
        break;
    case Controller::BasicAuthStep:
        _controller->submitBasicAuth();
        break;
    default:
        _controller->finish();
        break;
    }
}

void AccountSetupTab::showAdvanced(bool shown)
{
    _advanced->setVisible(shown);
    const auto text = shown ? tr("Hide the advanced options") : tr("Advanced options (proxy, certificate)");
    _advancedLink->setText(u"<a href=\"advanced\">%1</a>"_s.arg(text.toHtmlEscaped()));
}

void AccountSetupTab::askAboutSecureConnection(const QString &host, bool retryHttpOnly)
{
    QMessageBox box(QMessageBox::Warning,
                    //: %1 is the host name of the CDE, for example «cmproyectos.cmeducativa.es»
                    tr("Connect to %1?").arg(host),
                    retryHttpOnly ? tr("The secure connection failed. You can retry without encryption, or add a client certificate and try again.")
                                  : tr("The secure connection failed. You can add a client certificate and try again."),
                    QMessageBox::Cancel,
                    this);
    auto *withoutTls = retryHttpOnly ? box.addButton(tr("Connect without TLS"), QMessageBox::AcceptRole) : nullptr;
    auto *certificate = box.addButton(tr("Use a client certificate"), QMessageBox::ActionRole);
    box.exec();
    if (!_controller) {
        return;
    }
    if (withoutTls && box.clickedButton() == withoutTls) {
        _controller->retrySecureConnectionWithoutTls();
    } else if (box.clickedButton() == certificate) {
        _controller->useClientCertificateForSecureConnection();
    }
}

} // namespace OCC
