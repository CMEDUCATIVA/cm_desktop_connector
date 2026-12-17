/*
 * SPDX-FileCopyrightText: 2024 Nextcloud GmbH and Nextcloud contributors
 * SPDX-FileCopyrightText: 2014 ownCloud, Inc.
 * SPDX-License-Identifier: CC0-1.0
 * 
 * This software is in the public domain, furnished "as is", without technical
 * support, and with no warranty, express or implied, as to its usefulness for
 * any purpose.
 */

#include <QtTest>

#include "common/filesystembase.h"
#include "configfile.h"
#include "filesystem.h"
#include "logger.h"
#include "updater/ocupdater.h"
#include "updater/updater.h"
#include "version.h"

#include <QTcpServer>
#include <QTcpSocket>

using namespace Qt::StringLiterals;

#ifdef HAVE_QHTTPSERVER
#include <QHttpServer>
#include <QTcpServer>
#endif

using namespace OCC;

class TestUpdater : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        OCC::Logger::instance()->setLogFlush(true);
        OCC::Logger::instance()->setLogDebug(true);

        QStandardPaths::setTestModeEnabled(true);
    }

    void testVersionToInt()
    {
        qint64 lowVersion = Updater::Helper::versionToInt(1,2,80,3000);
        QCOMPARE(Updater::Helper::stringVersionToInt("1.2.80.3000"), lowVersion);

        qint64 highVersion = Updater::Helper::versionToInt(99,2,80,3000);
        qint64 currVersion = Updater::Helper::currentVersionToInt();
        QVERIFY(currVersion > 0);
        QVERIFY(currVersion > lowVersion);
        QVERIFY(currVersion < highVersion);
    }

    void testUpdateCheckGating_data()
    {
        QTest::addColumn<bool>("userInitiated");
        QTest::addColumn<bool>("skipUpdateCheck");
        QTest::addColumn<bool>("autoUpdateCheck");
        QTest::addColumn<bool>("allowed");

        QTest::newRow("skip blocks a user check") << true << true << true << false;
        QTest::newRow("skip blocks a background check") << false << true << true << false;
        QTest::newRow("user check allowed with auto off") << true << false << false << true;
        QTest::newRow("user check allowed with auto on") << true << false << true << true;
        QTest::newRow("background allowed with auto on") << false << false << true << true;
        QTest::newRow("background blocked with auto off") << false << false << false << false;
    }

    void testUpdateCheckGating()
    {
        QFETCH(bool, userInitiated);
        QFETCH(bool, skipUpdateCheck);
        QFETCH(bool, autoUpdateCheck);
        QFETCH(bool, allowed);

        QCOMPARE(Updater::updateCheckAllowed(userInitiated, skipUpdateCheck, autoUpdateCheck), allowed);
    }

    // Reproduces #7009: on the first start of a newly installed version the
    // leftover installer must be gone. Application::configVersionMigration()
    // (src/gui/application.cpp:161-164) drops the Updater/* keys before
    // main() calls handleStartup() (src/gui/main.cpp:104 vs 142), so the
    // cleanup in NSISUpdater::handleStartup() never sees the artifact.
    void testLeftoverInstallerIsRemovedAfterVersionChange()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());
        QVERIFY(ConfigFile::setConfDir(tempDir.path()));

        ConfigFile cfg;
        const auto writeFile = [](const QString &path, const QByteArray &contents) {
            QFile f(path);
            return f.open(QIODevice::WriteOnly) && f.write(contents) == contents.size();
        };

        // a previous run downloaded an installer and msiexec left its log behind
        const auto installer = FileSystem::joinPath(cfg.configPath(), "Nextcloud-1.0.0-x64.msi"_L1);
        const auto msiLog = FileSystem::joinPath(cfg.configPath(), "msi.log"_L1);
        QVERIFY(writeFile(installer, "this would be the installer"_ba));
        QVERIFY(writeFile(msiLog, "this would be the msiexec log"_ba));

        {
            QSettings settings(cfg.configFile(), QSettings::IniFormat);
            settings.setValue("Updater/updateAvailable"_L1, installer);
            settings.setValue("Updater/updateTargetVersion"_L1, "1.0.0"_L1);
            settings.setValue("Updater/updateTargetVersionString"_L1, "1.0.0"_L1);
            settings.setValue("Updater/autoUpdateAttempted"_L1, true);
            settings.sync();
        }

        // the update was installed: the running binary is newer than the target
        QVERIFY(Updater::Helper::currentVersionToInt() > Updater::Helper::stringVersionToInt("1.0.0"_L1));

        // what Application::configVersionMigration() does on that very first
        // start, before the updater gets a chance to look at its own state
        cfg.setClientVersionString("1.0.0"_L1);
        cfg.cleanUpdaterConfiguration();

        NSISUpdater updater(QUrl("http://localhost:1/updateinfo.xml"_L1));
        updater.handleStartup();

        QVERIFY(!QFileInfo::exists(installer));
        QVERIFY(!QFileInfo::exists(msiLog));
    }

    void testCurrentVersionCarriesTheCmNumber()
    {
        // CM Desktop Connector: 35.0.50-cm.N is the version 35.0.50.N for the updater (CMDC_VERSION_CM, NEXTCLOUD.cmake).
        const auto current = Updater::Helper::currentVersionToInt();
        QCOMPARE(current, Updater::Helper::versionToInt(MIRALL_VERSION_MAJOR, MIRALL_VERSION_MINOR, MIRALL_VERSION_PATCH, MIRALL_VERSION_BUILD));
        QVERIFY(MIRALL_VERSION_BUILD > 0);
        const auto as = [](qint64 build) {
            return u"%1.%2.%3.%4"_s.arg(MIRALL_VERSION_MAJOR).arg(MIRALL_VERSION_MINOR).arg(MIRALL_VERSION_PATCH).arg(build);
        };
        QCOMPARE(Updater::Helper::stringVersionToInt(as(MIRALL_VERSION_BUILD)), current);
        QVERIFY(Updater::Helper::stringVersionToInt(as(MIRALL_VERSION_BUILD + 1)) > current);
        QVERIFY(Updater::Helper::stringVersionToInt(as(MIRALL_VERSION_BUILD - 1)) < current);
    }

    void testUpdateUrlIsTheLatestReleaseOnGitHub()
    {
        const auto url = Updater::updateUrl();
        QCOMPARE(url.host(), u"github.com"_s);
        QCOMPARE(url.path(), u"/CMEDUCATIVA/cm_desktop_connector/releases/latest/download/update.xml"_s);
        QVERIFY(url.hasQuery()); // the client sends its version and platform; GitHub ignores them
    }

    void testUpdateBehindRedirectsIsDownloaded_data()
    {
        QTest::addColumn<qint64>("build");
        QTest::addColumn<bool>("downloads");
        QTest::newRow("newer: downloaded") << qint64(MIRALL_VERSION_BUILD + 1) << true;
        QTest::newRow("same: nothing to do") << qint64(MIRALL_VERSION_BUILD) << false;
        QTest::newRow("older: nothing to do") << qint64(MIRALL_VERSION_BUILD - 1) << false;
    }

    void testUpdateBehindRedirectsIsDownloaded()
    {
        // As GitHub answers: releases/latest/download/update.xml and the installer are both redirects.
        QFETCH(qint64, build);
        QFETCH(bool, downloads);
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());
        QVERIFY(ConfigFile::setConfDir(tempDir.path())); // not the user's config file

        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        const auto base = u"http://127.0.0.1:%1"_s.arg(server.serverPort());
        const auto version = u"%1.%2.%3.%4"_s.arg(MIRALL_VERSION_MAJOR).arg(MIRALL_VERSION_MINOR).arg(MIRALL_VERSION_PATCH).arg(build);
        const auto installer =
            u"CM-Desktop-Connector-%1.%2.%3-cm.%4-setup.exe"_s.arg(MIRALL_VERSION_MAJOR).arg(MIRALL_VERSION_MINOR).arg(MIRALL_VERSION_PATCH).arg(build);
        const auto xml =
            u"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<owncloudclient><version>%1</version>"
            "<versionstring>CM Desktop Connector</versionstring><web>%2/release</web>"
            "<downloadurl>%2/download/%3</downloadurl></owncloudclient>"_s.arg(version, base, installer)
                .toUtf8();
        QStringList asked;
        connect(&server, &QTcpServer::newConnection, &server, [&] {
            auto *socket = server.nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [&, socket] {
                const auto request = socket->readAll();
                const auto path = QString::fromLatin1(request.split(' ').value(1)).section(u'?', 0, 0);
                asked.append(path);
                auto answer = "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"_ba;
                const auto redirect = [](const QString &to) {
                    return "HTTP/1.1 302 Found\r\nLocation: "_ba + to.toUtf8() + "\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"_ba;
                };
                const auto ok = [](const QByteArray &body) {
                    return "HTTP/1.1 200 OK\r\nContent-Length: "_ba + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n"_ba + body;
                };
                if (path == "/latest/download/update.xml"_L1) {
                    answer = redirect(u"/release-assets/update.xml"_s);
                } else if (path == "/release-assets/update.xml"_L1) {
                    answer = ok(xml);
                } else if (path == "/download/"_L1 + installer) {
                    answer = redirect(u"/release-assets/blob?signature=abc"_s);
                } else if (path == "/release-assets/blob"_L1) {
                    answer = ok("this would be the installer"_ba);
                }
                socket->write(answer);
                socket->disconnectFromHost();
            });
            connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        });

        NSISUpdater updater(QUrl(base + u"/latest/download/update.xml?version=1&platform=win32"_s));
        QSignalSpy available(&updater, &OCUpdater::newUpdateAvailable);
        QSignalSpy state(&updater, &OCUpdater::downloadStateChanged);
        updater.checkForUpdate();
        QTRY_VERIFY(updater.downloadState() != OCUpdater::CheckingServer && updater.downloadState() != OCUpdater::Downloading);

        ConfigFile cfg;
        QSettings settings(cfg.configFile(), QSettings::IniFormat);
        const auto target = FileSystem::joinPath(cfg.configPath(), installer);
        QVERIFY(asked.contains(u"/release-assets/update.xml"_s)); // the version check followed its redirect
        if (!downloads) {
            QCOMPARE(updater.downloadState(), int(OCUpdater::UpToDate));
            QCOMPARE(available.count(), 0);
            QVERIFY(!asked.contains(u"/release-assets/blob"_s));
            QVERIFY(!QFileInfo::exists(target));
            return;
        }
        QCOMPARE(updater.downloadState(), int(OCUpdater::DownloadComplete));
        QCOMPARE(available.count(), 1);
        QVERIFY(asked.contains(u"/release-assets/blob"_s));
        // Kept for the next start under the name of the installer (an .exe: run with /S /launch), with its version.
        QCOMPARE(QDir::cleanPath(settings.value("Updater/updateAvailable"_L1).toString()), QDir::cleanPath(target));
        QCOMPARE(settings.value("Updater/updateTargetVersion"_L1).toString(), version);
        QFile file(target);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), "this would be the installer"_ba);
    }

    void testUnreadableUpdateInfoChangesNothing()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());
        QVERIFY(ConfigFile::setConfDir(tempDir.path()));
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        connect(&server, &QTcpServer::newConnection, &server, [&server] {
            auto *socket = server.nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [socket] {
                socket->readAll();
                const auto body = "<html>Not Found</html>"_ba;
                socket->write("HTTP/1.1 200 OK\r\nContent-Length: "_ba + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n"_ba + body);
                socket->disconnectFromHost();
            });
            connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        });
        NSISUpdater updater(QUrl(u"http://127.0.0.1:%1/update.xml"_s.arg(server.serverPort())));
        QSignalSpy available(&updater, &OCUpdater::newUpdateAvailable);
        updater.checkForUpdate();
        QTRY_COMPARE(updater.downloadState(), int(OCUpdater::DownloadTimedOut));
        QCOMPARE(available.count(), 0);
        ConfigFile cfg;
        QSettings settings(cfg.configFile(), QSettings::IniFormat);
        QVERIFY(settings.value("Updater/updateAvailable"_L1).toString().isEmpty());
    }

#ifdef HAVE_QHTTPSERVER
    void testUpdaterDownloadRedirect()
    {
        QTemporaryDir tempDir;
        ConfigFile::setConfDir(tempDir.path()); // we don't want to pollute the user's config file
        QVERIFY(tempDir.isValid());
        QDir dir(tempDir.path());

        // set up a download server that provides the version info and redirects the download request to e.g. some object storage
        QHttpServer httpServer;
        httpServer.route("/updateinfo.xml", [](const QHttpServerRequest &request, QHttpServerResponder &responder) -> void {
            auto downloadTarget = request.url();
            downloadTarget.setPath("/Nextcloud.msi");
            qInfo() << "redirecting to" << downloadTarget;

            QHttpHeaders headers;
            headers.append(QHttpHeaders::WellKnownHeader::ContentType, "application/xml"_ba);

            auto xmlResponse = "<?xml version=\"1.0\"?>\n<owncloudclient><version>600.0.0</version><versionstring>Nextcloud Client 600.0.0</versionstring><downloadurl>"_ba;
            xmlResponse.append(downloadTarget.toEncoded());
            xmlResponse.append("</downloadurl><web>https://nextcloud.com/install</web></owncloudclient>"_ba);

            responder.write(xmlResponse, headers);
        });
        httpServer.route("/Nextcloud.msi", [](QHttpServerResponder &responder) -> void {
            QHttpHeaders headers;
            headers.append(QHttpHeaders::WellKnownHeader::Location, "/storage/blob/42?signature=1234abcd&signatureVersion=2026-01-21"_ba);
            responder.write(""_ba, headers, QHttpServerResponder::StatusCode::Found);
        });

        bool redirectHit = false;
        httpServer.route("/storage/blob/42", [&redirectHit](QHttpServerResponder &responder) -> void {
            QHttpHeaders headers;
            headers.append(QHttpHeaders::WellKnownHeader::ContentType, "application/octet-stream"_ba);
            redirectHit = true;

            responder.write("This would be the installer"_ba, headers);
        });

        QTcpServer tcpServer;
        QVERIFY(tcpServer.listen(QHostAddress::LocalHost));
        QVERIFY(httpServer.bind(&tcpServer));
        const QString baseUrl = "http://%1:%2"_L1.arg(tcpServer.serverAddress().toString(), QString::number(tcpServer.serverPort()));
        qInfo() << "Listening on" << baseUrl;

        NSISUpdater updater(QUrl("%1/updateinfo.xml"_L1.arg(baseUrl)));
        QSignalSpy downloadAvailableSpy(&updater, &OCUpdater::newUpdateAvailable);
        updater.checkForUpdate();
        downloadAvailableSpy.wait();
        QCOMPARE(downloadAvailableSpy.size(), 1);
        QVERIFY(redirectHit);

        ConfigFile cfg;
        QSettings settings(cfg.configFile(), QSettings::IniFormat);
        const auto downloadedUpdateFilePath = settings.value("Updater/updateAvailable"_L1).toString(); // anonymous const in ocupdater.cpp
        const auto expectedUpdateFilePath = FileSystem::joinPath(cfg.configPath(), "Nextcloud.msi");
        QCOMPARE(downloadedUpdateFilePath, expectedUpdateFilePath);
        QFile updateFile(expectedUpdateFilePath);
        QVERIFY(updateFile.open(QIODevice::ReadOnly));
        const auto updateContents = updateFile.readAll();
        updateFile.close();
        QCOMPARE(updateContents, "This would be the installer"_ba);
    }
#endif
};

QTEST_GUILESS_MAIN(TestUpdater)
#include "testupdater.moc"
