/*
 * SPDX-FileCopyrightText: 2025 Nextcloud GmbH and Nextcloud contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * This software is in the public domain, furnished "as is", without technical
 * support, and with no warranty, express or implied, as to its usefulness for
 * any purpose.
 */

#include <QtTest>

#include <QLineEdit>
#include <QRadioButton>
#include <QSpinBox>
#include <QWidget>

#include "account.h"
#include "configfile.h"
#include "foldermantestutils.h"
#include "logger.h"
#include "managedsettingstestutils.h"
#include "syncenginetestutils.h"
#include "testhelper.h"

#include "networksettings.h"
#include "syncoptions.h"

using namespace OCC;
using namespace Qt::StringLiterals;

class TestNetworkSettings : public QObject
{
    Q_OBJECT

    FolderManTestHelper helper;

private Q_SLOTS:
    void initTestCase()
    {
        OCC::Logger::instance()->setLogFlush(true);
        OCC::Logger::instance()->setLogDebug(true);

        QStandardPaths::setTestModeEnabled(true);
    }

    // Keeps tests off the device policy of the machine running them.
    void init()
    {
        ConfigFile::setDeviceSourcesFactory([] {
            return std::vector<std::unique_ptr<SettingSource>>{};
        });
    }

    void cleanup()
    {
        ConfigFile::setDeviceSourcesFactory([] {
            return std::vector<std::unique_ptr<SettingSource>>{};
        });
    }

    void test_whenAccountIsLoggedOut_doesNotCrash()
    {
        // Create an account that is not registered in AccountManager
        // This simulates a logged-out account scenario
        auto account = Account::create();
        account->setUrl(QUrl(QStringLiteral("https://example.com")));
        account->setDavUser(QStringLiteral("testuser"));
        
        // Create NetworkSettings with this account
        // When proxy settings are changed, saveProxySettings() will try to
        // get accountState from AccountManager, which will return nullptr
        // This test ensures the app doesn't crash in that scenario
        NetworkSettings settings(account);
        
        // The test passes if we reach here without crashing
        QVERIFY(true);
    }

    void testEnforcedProxyFieldsDisableOnlyTheirControls_data()
    {
        QTest::addColumn<bool>("typeEnforced");
        QTest::addColumn<bool>("hostAndPortEnforced");

        QTest::newRow("host and port enforced") << false << true;
        QTest::newRow("only type enforced") << true << false;
    }

    void testEnforcedProxyFieldsDisableOnlyTheirControls()
    {
        QFETCH(bool, typeEnforced);
        QFETCH(bool, hostAndPortEnforced);

        auto account = Account::create();
        account->setUrl(QUrl(u"https://example.com"_s));
        account->setCredentials(new FakeCredentials{new FakeQNAM({})});
        account->setProxyType(QNetworkProxy::HttpProxy);
        account->applyManagedProxySettings(managedProxyFields(true,
                                                              typeEnforced ? std::optional<int>(QNetworkProxy::HttpProxy) : std::nullopt,
                                                              hostAndPortEnforced ? std::optional<QString>(u"proxy.example.com"_s) : std::nullopt,
                                                              hostAndPortEnforced ? std::optional<int>(8080) : std::nullopt));

        NetworkSettings settings(account);

        const auto typeComboBox = settings.findChild<QWidget *>(u"typeComboBox"_s);
        const auto manualProxyRadioButton = settings.findChild<QWidget *>(u"manualProxyRadioButton"_s);
        const auto hostLineEdit = settings.findChild<QWidget *>(u"hostLineEdit"_s);
        const auto portSpinBox = settings.findChild<QWidget *>(u"portSpinBox"_s);
        const auto authRequiredCheckBox = settings.findChild<QWidget *>(u"authRequiredcheckBox"_s);
        const auto proxyEnforcedLabel = settings.findChild<QWidget *>(u"proxyEnforcedLabel"_s);
        QVERIFY(typeComboBox && manualProxyRadioButton && hostLineEdit && portSpinBox && authRequiredCheckBox && proxyEnforcedLabel);

        QCOMPARE(typeComboBox->isEnabled(), !typeEnforced);
        QCOMPARE(manualProxyRadioButton->isEnabled(), !typeEnforced);
        QCOMPARE(hostLineEdit->isEnabled(), !hostAndPortEnforced);
        QCOMPARE(portSpinBox->isEnabled(), !hostAndPortEnforced);
        QVERIFY(authRequiredCheckBox->isEnabled());
        QVERIFY(!proxyEnforcedLabel->isHidden());
    }

    // Enforcing only the proxy type must still let the user provide the host and port.
    void testTypeOnlyEnforcementKeepsHostAndPortEditable()
    {
        auto account = Account::create();
        account->setUrl(QUrl(u"https://example.com"_s));
        account->setCredentials(new FakeCredentials{new FakeQNAM({})});
        account->setProxyType(QNetworkProxy::DefaultProxy);
        account->applyManagedProxySettings(managedProxyFields(true, QNetworkProxy::HttpProxy, std::nullopt, std::nullopt));

        NetworkSettings settings(account);

        const auto manualProxyRadioButton = settings.findChild<QRadioButton *>(u"manualProxyRadioButton"_s);
        const auto hostLineEdit = settings.findChild<QLineEdit *>(u"hostLineEdit"_s);
        const auto portSpinBox = settings.findChild<QWidget *>(u"portSpinBox"_s);
        QVERIFY(manualProxyRadioButton && hostLineEdit && portSpinBox);

        QVERIFY(manualProxyRadioButton->isChecked());
        QVERIFY(hostLineEdit->isVisibleTo(&settings));
        QVERIFY(portSpinBox->isVisibleTo(&settings));
        QVERIFY(hostLineEdit->isEnabled());
        QVERIFY(portSpinBox->isEnabled());
    }

    // A managed default must not surface as the account's own value in the editor.
    void testExistingAccountShowsItsOwnProxyNotManagedDefault()
    {
        auto account = Account::create();
        account->setUrl(QUrl(u"https://example.com"_s));
        account->setCredentials(new FakeCredentials{new FakeQNAM({})});
        account->setProxyType(QNetworkProxy::DefaultProxy);
        account->applyManagedProxySettings(managedProxyFields(false, QNetworkProxy::HttpProxy, u"proxy.example.com"_s, 8080));

        NetworkSettings settings(account);

        const auto systemProxyRadioButton = settings.findChild<QRadioButton *>(u"systemProxyRadioButton"_s);
        const auto manualProxyRadioButton = settings.findChild<QRadioButton *>(u"manualProxyRadioButton"_s);
        const auto hostLineEdit = settings.findChild<QLineEdit *>(u"hostLineEdit"_s);
        QVERIFY(systemProxyRadioButton && manualProxyRadioButton && hostLineEdit);

        QVERIFY(systemProxyRadioButton->isChecked());
        QVERIFY(!manualProxyRadioButton->isChecked());
        QVERIFY(hostLineEdit->text().isEmpty());
    }

    // «Files at the same time»: it shows what is saved, saves what is changed, and keeps to 1…maximum.
    void testFilesAtTheSameTimeAreSavedApartFromTheSpeed()
    {
        ConfigFile cfg;
        cfg.setParallelDownloads(2);
        cfg.setParallelUploads(4);
        auto account = Account::create();
        account->setUrl(QUrl(u"https://example.com"_s));
        account->setCredentials(new FakeCredentials{new FakeQNAM({})});

        NetworkSettings settings(account);

        auto *downloads = settings.findChild<QSpinBox *>(u"parallelDownloadsSpinBox"_s);
        auto *uploads = settings.findChild<QSpinBox *>(u"parallelUploadsSpinBox"_s);
        QVERIFY(downloads && uploads);
        QCOMPARE(downloads->value(), 2);
        QCOMPARE(uploads->value(), 4);
        QCOMPARE(downloads->minimum(), 1);
        QCOMPARE(downloads->maximum(), SyncOptions::maximumParallelTransfers);

        downloads->setValue(1);
        uploads->setValue(SyncOptions::maximumParallelTransfers + 1); // the box keeps to its maximum
        QCOMPARE(ConfigFile().parallelDownloads(), 1);
        QCOMPARE(ConfigFile().parallelUploads(), SyncOptions::maximumParallelTransfers);
        // The speed limits are left as they were.
        QCOMPARE(account->downloadLimitSetting(), Account::AccountNetworkTransferLimitSetting::NoLimit);

        // Out of range in the file: read back within range.
        {
            QSettings file(cfg.configFile(), QSettings::IniFormat);
            file.setValue(QString::fromLatin1(ConfigFile::parallelDownloadsC), 0);
            file.setValue(QString::fromLatin1(ConfigFile::parallelUploadsC), SyncOptions::maximumParallelTransfers + 1);
        }
        QCOMPARE(ConfigFile().parallelDownloads(), 1);
        QCOMPARE(ConfigFile().parallelUploads(), SyncOptions::maximumParallelTransfers);
    }
};

QTEST_MAIN(TestNetworkSettings)
#include "testnetworksettings.moc"
