import QtQuick
import QtQuick.Controls

ProgressBar {
    id: root
    implicitHeight: 4
    property color barColor: Theme.primary

    background: Rectangle {
        radius: 2
        color: Theme.placeholder
    }
    contentItem: Rectangle {
        width: root.visualPosition * parent.width
        radius: 2
        color: root.barColor
    }
}
