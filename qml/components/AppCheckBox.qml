import QtQuick
import QtQuick.Controls

CheckBox {
    id: root
    implicitHeight: 32
    spacing: 8

    indicator: Rectangle {
        width: 20
        height: 20
        radius: 3
        anchors.verticalCenter: parent.verticalCenter
        color: root.checked ? Theme.primary : Theme.surface
        border.width: 1
        border.color: root.checked ? Theme.primary : Theme.border

        Text {
            visible: root.checked
            anchors.centerIn: parent
            text: "✓"
            color: Theme.primaryText
            font.pixelSize: 14
        }
    }

    contentItem: Text {
        text: root.text
        font.pixelSize: Theme.h2
        color: root.enabled ? Theme.text : Theme.textDisabled
        verticalAlignment: Text.AlignVCenter
        leftPadding: root.indicator.width + root.spacing
    }
}
