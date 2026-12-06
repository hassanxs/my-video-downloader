import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    width: Theme.controlPanelWidth
    color: Theme.controlPanel

    signal openPreferences
    signal openLicense

    Flickable {
        anchors.fill: parent
        contentHeight: column.implicitHeight
        clip: true

        ColumnLayout {
            id: column
            width: parent.width
            anchors.margins: 16
            spacing: 12

            // Main action
            PrimaryButton {
                Layout.fillWidth: true
                text: qsTr("Preferences")
                onClicked: root.openPreferences()
            }

            // Features block
            Rectangle {
                Layout.fillWidth: true
                radius: Theme.radiusPanelItem
                color: Theme.surface
                border.width: 1
                border.color: Theme.delimiter

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 8
                    SecondaryButton {
                        Layout.fillWidth: true
                        text: qsTr("Manage License")
                        onClicked: root.openLicense()
                    }
                    SecondaryButton {
                        Layout.fillWidth: true
                        text: qsTr("Get Support")
                        onClicked: Qt.openUrlExternally("https://github.com/hassanxs/my-video-downloader/issues")
                    }
                    SecondaryButton {
                        Layout.fillWidth: true
                        text: qsTr("Download \"Liked\"")
                        enabled: false
                    }
                    SecondaryButton {
                        Layout.fillWidth: true
                        text: qsTr("Download \"Watch Later\"")
                        enabled: false
                    }
                }
            }

            // Account summary
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Rectangle {
                    width: 48
                    height: 48
                    radius: 24
                    color: Theme.placeholder
                    Label {
                        anchors.centerIn: parent
                        text: qsTr("MVD")
                        color: Theme.textSecondary
                        font.pixelSize: Theme.h2
                        font.weight: Font.Medium
                    }
                }
                ColumnLayout {
                    Label { text: qsTr("Local account"); font.pixelSize: Theme.h2; color: Theme.text }
                    Label {
                        text: qsTr("%1 items · %2 active").arg(downloadManager.count).arg(downloadManager.activeCount)
                        font.pixelSize: Theme.h3
                        color: Theme.textSecondary
                    }
                }
            }

            // News
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Label {
                    Layout.fillWidth: true
                    text: qsTr("News")
                    color: Theme.text
                    font.pixelSize: Theme.h2
                    font.weight: Font.Medium
                }
                IconButton { icon.name: "back"; text: qsTr("Previous news") }
                IconButton { icon.name: "forward"; text: qsTr("Next news") }
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 120
                radius: Theme.radiusPanelItem
                color: Theme.placeholder
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 6
                    Label { text: qsTr("No news"); color: Theme.text; font.pixelSize: Theme.h2 }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Release notes will appear here after updates.")
                        color: Theme.statusText
                        font.pixelSize: Theme.h3
                        wrapMode: Text.Wrap
                    }
                }
            }

            // Daily limits
            Rectangle {
                Layout.fillWidth: true
                radius: Theme.radiusPanelItem
                color: Theme.surface
                border.width: 1
                border.color: Theme.delimiter
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8
                    Label { text: qsTr("Daily Limit"); font.pixelSize: Theme.h2; color: Theme.text; font.weight: Font.Medium }
                    AppSwitch {
                        text: qsTr("Enable daily limit")
                        checked: settings.dailyLimitEnabled
                        onToggled: settings.dailyLimitEnabled = checked
                    }
                    Label {
                        Layout.fillWidth: true
                        text: settings.dailyLimitEnabled
                              ? qsTr("%1 item(s) today · %2 of %3 MB")
                                .arg(downloadManager.itemsToday)
                                .arg(formatBytes(downloadManager.bytesToday))
                                .arg(settings.dailyLimitMB)
                              : qsTr("Unlimited downloads today")
                        color: Theme.textSecondary
                        font.pixelSize: Theme.h3
                    }
                    RowLayout {
                        SecondaryButton {
                            text: qsTr("Reset Counter")
                            onClicked: downloadManager.resetUsage()
                        }
                        SpinBox {
                            from: 0
                            to: 999
                            value: settings.maxItemsPerDay
                            onValueModified: settings.maxItemsPerDay = value
                        }
                        Label { text: qsTr("items/day (0 = off)"); color: Theme.statusText; font.pixelSize: Theme.h5 }
                    }
                }
            }

            Item { Layout.fillHeight: true }

            Label {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("Version %1").arg(Qt.application.version)
                color: Theme.statusText
                font.pixelSize: Theme.h5
            }

            Button {
                Layout.alignment: Qt.AlignHCenter
                implicitHeight: 30
                leftPadding: 24
                rightPadding: 24
                text: qsTr("Clear Finished")
                background: Rectangle { radius: 15; color: parent.hovered ? Theme.listHovered : Theme.placeholder }
                onClicked: downloadManager.clearFinished()
            }
        }
    }

    function formatBytes(v) {
        if (v >= 1024 * 1024 * 1024) return (v / 1024 / 1024 / 1024).toFixed(2) + " GB"
        if (v >= 1024 * 1024) return (v / 1024 / 1024).toFixed(1) + " MB"
        if (v >= 1024) return (v / 1024).toFixed(0) + " kB"
        return v + " B"
    }
}
