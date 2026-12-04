import QtQuick
import QtQuick.Controls

TextField {
    id: root
    implicitHeight: 40
    leftPadding: 12
    rightPadding: 12
    font.pixelSize: Theme.h2
    color: Theme.text
    placeholderTextColor: Theme.textSecondary
    selectedTextColor: Theme.primaryText
    selectionColor: Theme.primary

    background: Rectangle {
        radius: 4
        color: Theme.surface
        border.width: 1
        border.color: root.activeFocus ? Theme.primary : Theme.border
    }
}
