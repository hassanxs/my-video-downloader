import QtQuick
import QtQuick.Controls

BusyIndicator {
    id: root
    implicitWidth: 24
    implicitHeight: 24
    running: root.visible

    contentItem: Item {
        Repeater {
            model: 8
            Rectangle {
                width: 3
                height: 8
                radius: 1.5
                color: Theme.primary
                opacity: 0.2 + 0.8 * (root.running ? (0.5 + 0.5 * Math.sin(index)) : 0)
                transform: Rotation {
                    angle: index * 45
                    origin.x: 1.5
                    origin.y: 1.5
                }
            }
        }
        RotationAnimation on rotation {
            from: 0; to: 360; duration: 900; loops: Animation.Infinite
            running: root.running
        }
    }
}
