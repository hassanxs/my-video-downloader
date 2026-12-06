import QtQuick
import QtQuick.Controls

Button {
    id: root
    implicitHeight: 40
    leftPadding: 16
    rightPadding: 16
    font.pixelSize: Theme.h2

    contentItem: Text {
        text: root.text
        font: root.font
        color: root.enabled ? Theme.text : Theme.textDisabled
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: 20
        color: !root.enabled ? Theme.placeholder
             : root.pressed ? Theme.surfaceAlt
             : root.hovered ? Theme.surfaceAlt
             : Theme.surface
        border.width: 1
        border.color: Theme.border
    }
}
