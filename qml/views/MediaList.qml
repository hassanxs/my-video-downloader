import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        MediaListHeader {
            Layout.fillWidth: true
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
                id: list
                anchors.fill: parent
                clip: true
                model: downloadModel
                visible: downloadModel.count > 0
                delegate: MediaItemDelegate {}
                ScrollBar.vertical: ScrollBar {}
            }

            Item {
                visible: downloadModel.count === 0
                anchors.centerIn: parent
                width: 320
                height: 180

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 12

                    Rectangle {
                        Layout.alignment: Qt.AlignHCenter
                        width: 96
                        height: 96
                        radius: 8
                        color: Theme.placeholder
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: qsTr("No items to see yet")
                        color: Theme.textSecondary
                        font.pixelSize: Theme.h2
                    }
                }
            }
        }
    }
}
