import QtQuick
import QtQuick.Controls

Dialog {
    id: root
    modal: true
    dim: true
    padding: 0
    leftInset: 0
    rightInset: 0
    topInset: 0
    bottomInset: 0
    property string dialogTitle: ""
    property alias dialogContent: contentContainer.data
    property var acceptText: qsTr("OK")
    property var rejectText: qsTr("Cancel")

    signal accepted()
    signal rejected()

    background: Rectangle {
        radius: 2
        color: Theme.popupBackground
    }

    header: ToolBar {
        implicitHeight: 48
        background: Rectangle { color: Theme.surface }
        Label {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: 16
            text: root.dialogTitle
            font.pixelSize: Theme.h2
            font.weight: Font.Medium
            color: Theme.text
        }
        ToolButton {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            text: "✕"
            onClicked: root.close()
        }
    }

    contentItem: Item {
        id: contentContainer
        implicitWidth: 320
        implicitHeight: childrenRect.height
    }

    footer: Item {
        implicitHeight: 52
        Row {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8
            SecondaryButton {
                text: root.rejectText
                onClicked: { root.rejected(); root.close() }
            }
            PrimaryButton {
                text: root.acceptText
                onClicked: { root.accepted(); root.close() }
            }
        }
    }
}
