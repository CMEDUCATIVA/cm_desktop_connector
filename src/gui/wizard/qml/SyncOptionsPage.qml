/*
 * SPDX-FileCopyrightText: 2026 Nextcloud GmbH and Nextcloud contributors
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Style
import com.nextcloud.desktopclient
import "../../tray"

Item {
    id: root

    required property var controller
    readonly property string serverLabel: root.controller.serverDisplayName !== ""
        ? root.controller.serverDisplayName
        : root.controller.serverUrl.replace(/^https?:\/\//, "").replace(/\/$/, "")
    readonly property color primaryTextColor: Style.wizardPrimaryText
    readonly property color hintTextColor: Style.wizardSecondaryText

    Component.onCompleted: {
        if (root.controller.canUseVirtualFiles && root.controller.syncMode !== AccountWizardController.VirtualFiles) {
            root.controller.setSyncMode(AccountWizardController.VirtualFiles)
        }
    }

    // The options never hide behind the footer buttons: the page scrolls when it does not fit (small window, larger
    // fonts or Windows display scaling).
    ScrollView {
        id: scroller
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        contentHeight: pageColumn.implicitHeight + 24 + 16

    ColumnLayout {
        id: pageColumn
        x: 28
        y: 20
        width: scroller.availableWidth - 56
        spacing: Style.extraSmallSpacing

        // Who is connecting, in one compact row (the window keeps the same size on every step).
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Item {
                Layout.preferredWidth: 44
                Layout.preferredHeight: 44

                Rectangle {
                    anchors.fill: parent
                    radius: width / 2
                    color: Style.wizardAvatarPlaceholder
                    visible: accountAvatar.status !== Image.Ready

                    EnforcedPlainTextLabel {
                        anchors.centerIn: parent
                        text: root.controller.userDisplayName !== "" ? root.controller.userDisplayName.charAt(0).toUpperCase() : ""
                        color: root.primaryTextColor
                        font.pixelSize: Style.pixelSize + 10
                        font.bold: true
                    }
                }

                Image {
                    id: accountAvatar
                    anchors.fill: parent
                    source: root.controller.avatarUrl
                    sourceSize.width: 44
                    sourceSize.height: 44
                    fillMode: Image.PreserveAspectCrop
                    cache: false
                    visible: status === Image.Ready
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                SelectablePlainTextLabel {
                    text: root.controller.userDisplayName
                    color: root.primaryTextColor
                    font.pixelSize: Style.pixelSize + 4
                    font.bold: true
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }

                SelectablePlainTextLabel {
                    text: root.serverLabel
                    color: root.hintTextColor
                    font.pixelSize: Style.pixelSize
                    Layout.fillWidth: true
                    wrapMode: TextEdit.Wrap
                }
            }
        }

        // Only virtual files (UI-66 2.7): no «Synchronize everything» / «Choose what to sync»; the projects are chosen
        // afterwards in Settings → Projects.
        ColumnLayout {
            Layout.fillWidth: true
            Layout.topMargin: 18
            spacing: 6
            visible: root.controller.localSyncFolderRequired

            EnforcedPlainTextLabel {
                text: qsTr("Projects folder")
                color: root.primaryTextColor
                font.pixelSize: Style.pixelSize + 1
                font.bold: true
                Layout.fillWidth: true
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Style.wizardFooterButtonHeight
                    radius: 6
                    border.width: 1
                    border.color: root.controller.localSyncFolderError === "" ? Style.wizardRowBorder : Style.wizardErrorBorder
                    color: Style.wizardRowBackground

                    EnforcedPlainTextLabel {
                        anchors.fill: parent
                        anchors.leftMargin: Style.standardSpacing
                        anchors.rightMargin: Style.standardSpacing
                        verticalAlignment: Text.AlignVCenter
                        text: root.controller.localSyncFolderDisplay
                        color: root.primaryTextColor
                        font.pixelSize: Style.pixelSize
                        elide: Text.ElideMiddle
                    }
                }

                WizardButton {
                    text: qsTr("Choose")
                    Layout.minimumWidth: Style.wizardInlineButtonMinimumWidth
                    Layout.preferredHeight: Style.wizardFooterButtonHeight
                    enabled: !root.controller.busy
                    onClicked: root.controller.chooseLocalSyncFolder()
                }
            }

            EnforcedPlainTextLabel {
                text: root.controller.localSyncFolderFreeSpace !== ""
                    ? qsTr("%1 · files are downloaded when you open them").arg(root.controller.localSyncFolderFreeSpace)
                    : qsTr("Files are downloaded when you open them")
                color: root.hintTextColor
                font.pixelSize: Style.pixelSize
                Layout.fillWidth: true
                elide: Text.ElideRight
            }

            EnforcedPlainTextLabel {
                visible: root.controller.localSyncFolderError !== ""
                text: root.controller.localSyncFolderError
                color: Style.wizardErrorText
                font.pixelSize: Style.pixelSize
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                maximumLineCount: 2
            }
        }

        // The options in sight, not in a separate «Advanced» panel (UI-66 2.5).
        ColumnLayout {
            Layout.fillWidth: true
            Layout.topMargin: 14
            spacing: 8

            OptionRow {
                Layout.fillWidth: true
                checkStyle: true
                title: qsTr("Start with Windows")
                description: qsTr("Opens by itself when the computer starts")
                selected: root.controller.launchOnStartup
                onClicked: root.controller.launchOnStartup = !root.controller.launchOnStartup
            }

            OptionRow {
                Layout.fillWidth: true
                visible: root.controller.explorerNavigationPaneAvailable
                checkStyle: true
                title: qsTr("Show in the Explorer navigation pane")
                description: qsTr("Your projects, one click away in any window")
                selected: root.controller.showInExplorerNavigationPane
                onClicked: root.controller.showInExplorerNavigationPane = !root.controller.showInExplorerNavigationPane
            }
        }
    }
    }
}
