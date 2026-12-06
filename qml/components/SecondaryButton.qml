import QtQuick
import QtQuick.Controls

Button {
    id: root
    implicitHeight: 40
    leftPadding: 16
    rightPadding: 16
    font.pixelSize: Theme.h2
    hoverEnabled: true
    Accessible.name: root.text
    Accessible.role: Accessible.Button

    ToolTip.visible: root.hovered && root.text.length > 0
    ToolTip.text: root.text
    ToolTip.delay: 400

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
             : root.hovered ? Theme.listHovered
             : Theme.surface
        border.width: 1
        border.color: Theme.border
        Behavior on color { ColorAnimation { duration: Theme.motionDuration; easing.type: Easing.InOutQuad } }
    }
}
