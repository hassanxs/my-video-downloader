import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    color: Theme.surface
    implicitWidth: 300
    visible: item && item.id.length > 0

    property string selectedId: ""
    property var item: downloadManager.itemById(root.selectedId)

    Flickable {
        anchors.fill: parent
        contentWidth: column.width
        contentHeight: column.height
        clip: true

        ColumnLayout {
            id: column
            width: parent.width
            spacing: 12

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.round(parent.width * 9 / 16)
                radius: 2
                color: Theme.placeholder
                Image {
                    anchors.fill: parent
                    source: root.item && root.item.thumbnailUrl && root.item.thumbnailUrl.length > 0
                            ? root.item.thumbnailUrl
                            : "qrc:/qt/qml/MyVideoDownloader/resources/icons/app-icon.svg"
                    fillMode: Image.PreserveAspectCrop
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                spacing: 4

                Label {
                    Layout.fillWidth: true
                    text: root.item ? (root.item.title ? root.item.title : root.item.fileName) : ""
                    color: Theme.text
                    font.pixelSize: Theme.h1
                    font.weight: Font.Medium
                    wrapMode: Text.Wrap
                }
                Label {
                    Layout.fillWidth: true
                    visible: root.item && root.item.author && root.item.author.length > 0
                    text: root.item ? root.item.author : ""
                    color: Theme.textSecondary
                    font.pixelSize: Theme.h3
                    elide: Text.ElideRight
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Label {
                        text: root.item ? String(root.item.stateString) : ""
                        color: root.item && root.item.state === 4 ? Theme.error : Theme.primary
                        font.pixelSize: Theme.h3
                    }
                    Label {
                        visible: root.item && root.item.serviceId && root.item.serviceId.length > 0
                        text: root.item ? root.item.serviceId.toUpperCase() : ""
                        color: Theme.textSecondary
                        font.pixelSize: Theme.h5
                    }
                }
            }

            AppProgressBar {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                visible: root.item && root.item.state === 1
                value: root.item ? root.item.progress / 100 : 0
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                spacing: 6

                RowLayout {
                    Layout.fillWidth: true
                    SecondaryButton {
                        Layout.fillWidth: true
                        text: qsTr("Open File")
                        enabled: root.item && root.item.state === 3
                        onClicked: downloadManager.openFile(root.item.id)
                    }
                    SecondaryButton {
                        Layout.fillWidth: true
                        text: qsTr("Show in Folder")
                        onClicked: downloadManager.openFolder(root.item.id)
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    SecondaryButton {
                        Layout.fillWidth: true
                        text: qsTr("Redownload")
                        onClicked: downloadManager.redownload(root.item.id)
                    }
                    SecondaryButton {
                        Layout.fillWidth: true
                        text: qsTr("Remove")
                        onClicked: downloadManager.remove(root.item.id)
                    }
                }
            }

            MenuSeparator {}

            ColumnLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                spacing: 8

                DetailRow {
                    label: qsTr("File")
                    value: root.item ? root.item.fileName : ""
                }
                DetailRow {
                    label: qsTr("Folder")
                    value: root.item ? root.item.folder : ""
                }
                DetailRow {
                    label: qsTr("Size")
                    value: root.item && root.item.bytesTotal > 0
                          ? formatBytes(root.item.bytesTotal) : qsTr("Unknown")
                }
                DetailRow {
                    label: qsTr("Format")
                    value: root.item && root.item.format
                          ? root.item.format.toUpperCase() : qsTr("Unknown")
                }
                DetailRow {
                    label: qsTr("Quality")
                    value: root.item && root.item.quality ? root.item.quality : "—"
                }
                DetailRow {
                    label: qsTr("Duration")
                    value: root.item && root.item.durationSeconds > 0
                          ? formatDuration(root.item.durationSeconds) : "—"
                }
                DetailRow {
                    label: qsTr("Created")
                    value: root.item ? Qt.formatDateTime(root.item.createdAt, "yyyy-MM-dd HH:mm") : "—"
                }
                DetailRow {
                    label: qsTr("Link")
                    value: root.item ? root.item.url : ""
                }

                Label {
                    Layout.fillWidth: true
                    visible: root.item && root.item.state === 4 && root.item.errorMessage
                    text: root.item ? root.item.errorMessage : ""
                    color: Theme.error
                    font.pixelSize: Theme.h3
                    wrapMode: Text.Wrap
                }
            }

            Item { Layout.fillHeight: true }
        }
    }

    function formatBytes(v) {
        if (v >= 1024 * 1024 * 1024) return (v / 1024 / 1024 / 1024).toFixed(2) + " GB"
        if (v >= 1024 * 1024) return (v / 1024 / 1024).toFixed(1) + " MB"
        if (v >= 1024) return (v / 1024).toFixed(0) + " kB"
        return v + " B"
    }

    function formatDuration(total) {
        const s = Math.max(0, Math.floor(total))
        const h = Math.floor(s / 3600)
        const m = Math.floor((s % 3600) / 60)
        const sec = s % 60
        if (h > 0)
            return h + ":" + String(m).padStart(2, "0") + ":" + String(sec).padStart(2, "0")
        return m + ":" + String(sec).padStart(2, "0")
    }
}
