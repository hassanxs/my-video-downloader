import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    modal: true
    title: qsTr("Preferences")
    width: 760
    height: 560
    x: (parent.width - width) / 2
    y: (parent.height - height) / 2

    standardButtons: Dialog.Ok | Dialog.Cancel

    background: Rectangle {
        radius: 2
        color: Theme.popupBackground
        border.width: 1
        border.color: Theme.border
    }

    PathPickerDialog {
        id: folderDialog
        selectFile: false
        initialFolder: settings.downloadFolder
        onPathSelected: function(path) { settings.downloadFolder = path }
    }

    PathPickerDialog {
        id: ffmpegDialog
        selectFile: true
        nameFilters: ["ffmpeg.exe", "*.exe"]
        initialFolder: settings.downloadFolder
        onPathSelected: function(path) { settings.ffmpegPath = path }
    }

    contentItem: RowLayout {
        spacing: 0

        ListView {
            Layout.preferredWidth: 160
            Layout.fillHeight: true
            model: [qsTr("General"), qsTr("Advanced"), qsTr("Connection"),
                    qsTr("Notification"), qsTr("Authorization")]
            delegate: ItemDelegate {
                id: sidebarDelegate
                width: ListView.view.width
                implicitHeight: 44
                text: modelData
                highlighted: ListView.isCurrentItem
                onClicked: sidebar.currentIndex = index
                background: Rectangle {
                    color: highlighted ? Theme.selectedItem : "transparent"
                    radius: 4
                }
                contentItem: Text {
                    text: parent.text
                    color: Theme.text
                    font.pixelSize: Theme.h2
                    leftPadding: 12
                    verticalAlignment: Text.AlignVCenter
                }
            }
            id: sidebar
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: sidebar.currentIndex

            // ---- General -------------------------------------------------
            Item {
                ScrollView {
                    anchors.fill: parent
                    clip: true
                    ColumnLayout {
                        id: generalColumn
                        width: parent.width
                        anchors.margins: 24
                        spacing: 16

                        Label { text: qsTr("Language"); font.pixelSize: Theme.h3; color: Theme.textSecondary }
                        ComboBox {
                            id: languageBox
                            Layout.preferredWidth: 240
                            model: [qsTr("System"), "English", "Español", "Deutsch"]
                            currentIndex: {
                                const l = settings.language
                                if (l === "en") return 1
                                if (l === "es") return 2
                                if (l === "de") return 3
                                return 0
                            }
                            onActivated: {
                                const map = ["system", "en", "es", "de"]
                                settings.language = map[currentIndex]
                            }
                        }

                        Label { text: qsTr("Appearance"); font.pixelSize: Theme.h3; color: Theme.textSecondary }
                        ComboBox {
                            id: themeBox
                            Layout.preferredWidth: 240
                            model: [qsTr("System"), qsTr("Light"), qsTr("Dark")]
                            currentIndex: {
                                const t = settings.theme
                                if (t === "light") return 1
                                if (t === "dark") return 2
                                return 0
                            }
                            onActivated: {
                                const map = ["system", "light", "dark"]
                                settings.theme = map[currentIndex]
                                Theme.mode = settings.theme
                            }
                        }

                        AppSwitch {
                            text: qsTr("Smart Mode: download links in one click")
                            checked: settings.smartMode
                            onToggled: settings.smartMode = checked
                        }
                        AppSwitch {
                            text: qsTr("Run in background when closed")
                            checked: settings.runInBackground
                            onToggled: settings.runInBackground = checked
                        }
                        AppSwitch {
                            text: qsTr("Start automatically when the system is started")
                            checked: settings.startMinimized
                            onToggled: settings.startMinimized = checked
                        }

                        Label { text: qsTr("Download folder"); font.pixelSize: Theme.h3; color: Theme.textSecondary }
                        RowLayout {
                            Layout.fillWidth: true
                            AppTextField {
                                Layout.fillWidth: true
                                text: settings.downloadFolder
                                onTextChanged: settings.downloadFolder = text
                            }
                            SecondaryButton { text: qsTr("Browse"); onClicked: folderDialog.open() }
                        }
                        SecondaryButton {
                            text: qsTr("Reset to default folder")
                            onClicked: settings.resetDownloadFolder()
                        }

                        Item { Layout.fillHeight: true }
                    }
                }
            }

            // ---- Advanced ------------------------------------------------
            Item {
                ScrollView {
                    anchors.fill: parent
                    clip: true
                    ColumnLayout {
                        width: parent.width
                        anchors.margins: 24
                        spacing: 16

                        Label { text: qsTr("Parallel downloads"); font.pixelSize: Theme.h3; color: Theme.textSecondary }
                        SpinBox {
                            from: 1
                            to: 8
                            value: settings.maxConcurrentDownloads
                            onValueModified: settings.maxConcurrentDownloads = value
                        }

                        Label { text: qsTr("ffmpeg path (HLS/DASH)"); font.pixelSize: Theme.h3; color: Theme.textSecondary }
                        RowLayout {
                            Layout.fillWidth: true
                            AppTextField {
                                Layout.fillWidth: true
                                placeholderText: qsTr("Auto-detected from PATH")
                                text: settings.ffmpegPath
                                onTextChanged: settings.ffmpegPath = text
                            }
                            SecondaryButton { text: qsTr("Browse"); onClicked: ffmpegDialog.open() }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            Label {
                                visible: !ffmpegProvisioner.installed
                                text: qsTr("⚠ ffmpeg was not found")
                                color: Theme.error
                                font.pixelSize: Theme.h3
                            }
                            SecondaryButton {
                                visible: !ffmpegProvisioner.installed
                                text: qsTr("Download ffmpeg…")
                                onClicked: ffmpegSetup.open()
                            }
                        }

                        Label { text: qsTr("yt-dlp fallback"); font.pixelSize: Theme.h3; color: Theme.textSecondary }
                        AppSwitch {
                            Layout.fillWidth: true
                            text: qsTr("Use yt-dlp when built-in parsers fail or are unavailable")
                            checked: settings.ytdlpEnabled
                            onToggled: settings.ytdlpEnabled = checked
                        }
                        Label {
                            Layout.fillWidth: true
                            text: ytdlpProvisioner.available
                                  ? qsTr("Available: %1").arg(ytdlpProvisioner.statusText)
                                  : qsTr("Not installed — downloaded on demand (pinned %1)").arg(ytdlpProvisioner.version)
                            color: Theme.textSecondary
                            font.pixelSize: Theme.h5
                            elide: Text.ElideMiddle
                        }
                        AppProgressBar {
                            Layout.fillWidth: true
                            visible: ytdlpProvisioner.busy
                            value: ytdlpProvisioner.progress
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            SecondaryButton {
                                text: ytdlpProvisioner.busy ? qsTr("Cancel") : qsTr("Download yt-dlp…")
                                onClicked: ytdlpProvisioner.busy ? ytdlpProvisioner.cancel()
                                                               : ytdlpProvisioner.downloadAndInstall()
                            }
                        }

                        Label { text: qsTr("Storage"); font.pixelSize: Theme.h3; color: Theme.textSecondary }                        RowLayout {
                            Layout.fillWidth: true
                            SecondaryButton {
                                text: qsTr("Open download folder")
                                onClicked: downloadManager.openDownloadFolder()
                            }
                            SecondaryButton {
                                text: qsTr("Clear finished items")
                                onClicked: downloadManager.clearFinished()
                            }
                        }

                        Item { Layout.fillHeight: true }
                    }
                }
            }

            // ---- Connection ----------------------------------------------
            Item {
                ScrollView {
                    anchors.fill: parent
                    clip: true
                    ColumnLayout {
                        width: parent.width
                        anchors.margins: 24
                        spacing: 16

                        Label { text: qsTr("Proxy type"); font.pixelSize: Theme.h3; color: Theme.textSecondary }
                        ComboBox {
                            id: proxyType
                            Layout.preferredWidth: 240
                            model: [qsTr("None"), qsTr("HTTP"), qsTr("SOCKS5")]
                            currentIndex: {
                                const p = settings.proxyType
                                if (p === "http") return 1
                                if (p === "socks5") return 2
                                return 0
                            }
                            onActivated: {
                                const map = ["none", "http", "socks5"]
                                settings.proxyType = map[currentIndex]
                            }
                        }

                        Label { text: qsTr("Host"); font.pixelSize: Theme.h3; color: Theme.textSecondary }
                        AppTextField {
                            Layout.fillWidth: true
                            enabled: settings.proxyType !== "none"
                            placeholderText: qsTr("proxy.example.com")
                            text: settings.proxyHost
                            onTextChanged: settings.proxyHost = text
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("Port")
                                font.pixelSize: Theme.h3
                                color: Theme.textSecondary
                            }
                            AppTextField {
                                Layout.preferredWidth: 120
                                enabled: settings.proxyType !== "none"
                                inputMethodHints: Qt.ImhDigitsOnly
                                placeholderText: qsTr("8080")
                                text: settings.proxyPort > 0 ? String(settings.proxyPort) : ""
                                onTextChanged: {
                                    const n = parseInt(text, 10)
                                    settings.proxyPort = isNaN(n) ? 0 : n
                                }
                            }
                        }
                        Label { text: qsTr("Username"); font.pixelSize: Theme.h3; color: Theme.textSecondary }
                        AppTextField {
                            Layout.fillWidth: true
                            enabled: settings.proxyType !== "none"
                            text: settings.proxyUser
                            onTextChanged: settings.proxyUser = text
                        }
                        Label { text: qsTr("Password"); font.pixelSize: Theme.h3; color: Theme.textSecondary }
                        AppTextField {
                            Layout.fillWidth: true
                            enabled: settings.proxyType !== "none"
                            echoMode: TextInput.Password
                            text: settings.proxyPassword
                            onTextChanged: settings.proxyPassword = text
                        }

                        Label {
                            Layout.fillWidth: true
                            text: qsTr("The proxy applies to downloads and site requests.")
                            color: Theme.textDisabled
                            font.pixelSize: Theme.h5
                            wrapMode: Text.Wrap
                        }

                        Item { Layout.fillHeight: true }
                    }
                }
            }

            // ---- Notification --------------------------------------------
            Item {
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 24
                    spacing: 16

                    AppSwitch {
                        text: qsTr("Show notifications")
                        checked: settings.notificationsEnabled
                        onToggled: settings.notificationsEnabled = checked
                    }
                    AppSwitch {
                        text: qsTr("Play sound with notifications")
                        checked: settings.notificationSound
                        onToggled: settings.notificationSound = checked
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Notifications appear in the bottom-right corner of the window.")
                        color: Theme.textDisabled
                        font.pixelSize: Theme.h5
                        wrapMode: Text.Wrap
                    }
                    Item { Layout.fillHeight: true }
                }
            }

            // ---- Authorization ------------------------------------------
            Item {
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 24
                    spacing: 16

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Service sign-in is not part of this clean-room build.")
                        color: Theme.text
                        font.pixelSize: Theme.h2
                        wrapMode: Text.Wrap
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("My Video Downloader does not include licensed " +
                                   "activation or cloud account features. Downloads work " +
                                   "directly against the supported sites without signing in.")
                        color: Theme.textSecondary
                        font.pixelSize: Theme.h3
                        wrapMode: Text.Wrap
                    }
                    SecondaryButton {
                        text: qsTr("Sign in")
                        enabled: false
                    }
                    Item { Layout.fillHeight: true }
                }
            }
        }
    }

    FfmpegDialog { id: ffmpegSetup }
}
