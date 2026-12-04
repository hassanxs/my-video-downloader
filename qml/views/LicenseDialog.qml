import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    modal: true
    width: 560
    height: 480
    x: (parent.width - width) / 2
    y: (parent.height - height) / 2
    title: qsTr("License")
    standardButtons: Dialog.Close

    contentItem: Item {
        ColumnLayout {
            anchors.centerIn: parent
            spacing: 16
            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                width: 64
                height: 64
                radius: 32
                color: Theme.success
                Text {
                    anchors.centerIn: parent
                    text: "✓"
                    color: "#FFFFFF"
                    font.pixelSize: 32
                }
            }
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("This is a clean-room clone. No licensing is implemented.")
                color: Theme.text
                font.pixelSize: Theme.h2
                wrapMode: Text.Wrap
            }
            SecondaryButton {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("Close")
                onClicked: root.close()
            }
        }
    }
}
