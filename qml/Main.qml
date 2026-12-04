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

    menuBar: MenuBar {
        Menu {
            title: qsTr("File")
            Action { text: qsTr("Quit"); onTriggered: Qt.quit() }
        }
        Menu { title: qsTr("Edit") }
        Menu { title: qsTr("View") }
        Menu { title: qsTr("Tools") }
        Menu { title: qsTr("Help") }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Toolbar (64 px)
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.toolbarHeight
            color: Theme.surface

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.spaceM
                anchors.rightMargin: Theme.spaceM
                spacing: Theme.spaceS

                Button {
                    text: qsTr("Paste Link")
                    implicitHeight: 40
                }
                Item { Layout.fillWidth: true }
                Button {
                    text: qsTr("Preferences")
                    implicitHeight: 40
                }
            }
        }

        // Content
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.background

            Label {
                anchors.centerIn: parent
                color: Theme.textSecondary
                font.pixelSize: Theme.h2
                text: qsTr("No items to see yet")
            }
        }
    }
}
