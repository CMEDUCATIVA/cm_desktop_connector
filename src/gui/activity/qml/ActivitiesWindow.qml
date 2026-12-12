/*
 * SPDX-FileCopyrightText: 2026 Nextcloud GmbH and Nextcloud contributors
 * SPDX-FileCopyrightText: 2026 CMEDUCATIVA
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

// CM Desktop Connector: the main window («Abrir CM Desktop Connector»), as the program's panel. From top to bottom:
// 1) header with the icon, the account and «⋯» (Settings, Help, Log out, Quit); 2) the sync state, large, with what to do
// (no folder → Choose folder; syncing → progress and Pause; paused → Resume; up to date → Sync now; errors → Retry);
// 3) three shortcuts (open folder, manage projects in the CDE, open the CDE); 4) the projects on this computer (the top
// folders of the sync folder) with «Open»; 5) recent activity (the existing list, with errors); 6) the local folder.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import Style
import com.nextcloud.desktopclient as NC
import "../.."

WizardStyledWindow {
    id: root

    property var account: null
    property var activityUser: null
    property var activityModel: null
    property var syncStatusModel: null
    readonly property string headline: qsTr("Activities")

    // State of the panel
    readonly property bool noFolder: root.account ? !root.account.hasLocalFolder : true
    readonly property bool syncing: root.syncStatusModel ? root.syncStatusModel.syncing : false
    readonly property bool paused: root.syncStatusModel
        ? root.syncStatusModel.syncStatusString === qsTranslate("OCC::SyncStatusSummary", "Sync paused") : false
    readonly property bool withErrors: root.account ? (!root.account.syncStatusOk && !root.syncing && !root.paused && !root.noFolder) : false
    readonly property string panelState: root.noFolder ? "nofolder" : root.syncing ? "sync" : root.paused ? "paused" : root.withErrors ? "error" : "ok"
    property var projects: []
    property string localPath: ""

    readonly property var stateColors: ({
        nofolder: { bg: "#fff8e6", border: "#f0d58a", dot: "#c58b00", glyph: "!" },
        sync: { bg: "#eef5fb", border: "#d8e7f1", dot: "#0076b5", glyph: "⟳" },
        paused: { bg: "#f5f8fa", border: "#e1e8ee", dot: "#6e7781", glyph: "II" },
        error: { bg: "#fff0f0", border: "#f3c2c2", dot: "#c62828", glyph: "✕" },
        ok: { bg: "#effaf2", border: "#bfe5c9", dot: "#2d7b41", glyph: "✓" }
    })

    title: "CM Desktop Connector"
    width: Style.activitiesWindowWidth
    height: Style.activitiesWindowHeight
    minimumWidth: Style.wizardStandaloneWindowMinimumWidth
    minimumHeight: Style.wizardStandaloneWindowMinimumHeight

    function refresh() {
        root.localPath = NC.Systray.localFolderPath()
        root.projects = NC.Systray.localProjects()
    }

    function resetActivityList() {
        activityList.positionAtTop()
        newActivitiesButtonLoader.active = false
        refresh()
    }

    Shortcut {
        sequences: [StandardKey.Cancel]
        onActivated: root.close()
    }

    Component.onCompleted: resetActivityList()

    onVisibleChanged: {
        if (visible) {
            resetActivityList()
        }
    }

    onActiveChanged: {
        if (active) {
            resetActivityList()
        }
    }

    onSyncingChanged: refresh()
    onNoFolderChanged: refresh()

    Timer {
        interval: 30000
        running: root.visible
        repeat: true
        onTriggered: root.refresh()
    }

    component PanelButton: Button {
        id: panelButton
        property bool primary: false
        hoverEnabled: true
        implicitHeight: 32
        leftPadding: 14
        rightPadding: 14
        font.pixelSize: Style.pixelSize + 1
        contentItem: Text {
            text: panelButton.text
            font: panelButton.font
            color: panelButton.primary ? "#ffffff" : Style.wizardPrimaryText
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
        background: Rectangle {
            radius: 6
            color: panelButton.primary ? (panelButton.down ? Style.wizardPrimaryButtonPressed : Style.wizardPrimaryButtonBackground)
                                       : (panelButton.down ? Style.wizardSecondaryButtonPressed : Style.wizardSecondaryButtonBackground)
            opacity: panelButton.enabled ? 1 : 0.5
        }
        Accessible.name: text
    }

    component Shortcut3: Button {
        id: shortcutButton
        property string subtitle: ""
        property string glyph: ""
        hoverEnabled: true
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        implicitHeight: 56
        padding: 10
        contentItem: RowLayout {
            spacing: 10
            Text {
                text: shortcutButton.glyph
                font.pixelSize: 18
                color: "#2b659a"
                Layout.alignment: Qt.AlignTop
            }
            ColumnLayout {
                spacing: 1
                Layout.fillWidth: true
                Text {
                    text: shortcutButton.text
                    font.bold: true
                    font.pixelSize: Style.pixelSize + 1
                    color: Style.wizardPrimaryText
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                Text {
                    text: shortcutButton.subtitle
                    font.pixelSize: Style.pixelSize - 1
                    color: Style.wizardSecondaryText
                    elide: Text.ElideMiddle
                    Layout.fillWidth: true
                }
            }
        }
        background: Rectangle {
            radius: 8
            color: shortcutButton.hovered ? Style.wizardSelectedBackground : Style.wizardRowBackground
            border.color: shortcutButton.hovered ? Style.wizardSelectedBorder : Style.wizardRowBorder
            opacity: shortcutButton.enabled ? 1 : 0.5
        }
        Accessible.name: text
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: Style.wizardWindowMargin
        anchors.rightMargin: Style.wizardWindowMargin
        anchors.topMargin: Style.wizardWindowTopMargin
        anchors.bottomMargin: Style.wizardWindowMargin
        spacing: 12

        // 1) Header
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Image {
                source: "qrc:/client/theme/colored/CMDesktopConnector-icon.svg"
                sourceSize.width: 30
                sourceSize.height: 30
                Layout.preferredWidth: 30
                Layout.preferredHeight: 30
            }
            ColumnLayout {
                spacing: 0
                Layout.fillWidth: true
                Text {
                    text: "CM Desktop Connector"
                    font.bold: true
                    font.pixelSize: Style.pixelSize + 5
                    color: Style.wizardPrimaryText
                }
                Text {
                    text: root.account ? root.account.name + " · " + root.account.server : ""
                    font.pixelSize: Style.pixelSize
                    color: Style.wizardSecondaryText
                    elide: Text.ElideMiddle
                    Layout.fillWidth: true
                }
            }
            ToolButton {
                id: moreButton
                text: "⋯"
                font.pixelSize: 18
                Accessible.name: qsTr("More options")
                onClicked: moreMenu.open()
                Menu {
                    id: moreMenu
                    y: moreButton.height
                    MenuItem { text: qsTranslate("OCC::Systray", "Settings"); onTriggered: NC.Systray.openSettings() }
                    MenuItem { text: qsTranslate("OCC::Systray", "Help"); onTriggered: NC.Systray.openHelp() }
                    MenuSeparator {}
                    MenuItem {
                        text: qsTr("Log out")
                        enabled: root.account ? root.account.canLogout : false
                        onTriggered: root.account.logout()
                    }
                    MenuItem { text: qsTranslate("OCC::Systray", "Exit %1").arg("CM Desktop Connector"); onTriggered: NC.Systray.shutdown() }
                }
            }
        }

        // 2) The state, large, with its action
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: stateRow.implicitHeight + 24
            radius: 8
            color: root.stateColors[root.panelState].bg
            border.color: root.stateColors[root.panelState].border

            RowLayout {
                id: stateRow
                anchors.fill: parent
                anchors.margins: 12
                spacing: 12
                Rectangle {
                    width: 34
                    height: 34
                    radius: 17
                    color: root.stateColors[root.panelState].dot
                    Layout.alignment: Qt.AlignTop
                    Text {
                        anchors.centerIn: parent
                        text: root.stateColors[root.panelState].glyph
                        color: "#ffffff"
                        font.bold: true
                        font.pixelSize: 15
                    }
                }
                ColumnLayout {
                    spacing: 2
                    Layout.fillWidth: true
                    Text {
                        text: root.noFolder ? qsTr("This computer is not syncing yet")
                              : (root.syncStatusModel ? root.syncStatusModel.syncStatusString : "")
                        font.bold: true
                        font.pixelSize: Style.pixelSize + 3
                        color: Style.wizardPrimaryText
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                    Text {
                        text: root.noFolder ? qsTr("Your account is connected, but the folder where your projects are saved has not been chosen yet.")
                              : root.panelState === "ok" ? qsTr("%n project(s) on this computer", "", root.projects.length)
                              : root.panelState === "paused" ? qsTr("Changes in the CDE do not reach this computer until you resume.")
                              : (root.syncStatusModel ? root.syncStatusModel.syncStatusDetailString : "")
                        visible: text !== ""
                        font.pixelSize: Style.pixelSize
                        color: Style.wizardSecondaryText
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                    ProgressBar {
                        visible: root.syncing
                        value: root.syncStatusModel ? root.syncStatusModel.syncProgress : 0
                        Layout.fillWidth: true
                        Layout.topMargin: 6
                    }
                }
                PanelButton {
                    primary: root.panelState === "nofolder" || root.panelState === "paused" || root.panelState === "error"
                    text: root.panelState === "nofolder" ? qsTr("Choose folder")
                          : root.panelState === "sync" ? qsTranslate("OCC::Systray", "Pause sync")
                          : root.panelState === "paused" ? qsTranslate("OCC::Systray", "Resume sync")
                          : root.panelState === "error" ? qsTr("Retry")
                          : qsTr("Sync now")
                    Layout.alignment: Qt.AlignVCenter
                    onClicked: {
                        if (root.panelState === "nofolder") {
                            NC.Systray.openSettings()
                        } else if (root.panelState === "sync") {
                            NC.Systray.pauseAllFolders()
                        } else if (root.panelState === "paused") {
                            NC.Systray.resumeAllFolders()
                        } else {
                            NC.Systray.syncNow()
                        }
                    }
                }
            }
        }

        // 3) Shortcuts
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Shortcut3 {
                glyph: "📁"
                text: qsTr("Open folder")
                subtitle: root.noFolder ? qsTr("No folder yet") : root.localPath
                enabled: !root.noFolder
                onClicked: root.account.openLocalFolder()
            }
            Shortcut3 {
                glyph: "☰"
                text: qsTr("Manage projects")
                subtitle: qsTr("Choose which projects this computer downloads")
                onClicked: NC.Systray.openManageProjects()
            }
            Shortcut3 {
                glyph: "🌐"
                text: qsTr("Open the CDE")
                subtitle: root.account ? root.account.server.split("/")[0] : ""
                onClicked: NC.Systray.openServerInBrowser()
            }
        }

        // 4) Projects on this computer
        RowLayout {
            Layout.fillWidth: true
            Text {
                text: qsTr("Projects on this computer") + "  <font color=\"#666\">(" + root.projects.length + ")</font>"
                textFormat: Text.StyledText
                font.bold: true
                font.pixelSize: Style.pixelSize + 1
                color: Style.wizardPrimaryText
                Layout.fillWidth: true
            }
            Label {
                text: "<a href=\"#\">" + qsTr("Manage…") + "</a>"
                textFormat: Text.StyledText
                linkColor: "#2b659a"
                onLinkActivated: NC.Systray.openManageProjects()
            }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: root.projects.length === 0 ? 56 : Math.min(root.projects.length, 3) * 44
            radius: 8
            border.color: Style.wizardRowBorder
            color: Style.wizardWindowBackground
            clip: true

            Text {
                anchors.centerIn: parent
                visible: root.projects.length === 0
                text: root.noFolder ? qsTr("Choose the folder and the projects you mark in the CDE will download.")
                                    : qsTr("No projects yet: mark them in «Manage projects».")
                color: Style.wizardSecondaryText
                font.pixelSize: Style.pixelSize
            }
            ListView {
                anchors.fill: parent
                anchors.margins: 1
                visible: root.projects.length > 0
                model: root.projects
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                delegate: Rectangle {
                    width: ListView.view.width
                    height: 44
                    color: "transparent"
                    Rectangle {
                        anchors.top: parent.top
                        width: parent.width
                        height: index === 0 ? 0 : 1
                        color: Style.wizardRowBorder
                    }
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 8
                        spacing: 10
                        Rectangle { width: 18; height: 13; radius: 2; color: "#e8b62d" }
                        Text {
                            text: modelData.name
                            font.pixelSize: Style.pixelSize + 1
                            color: Style.wizardPrimaryText
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        PanelButton {
                            text: qsTr("Open")
                            implicitHeight: 28
                            onClicked: NC.Systray.openLocalPath(modelData.path)
                        }
                    }
                }
            }
        }

        // 5) Recent activity (the existing list, with errors and their reason)
        Text {
            text: qsTr("Recent activity")
            font.bold: true
            font.pixelSize: Style.pixelSize + 1
            color: Style.wizardPrimaryText
        }
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ActivityList {
                id: activityList
                objectName: "activityList"

                anchors.fill: parent
                activeFocusOnTab: true
                accentColor: root.account ? root.account.accentColor : Style.accentColor
                model: root.activityModel
                onOpenFile: Qt.openUrlExternally(filePath)
                onActivityItemClicked: {
                    if (root.activityModel) {
                        root.activityModel.slotTriggerDefaultAction(index)
                    }
                }

                Connections {
                    target: root.activityModel

                    function onInteractiveActivityReceived() {
                        if (!activityList.atYBeginning) {
                            newActivitiesButtonLoader.active = true
                        }
                    }
                }
            }

            Loader {
                id: newActivitiesButtonLoader
                objectName: "newActivitiesButtonLoader"

                anchors.top: activityList.top
                anchors.topMargin: Style.smallSpacing
                anchors.horizontalCenter: activityList.horizontalCenter
                width: Style.newActivitiesButtonWidth
                height: Style.newActivitiesButtonHeight
                z: 1
                active: false

                sourceComponent: Button {
                    id: newActivitiesButton

                    anchors.fill: parent
                    hoverEnabled: true
                    padding: Style.smallSpacing
                    text: qsTr("New activities")
                    icon.source: "image://svgimage-custom-color/expand-less-black.svg/" + Style.currentUserHeaderTextColor
                    icon.width: Style.activityListButtonIconSize
                    icon.height: Style.activityListButtonIconSize
                    Accessible.role: Accessible.Button
                    Accessible.name: text
                    Accessible.onPressAction: newActivitiesButton.clicked()
                    onClicked: {
                        activityList.scrollToTop()
                        newActivitiesButtonLoader.active = false
                    }

                    Timer {
                        id: newActivitiesButtonDisappearTimer

                        interval: Style.newActivityButtonDisappearTimeout
                        running: newActivitiesButtonLoader.active && !newActivitiesButton.hovered
                        repeat: false
                        onTriggered: fadeoutActivitiesButtonDisappear.running = true
                    }

                    OpacityAnimator {
                        id: fadeoutActivitiesButtonDisappear

                        target: newActivitiesButton
                        from: 1
                        to: 0
                        duration: Style.newActivityButtonDisappearFadeTimeout
                        loops: 1
                        running: false
                        onFinished: newActivitiesButtonLoader.active = false
                    }
                }
            }
        }

        // 6) The local folder
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: Style.wizardRowBorder
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Text {
                text: "📁  " + (root.noFolder ? qsTr("No local folder") : root.localPath)
                font.pixelSize: Style.pixelSize
                color: Style.wizardSecondaryText
                elide: Text.ElideMiddle
                Layout.fillWidth: true
            }
            Label {
                text: "<a href=\"#\">" + (root.noFolder ? qsTr("Choose") : qsTr("Change")) + "</a>"
                textFormat: Text.StyledText
                linkColor: "#2b659a"
                onLinkActivated: NC.Systray.openSettings()
            }
        }
    }
}
