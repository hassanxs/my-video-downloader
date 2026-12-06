import QtQuick
import QtQuick.Controls

MenuItem {
    id: root
    implicitHeight: 36
    leftPadding: 12
    rightPadding: 12
    font.pixelSize: Theme.h2
    Accessible.name: root.text
    Accessible.role: Accessible.MenuItem

    contentItem: Text {
        text: root.text
        font: root.font
        color: root.enabled ? Theme.text : Theme.textDisabled
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: 4
        color: root.highlighted ? Theme.listHovered : "transparent"
    }
}
