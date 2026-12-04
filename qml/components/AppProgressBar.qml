import QtQuick
import QtQuick.Controls

ProgressBar {
    id: root
    implicitHeight: 6
    background: Rectangle {
        radius: 3
        color: Theme.placeholder
    }
    contentItem: Rectangle {
        width: root.visualPosition * parent.width
        radius: 3
        color: Theme.primary
    }
}
