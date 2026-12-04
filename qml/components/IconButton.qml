import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: root
    implicitHeight: 40
    leftPadding: 8
    rightPadding: 10
    display: AbstractButton.TextBesideIcon
    hoverEnabled: true

    icon.width: 18
    icon.height: 18
    icon.color: root.enabled ? Theme.text : Theme.textDisabled

    contentItem: RowLayout {
        spacing: 6
        Image {
            source: root.icon.source
            width: 18
            height: 18
            visible: root.icon.source.length > 0
        }
        Label {
            text: root.text
            color: root.enabled ? Theme.text : Theme.textDisabled
            font.pixelSize: Theme.h2
            visible: root.text.length > 0
        }
    }

    background: Rectangle {
        radius: 4
        color: root.pressed ? Theme.surfaceAlt
             : root.hovered ? Theme.surfaceAlt
             : "transparent"
    }
}
