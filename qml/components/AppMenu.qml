import QtQuick
import QtQuick.Controls

Menu {
    id: root
    topPadding: 4
    bottomPadding: 4
    leftPadding: 4
    rightPadding: 4

    background: Rectangle {
        radius: 4
        color: Theme.popupBackground
        border.width: 1
        border.color: Theme.border
    }
}
