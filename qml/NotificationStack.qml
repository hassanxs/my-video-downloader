import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    width: Theme.notificationWidth
    implicitHeight: column.height
    visible: list.count > 0

    property alias model: list

    ListModel { id: list }

    function push(type, title, message) {
        list.append({ type: type || "info", title: title || "", message: message || "" })
        if (list.count > 5)
            list.remove(0)
    }

    function typeColor(t) {
        if (t === "error") return Theme.error
        if (t === "done") return Theme.success
        return Theme.primary
    }

    function formatBytes(v) {
        if (v >= 1024 * 1024 * 1024) return (v / 1024 / 1024 / 1024).toFixed(2) + " GB"
        if (v >= 1024 * 1024) return (v / 1024 / 1024).toFixed(1) + " MB"
        if (v >= 1024) return (v / 1024).toFixed(0) + " kB"
        return v + " B"
    }

    Column {
        id: column
        anchors.top: parent.top
        width: parent.width
        spacing: 8

        Repeater {
            model: list
            delegate: Rectangle {
                width: root.width
                height: 76
                radius: 6
                color: Theme.popupBackground
                border.width: 1
                border.color: Theme.border

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 10

                    Rectangle {
                        Layout.preferredWidth: 5
                        Layout.preferredHeight: parent.height
                        radius: 3
                        color: root.typeColor(model.type)
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        Label {
                            Layout.fillWidth: true
                            text: model.title
                            color: Theme.text
                            font.pixelSize: Theme.h3
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: model.message
                            color: Theme.textSecondary
                            font.pixelSize: Theme.h5
                            elide: Text.ElideRight
                            wrapMode: Text.Wrap
                        }
                    }
                    ToolButton {
                        text: "✕"
                        onClicked: list.remove(index)
                    }
                }
            }
        }
    }
}
