import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    width: Theme.controlPanelWidth
    color: Theme.popupBackground

    signal openPreferences
    signal openLicense

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 16

        // Account header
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

        Repeater {
            model: [
                { text: qsTr("Preferences"), action: "preferences" },
                { text: qsTr("Download \"Liked\""), action: "liked", enabled: false },
                { text: qsTr("Download \"Watch Later\""), action: "watchLater", enabled: false },
                { text: qsTr("Manage License"), action: "license" },
                { text: qsTr("Get Support"), action: "support" }
            ]
            delegate: SecondaryButton {
                Layout.fillWidth: true
                text: modelData.text
                enabled: modelData.enabled !== false
                onClicked: {
                    if (modelData.action === "preferences") root.openPreferences()
                    else if (modelData.action === "license") root.openLicense()
                    else if (modelData.action === "support")
                        Qt.openUrlExternally("https://github.com/hassanxs/my-video-downloader/issues")
                }
            }
        }

        Label { text: qsTr("News"); font.pixelSize: Theme.h2; color: Theme.text }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 120
            radius: 4
            color: Theme.surface
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 6
                Label {
                    text: qsTr("No news")
                    color: Theme.textSecondary
                    font.pixelSize: Theme.h3
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("Release notes will appear here after updates.")
                    color: Theme.textDisabled
                    font.pixelSize: Theme.h5
                    wrapMode: Text.Wrap
                }
            }
        }

        Item { Layout.fillHeight: true }

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Version %1").arg(Qt.application.version)
            color: Theme.textDisabled
            font.pixelSize: Theme.h5
        }

        SecondaryButton {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Clear Finished")
            onClicked: downloadManager.clearFinished()
        }
    }
}
