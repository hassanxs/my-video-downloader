import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    width: Theme.controlPanelWidth
    color: Theme.popupBackground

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
            }
            ColumnLayout {
                Label { text: qsTr("Account"); font.pixelSize: Theme.h2; color: Theme.text }
                Label { text: qsTr("Not signed in"); font.pixelSize: Theme.h3; color: Theme.textSecondary }
            }
        }

        Repeater {
            model: [qsTr("Preferences"), qsTr("Download \"Liked\""), qsTr("Download \"Watch Later\""),
                    qsTr("Manage License"), qsTr("Get Support")]
            delegate: SecondaryButton {
                Layout.fillWidth: true
                text: modelData
            }
        }

        Label { text: qsTr("News"); font.pixelSize: Theme.h2; color: Theme.text }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 120
            radius: 4
            color: Theme.surface
            Label {
                anchors.centerIn: parent
                text: qsTr("No news")
                color: Theme.textSecondary
                font.pixelSize: Theme.h3
            }
        }

        Item { Layout.fillHeight: true }

        SecondaryButton {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Clear All")
            onClicked: downloadManager.clearFinished()
        }
    }
}
