/*
 * SPDX-FileCopyrightText: 2023 Nextcloud GmbH and Nextcloud contributors
 * SPDX-FileCopyrightText: 2018 ownCloud, Inc.
 * SPDX-License-Identifier: CC0-1.0
 * 
 * This software is in the public domain, furnished "as is", without technical
 * support, and with no warranty, express or implied, as to its usefulness for
 * any purpose.
 */

#include "syncenginetestutils.h"
#include <QtTest>
#include <syncengine.h>
#include <syncresult.h>

using namespace OCC;


class TestSelectiveSync : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        Logger::instance()->setLogFlush(true);
        Logger::instance()->setLogDebug(true);

        QStandardPaths::setTestModeEnabled(true);
    }

    void testSelectiveSyncBigFolders()
    {
        FakeFolder fakeFolder { FileInfo::A12_B12_C12_S12() };
        SyncOptions options;
        options._newBigFolderSizeLimit = 20000; // 20 K
        fakeFolder.syncEngine().setSyncOptions(options);

        QStringList sizeRequests;
        fakeFolder.setServerOverride([&](QNetworkAccessManager::Operation, const QNetworkRequest &req, QIODevice *device)
                                         -> QNetworkReply * {
            // Record what path we are querying for the size
            if (req.attribute(QNetworkRequest::CustomVerbAttribute).toString() == "PROPFIND") {
                if (device->readAll().contains("<size ")) {
                    sizeRequests << req.url().path();
                }
            }
            return nullptr;
        });

        QSignalSpy newBigFolder(&fakeFolder.syncEngine(), &SyncEngine::newBigFolder);

        QCOMPARE(fakeFolder.currentLocalState(), fakeFolder.currentRemoteState());

        fakeFolder.remoteModifier().createDir("A/newBigDir");
        fakeFolder.remoteModifier().createDir("A/newBigDir/subDir");
        fakeFolder.remoteModifier().insert("A/newBigDir/subDir/bigFile", options._newBigFolderSizeLimit + 10);
        fakeFolder.remoteModifier().insert("A/newBigDir/subDir/smallFile", 10);

        fakeFolder.remoteModifier().createDir("B/newSmallDir");
        fakeFolder.remoteModifier().createDir("B/newSmallDir/subDir");
        fakeFolder.remoteModifier().insert("B/newSmallDir/subDir/smallFile", 10);

        // Because the test system don't do that automatically
        fakeFolder.remoteModifier().find("A/newBigDir")->extraDavProperties = "<oc:size>20020</oc:size>";
        fakeFolder.remoteModifier().find("A/newBigDir/subDir")->extraDavProperties = "<oc:size>20020</oc:size>";
        fakeFolder.remoteModifier().find("B/newSmallDir")->extraDavProperties = "<oc:size>10</oc:size>";
        fakeFolder.remoteModifier().find("B/newSmallDir/subDir")->extraDavProperties = "<oc:size>10</oc:size>";

        QVERIFY(fakeFolder.syncOnce());

        QCOMPARE(newBigFolder.count(), 1);
        QCOMPARE(newBigFolder.first()[0].toString(), QStringLiteral("A/newBigDir"));
        QCOMPARE(newBigFolder.first()[1].toBool(), false);
        newBigFolder.clear();

        QCOMPARE(sizeRequests.count(), 2); // "A/newBigDir" and "B/newSmallDir";
        QCOMPARE(sizeRequests.filter("/subDir").count(), 0); // at no point we should request the size of the subdirs
        sizeRequests.clear();

        auto oldSync = fakeFolder.currentLocalState();
        // syncing again should do the same
        fakeFolder.syncEngine().journal()->schedulePathForRemoteDiscovery(QStringLiteral("A/newBigDir"));
        QVERIFY(fakeFolder.syncOnce());
        QCOMPARE(fakeFolder.currentLocalState(), oldSync);
        QCOMPARE(newBigFolder.count(), 1); // (since we don't have a real Folder, the files were not added to any list)
        newBigFolder.clear();
        QCOMPARE(sizeRequests.count(), 1); // "A/newBigDir";
        sizeRequests.clear();

        // Simulate that we accept all files by setting a wildcard white list
        fakeFolder.syncEngine().journal()->setSelectiveSyncList(SyncJournalDb::SelectiveSyncWhiteList,
            QStringList() << QLatin1String("/"));
        fakeFolder.syncEngine().journal()->schedulePathForRemoteDiscovery(QStringLiteral("A/newBigDir"));
        QVERIFY(fakeFolder.syncOnce());
        QCOMPARE(newBigFolder.count(), 0);
        QCOMPARE(sizeRequests.count(), 0);
        QCOMPARE(fakeFolder.currentLocalState(), fakeFolder.currentRemoteState());
    }

    void testFolderLeavingThisComputerIsRemovedItemByItem()
    {
        FakeFolder fakeFolder{FileInfo{}};
        fakeFolder.remoteModifier().mkdir("P");
        fakeFolder.remoteModifier().mkdir("P/sub");
        fakeFolder.remoteModifier().insert("P/a", 10);
        fakeFolder.remoteModifier().insert("P/b", 20);
        fakeFolder.remoteModifier().insert("P/sub/c", 30);
        fakeFolder.remoteModifier().insert("other", 5);
        QVERIFY(fakeFolder.syncOnce());
        const auto remoteBefore = fakeFolder.currentRemoteState();

        // Each completion is noted with how many turns of the event loop went by: one item per turn.
        auto turns = 0;
        QTimer turnCounter;
        turnCounter.setInterval(0);
        connect(&turnCounter, &QTimer::timeout, &turnCounter, [&turns] {
            ++turns;
        });
        turnCounter.start();
        QStringList completed;
        QList<int> completedAtTurn;
        connect(&fakeFolder.syncEngine(), &SyncEngine::itemCompleted, &fakeFolder.syncEngine(), [&](const SyncFileItemPtr &item) {
            QCOMPARE(item->_instruction, CSYNC_INSTRUCTION_REMOVE);
            QCOMPARE(item->_status, SyncFileItem::Success);
            QVERIFY(item->_isSelectiveSync);
            completed.append(item->_file);
            completedAtTurn.append(turns);
        });

        fakeFolder.syncEngine().journal()->setSelectiveSyncList(SyncJournalDb::SelectiveSyncBlackList, {"P/"});
        fakeFolder.syncEngine().journal()->schedulePathForRemoteDiscovery(QByteArrayLiteral("P/"));
        QVERIFY(fakeFolder.syncOnce());

        // The files one by one, each in its own turn; then the emptied folders, the deepest first.
        QCOMPARE(completed.size(), 5);
        QCOMPARE((QSet<QString>{completed[0], completed[1], completed[2]}), (QSet<QString>{"P/a", "P/b", "P/sub/c"}));
        QCOMPARE(completed[3], QStringLiteral("P/sub"));
        QCOMPARE(completed[4], QStringLiteral("P"));
        for (auto i = 1; i < 3; ++i) {
            QVERIFY(completedAtTurn[i] > completedAtTurn[i - 1]);
        }
        QVERIFY(!fakeFolder.currentLocalState().find("P"));
        QVERIFY(fakeFolder.currentLocalState().find("other"));
        QCOMPARE(fakeFolder.currentRemoteState(), remoteBefore); // nothing deleted in the server
        SyncJournalFileRecord record;
        for (const auto *path : {"P", "P/a", "P/sub", "P/sub/c"}) {
            QVERIFY(fakeFolder.syncJournal().getFileRecord(QByteArray(path), &record));
            QVERIFY(!record.isValid());
        }
    }

    void testFolderLeavingThisComputerFinishesAfterAnInterruption()
    {
        FakeFolder fakeFolder{FileInfo{}};
        fakeFolder.remoteModifier().mkdir("P");
        for (const auto *name : {"P/a", "P/b", "P/c", "P/d"}) {
            fakeFolder.remoteModifier().insert(name, 10);
        }
        QVERIFY(fakeFolder.syncOnce());

        // Stopped after the first file: the rest stays, and the folder too.
        QStringList completed;
        auto connection = connect(&fakeFolder.syncEngine(), &SyncEngine::itemCompleted, &fakeFolder.syncEngine(), [&](const SyncFileItemPtr &item) {
            completed.append(item->_file);
            if (completed.size() == 1) {
                fakeFolder.syncEngine().abort();
            }
        });
        fakeFolder.syncEngine().journal()->setSelectiveSyncList(SyncJournalDb::SelectiveSyncBlackList, {"P/"});
        fakeFolder.syncEngine().journal()->schedulePathForRemoteDiscovery(QByteArrayLiteral("P/"));
        QVERIFY(!fakeFolder.syncOnce());
        QCOMPARE(completed.size(), 1);
        QVERIFY(fakeFolder.currentLocalState().find("P"));
        auto left = 0;
        for (const auto *name : {"P/a", "P/b", "P/c", "P/d"}) {
            left += fakeFolder.currentLocalState().find(name) ? 1 : 0;
        }
        QCOMPARE(left, 3);

        // The next sync removes what is left.
        disconnect(connection);
        QVERIFY(fakeFolder.syncOnce());
        QVERIFY(!fakeFolder.currentLocalState().find("P"));
        QVERIFY(fakeFolder.currentRemoteState().find("P/a"));
    }

    // What leaves this computer because its folder is no longer chosen was not deleted (it stays in the server),
    // so the sync result, which feeds the "N files have been removed" notification, does not count it.
    void testFolderLeavingThisComputerIsNotCountedAsRemoved()
    {
        FakeFolder fakeFolder{FileInfo{}};
        fakeFolder.remoteModifier().mkdir("P");
        fakeFolder.remoteModifier().insert("P/a");
        fakeFolder.remoteModifier().insert("P/b");
        fakeFolder.remoteModifier().insert("gone");
        QVERIFY(fakeFolder.syncOnce());

        SyncResult result;
        connect(&fakeFolder.syncEngine(), &SyncEngine::itemCompleted, &fakeFolder.syncEngine(), [&result](const SyncFileItemPtr &item) {
            result.processCompletedItem(item);
        });
        fakeFolder.syncEngine().journal()->setSelectiveSyncList(SyncJournalDb::SelectiveSyncBlackList, {"P/"});
        fakeFolder.syncEngine().journal()->schedulePathForRemoteDiscovery(QByteArrayLiteral("P/"));
        QVERIFY(fakeFolder.syncOnce());
        QVERIFY(!fakeFolder.currentLocalState().find("P"));
        QCOMPARE(result.numRemovedItems(), 0);
        QVERIFY(!result.firstItemDeleted());

        // A file deleted in the server is still a removal.
        fakeFolder.remoteModifier().remove("gone");
        QVERIFY(fakeFolder.syncOnce());
        QCOMPARE(result.numRemovedItems(), 1);
        QCOMPARE(result.firstItemDeleted()->_file, QStringLiteral("gone"));
    }

    void testRestoreSubFolderForDataFingerPrint()
    {
        const auto mkcolVerb = QByteArray{"MKCOL"};
        FakeFolder fakeFolder{{}};
        fakeFolder.localModifier().mkdir("topFolder");
        fakeFolder.localModifier().mkdir("topFolder/subFolder");
        fakeFolder.localModifier().insert("topFolder/subFolder/a");
        fakeFolder.remoteModifier().extraDavProperties = "<oc:data-fingerprint>initial_finger_print</oc:data-fingerprint>";

        QVERIFY(fakeFolder.syncOnce());

        auto mkdirRequestsCounter = 0;
        fakeFolder.setServerOverride([&mkdirRequestsCounter, mkcolVerb](QNetworkAccessManager::Operation, const QNetworkRequest &req, QIODevice *device)
                                         -> QNetworkReply * {
            Q_UNUSED(device)

            if (req.attribute(QNetworkRequest::CustomVerbAttribute) == mkcolVerb) {
                ++mkdirRequestsCounter;
            }
            qDebug() << req.attribute(QNetworkRequest::CustomVerbAttribute);

            return nullptr;
        });

        fakeFolder.syncEngine().journal()->setSelectiveSyncList(SyncJournalDb::SelectiveSyncBlackList,
                                                                QStringList() << QLatin1String("topFolder"));
        fakeFolder.remoteModifier().extraDavProperties = "<oc:data-fingerprint>changed_finger_print</oc:data-fingerprint>";

        QVERIFY(fakeFolder.syncOnce());
        QCOMPARE(mkdirRequestsCounter, 0);
    }
};

QTEST_GUILESS_MAIN(TestSelectiveSync)
#include "testselectivesync.moc"
