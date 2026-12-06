import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import MyVideoDownloader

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

    menuBar: MenuBar {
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
            MenuItem { text: qsTr("Check For Updates"); onTriggered: notif.push("info", qsTr("Updates"), qsTr("You are on the latest version.")) }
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

        // ---- Toolbar --------------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.toolbarHeight
            anchors.leftMargin: Theme.spaceM
            anchors.rightMargin: Theme.spaceM
            spacing: Theme.spaceS

            Rectangle {
                Layout.alignment: Qt.AlignVCenter
                width: parent.height - 16
                height: width
                radius: 6
                color: Theme.primary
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

        // ---- Content --------------------------------------------------------
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: window.viewIndex

            MediaList {}
            Browser {}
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
        height: parent.height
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

    Component.onCompleted: {
        Theme.mode = settings.theme
        downloadManager.toast.connect(function(title, message, type) {
            if (settings.notificationsEnabled)
                notif.push(type, title, message)
            if (type === "error" && message.indexOf("ffmpeg") >= 0)
                ffmpegDialog.open()
        })
        ffmpegProvisioner.finished.connect(function(ok, path, error) {
            if (ok)
                notif.push("done", qsTr("ffmpeg"), qsTr("Installed %1").arg(path))
            else
                notif.push("error", qsTr("ffmpeg"), error)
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
