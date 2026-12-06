import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    title: qsTr("About")
    modal: true
    width: 420
    x: (parent.width - width) / 2
    y: (parent.height - height) / 2
    standardButtons: Dialog.Ok

    contentItem: Item {
        implicitHeight: 140
        ColumnLayout {
            anchors.centerIn: parent
            spacing: 8
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("My Video Downloader")
                font.pixelSize: Theme.h1
                font.weight: Font.Medium
                color: Theme.text
            }
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("Version %1").arg(Qt.application.version)
                color: Theme.textSecondary
                font.pixelSize: Theme.h3
            }
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("Independent clean-room implementation.")
                color: Theme.textSecondary
                font.pixelSize: Theme.h3
            }
        }
    }
}
