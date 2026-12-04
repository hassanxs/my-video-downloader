import QtQuick
import QtQuick.Controls

Switch {
    id: root
    implicitHeight: 24
    spacing: 8

    indicator: Rectangle {
        implicitWidth: 40
        implicitHeight: 24
        radius: 12
        anchors.verticalCenter: parent.verticalCenter
        color: root.checked ? Theme.primary : Theme.placeholder

        Rectangle {
            width: 20
            height: 20
            radius: 10
            anchors.verticalCenter: parent.verticalCenter
            x: root.checked ? parent.width - width - 2 : 2
            color: "#FFFFFF"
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
