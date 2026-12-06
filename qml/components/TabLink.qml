import QtQuick
import QtQuick.Controls

Button {
    id: root
    implicitHeight: 40
    leftPadding: 12
    rightPadding: 12
    font.pixelSize: Theme.h2
    property bool selected: false
    hoverEnabled: true
    Accessible.name: root.text
    Accessible.role: Accessible.Button

    ToolTip.visible: root.hovered
    ToolTip.text: root.text

    contentItem: Text {
        text: root.text
        font: root.font
        color: root.selected ? Theme.primary : Theme.text
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        color: "transparent"
        Rectangle {
            visible: root.selected
            anchors.bottom: parent.bottom
            width: parent.width
            height: 2
            color: Theme.primary
        }
    }
}
