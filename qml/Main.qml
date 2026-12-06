import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window

    visible: true
    minimumWidth: Theme.windowMinWidth
    minimumHeight: Theme.windowMinHeight
    width: 1200
    height: 800
    title: qsTr("My Video Downloader")
    color: Theme.background

    property int viewIndex: 0 // 0 = media list, 1 = browser
    property string lastSmartLink: ""

    menuBar: MenuBar {
        id: appMenuBar
        background: Rectangle { color: Theme.background }

        delegate: MenuBarItem {
            id: barItem
            implicitHeight: Theme.menuBarItemHeight
            leftPadding: 10
            rightPadding: 10
            font.pixelSize: Theme.h2

            contentItem: RowLayout {
                spacing: 4
                Text {
                    text: barItem.text
                    color: barItem.highlighted ? Theme.primary : Theme.text
                    font: barItem.font
                    verticalAlignment: Text.AlignVCenter
                }
                Text {
                    text: "▾"
                    color: barItem.highlighted ? Theme.primary : Theme.textSecondary
                    font.pixelSize: Theme.h5
                    verticalAlignment: Text.AlignVCenter
                }
            }

            background: Rectangle {
                color: barItem.highlighted ? Theme.listHovered : "transparent"
                radius: 2
            }
        }

        Menu {
            title: qsTr("File")
            MenuItem { text: qsTr("Paste Link"); onTriggered: pasteDialog.open() }
            MenuSeparator {}
            MenuItem { text: qsTr("Quit"); onTriggered: Qt.quit() }
        }
        Menu {
            title: qsTr("Edit")
            MenuItem { text: qsTr("Preferences"); onTriggered: settingsDialog.open() }
        }
        Menu {
            title: qsTr("View")
            MenuItem { text: qsTr("Media List"); onTriggered: window.viewIndex = 0 }
            MenuItem { text: qsTr("Browser"); onTriggered: window.viewIndex = 1 }
        }
        Menu {
            title: qsTr("Tools")
            MenuItem { text: qsTr("Control Panel"); onTriggered: controlPanel.open() }
            MenuItem {
                text: qsTr("Check For Updates")
                onTriggered: notif.push("info", qsTr("Updates"), qsTr("You are on the latest version."))
            }
        }
        Menu {
            title: qsTr("Help")
            MenuItem { text: qsTr("License"); onTriggered: licenseDialog.open() }
            MenuItem { text: qsTr("About"); onTriggered: aboutDialog.open() }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ---- Toolbar (height 64, radius 2) ----------------------------------
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.toolbarHeight

            Rectangle {
                anchors.fill: parent
                color: Theme.surface
                radius: Theme.radiusToolbar
                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 1
                    color: Theme.delimiter
                }
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.spaceM
                anchors.rightMargin: Theme.spaceM
                spacing: Theme.spaceS

                Rectangle {
                    Layout.alignment: Qt.AlignVCenter
                    width: 32
                    height: 32
                    radius: Theme.radiusPanelItem
                    color: Theme.primary
                    Text {
                        anchors.centerIn: parent
                        text: "↓"
                        color: Theme.primaryText
                        font.pixelSize: 18
                        font.weight: Font.Medium
                    }
                }

                PrimaryButton {
                    text: qsTr("Paste Link")
                    onClicked: pasteDialog.open()
                }

                AppSwitch {
                    text: qsTr("Enable Smart Mode to download links in one click")
                    checked: settings.smartMode
                    onToggled: settings.smartMode = checked
                }

                Item { Layout.fillWidth: true }

                IconButton {
                    icon.name: "preferences"
                    text: qsTr("Preferences")
                    onClicked: settingsDialog.open()
                }
                IconButton {
                    icon.name: "control-panel"
                    text: qsTr("Control Panel")
                    onClicked: controlPanel.open()
                }
            }
        }

        // ---- Content --------------------------------------------------------
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: window.viewIndex

            MediaList {}
            Browser {}
        }
    }

    // Round browser toggle, bottom-right (mirrors the reference shell).
    RoundButton {
        id: browserToggle
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: Theme.spaceL
        width: 56
        height: 56
        radius: 28
        padding: 0

        contentItem: Item {
            Image {
                anchors.centerIn: parent
                width: 26
                height: 26
                source: "qrc:/qt/qml/MyVideoDownloader/resources/icons/browser-white.svg"
                visible: window.viewIndex === 0
            }
            Text {
                anchors.centerIn: parent
                visible: window.viewIndex === 1
                text: "✕"
                color: Theme.primaryText
                font.pixelSize: 22
                font.weight: Font.Medium
            }
        }
        background: Rectangle {
            radius: 28
            color: browserToggle.hovered ? Theme.primaryDark : Theme.primary
        }

        onClicked: window.viewIndex = window.viewIndex === 1 ? 0 : 1
    }

    // Drag & drop URLs / .txt files anywhere on the window.
    DropArea {
        anchors.fill: parent
        onDropped: function(drop) {
            const links = []
            if (drop.urls && drop.urls.length > 0)
                links.push(...drop.urls)
            if (drop.text && drop.text.length > 0) {
                for (const line of drop.text.split(/\r?\n/)) {
                    const t = line.trim()
                    if (t.length > 0) links.push(t)
                }
            }
            for (const link of links)
                downloadManager.pasteUrl(String(link))
            if (links.length === 0 && drop.hasText)
                downloadManager.pasteUrl(drop.text)
        }
    }

    // Smart Mode: watch the clipboard while enabled.
    Timer {
        interval: 1500
        running: settings.smartMode
        repeat: true
        onTriggered: {
            const value = clipboard.text().trim()
            if (!value || value === window.lastSmartLink)
                return
            if (value.length > 4096 || value.includes("\n"))
                return
            if (!downloadManager.supportsUrl(value))
                return
            window.lastSmartLink = value
            downloadManager.pasteUrl(value)
            notif.push("info", qsTr("Smart Mode"), qsTr("Added from clipboard."))
        }
    }

    // ---- Overlays -----------------------------------------------------------
    NotificationStack {
        id: notif
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: Theme.spaceL
    }

    Popup {
        id: controlPanel
        modal: false
        width: Theme.controlPanelWidth
        height: Math.min(parent.height, Theme.controlPanelMinHeight + 40)
        x: parent.width - width
        y: 0
        padding: 0
        closePolicy: Popup.CloseOnPressOutside | Popup.CloseOnEscape
        background: Rectangle { color: "transparent" }
        ControlPanel {
            id: controlPanelContent
            anchors.fill: parent
        }
    }

    PasteDialog { id: pasteDialog }
    SettingsDialog { id: settingsDialog }
    LicenseDialog { id: licenseDialog }
    AboutDialog { id: aboutDialog }
    ConvertDialog { id: convertDialog }
    FfmpegDialog { id: ffmpegDialog }

    Shortcut { sequences: [StandardKey.Paste]; onActivated: pasteDialog.open() }
    Shortcut { sequence: "Ctrl+B"; onActivated: window.viewIndex = window.viewIndex === 1 ? 0 : 1 }
    Shortcut { sequences: [StandardKey.Preferences]; onActivated: settingsDialog.open() }

    Component.onCompleted: {
        Theme.mode = settings.theme
        downloadManager.toast.connect(function(title, message, type) {
            if (settings.notificationsEnabled)
                notif.push(type, title, message)
            if (type === "error" && message.indexOf("ffmpeg") >= 0)
                ffmpegDialog.open()
        })
        subscriptionManager.message.connect(function(title, message, type) {
            if (settings.notificationsEnabled)
                notif.push(type, title, message)
        })
        appActions.convertRequested.connect(function(id) {
            convertDialog.itemId = id
            convertDialog.open()
        })
        controlPanelContent.openPreferences.connect(settingsDialog.open)
        controlPanelContent.openLicense.connect(licenseDialog.open)
    }
}
