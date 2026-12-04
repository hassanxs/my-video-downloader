import QtQuick
import QtQuick.Controls

Popup {
    id: root
    padding: 12
    modal: false
    closePolicy: Popup.CloseOnPressOutside | Popup.CloseOnEscape

    background: Rectangle {
        radius: 4
        color: Theme.popupBackground
        border.width: 1
        border.color: Theme.border
    }
}
