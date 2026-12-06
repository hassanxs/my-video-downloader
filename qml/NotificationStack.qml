import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    width: Theme.notificationWidth
    implicitHeight: column.implicitHeight
    visible: list.count > 0

    property alias model: list

    ListModel { id: list }

    function push(type, title, message) {
        list.append({
            type: type || "info",
            title: title || "",
            message: message || "",
            time: Qt.formatDateTime(new Date(), "HH:mm")
        })
        if (list.count > 5)
            list.remove(0)
    }

    function typeColor(t) {
        if (t === "error") return Theme.error
        if (t === "done") return Theme.success
        if (t === "warning") return Theme.warning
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
            delegate: Item {
                width: root.width
                height: notificationItem.implicitHeight

                Rectangle {
                    id: notificationItem
                    anchors.fill: parent
                    radius: Theme.radiusPanel
                    color: Theme.notification
                    border.width: 1
                    border.color: Theme.delimiter

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 10

                        Rectangle {
                            Layout.preferredWidth: 4
                            Layout.fillHeight: true
                            radius: 2
                            color: root.typeColor(model.type)
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                Layout.fillWidth: true
                                text: model.title
                                color: Theme.text
                                font.pixelSize: Theme.h2
                                font.weight: Font.Medium
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                text: model.message
                                color: Theme.textSecondary
                                font.pixelSize: Theme.h3
                                elide: Text.ElideRight
                                wrapMode: Text.Wrap
                            }
                            Label {
                                Layout.fillWidth: true
                                text: model.time
                                color: Theme.statusText
                                font.pixelSize: Theme.h5
                            }
                        }
                        ToolButton {
                            text: "✕"
                            onClicked: list.remove(index)
                        }
                    }
                }

                Timer {
                    interval: 8000
                    running: true
                    repeat: false
                    onTriggered: {
                        if (index >= 0 && index < list.count)
                            list.remove(index)
                    }
                }
            }
        }
    }
}
