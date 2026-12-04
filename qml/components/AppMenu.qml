import QtQuick
import QtQuick.Controls

Menu {
    id: root
    topPadding: 4
    bottomPadding: 4
    leftPadding: 4
    rightPadding: 4

    delegate: AppMenuItem {
        implicitHeight: 36
        leftPadding: 12
        rightPadding: 12
        font.pixelSize: Theme.h2
        text: parent.text
    }

    background: Rectangle {
        radius: 4
        color: Theme.popupBackground
        border.width: 1
        border.color: Theme.border
    }
}
