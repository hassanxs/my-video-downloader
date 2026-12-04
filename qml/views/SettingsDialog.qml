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

    contentItem: RowLayout {
        spacing: 0

        // Sidebar
        ListView {
            Layout.preferredWidth: 160
            Layout.fillHeight: true
            model: [qsTr("General"), qsTr("Advanced"), qsTr("Connection"),
                    qsTr("Notification"), qsTr("Authorization")]
            delegate: ItemDelegate {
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

            // General
            Item {
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 24
                    spacing: 16
                    Label { text: qsTr("Language"); font.pixelSize: Theme.h3; color: Theme.textSecondary }
                    ComboBox {
                        Layout.preferredWidth: 240
                        model: [qsTr("System"), "English", "Español", "Deutsch"]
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
                        AppTextField {
                            Layout.fillWidth: true
                            text: settings.downloadFolder
                            onTextChanged: settings.downloadFolder = text
                        }
                        SecondaryButton { text: qsTr("Browse") }
                    }
                    Label { text: qsTr("ffmpeg path (HLS/DASH)"); font.pixelSize: Theme.h3; color: Theme.textSecondary }
                    RowLayout {
                        AppTextField {
                            Layout.fillWidth: true
                            placeholderText: qsTr("Auto-detected from PATH")
                            text: settings.ffmpegPath
                            onTextChanged: settings.ffmpegPath = text
                        }
                        SecondaryButton { text: qsTr("Browse") }
                    }
                    Item { Layout.fillHeight: true }
                }
            }

            // Other tabs (placeholder)
            Repeater {
                model: 4
                Item {
                    Label {
                        anchors.centerIn: parent
                        text: qsTr("Coming soon")
                        color: Theme.textSecondary
                    }
                }
            }
        }
    }
}
