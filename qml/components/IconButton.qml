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
    Accessible.name: root.text.length > 0 ? root.text : qsTr("Action")
    Accessible.role: Accessible.Button

    icon.width: 18
    icon.height: 18
    icon.color: root.enabled ? Theme.text : Theme.textDisabled

    ToolTip.visible: root.hovered && root.text.length > 0
    ToolTip.text: root.text
    ToolTip.delay: 400

    function iconSource(name) {
        const base = "qrc:/qt/qml/MyVideoDownloader/resources/icons/"
        const known = ["preferences", "control-panel", "filter", "sort", "more",
                       "home", "back", "forward", "refresh", "browser", "folder", "file"]
        if (known.indexOf(name) >= 0)
            return base + name + ".svg"
        return ""
    }

    contentItem: RowLayout {
        spacing: 6
        Image {
            source: root.iconSource(root.icon.name)
            width: 18
            height: 18
            visible: root.iconSource(root.icon.name).length > 0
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
        Behavior on color { ColorAnimation { duration: Theme.motionDuration; easing.type: Easing.InOutQuad } }
    }
}
