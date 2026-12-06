import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    implicitHeight: Theme.mediaListItemHeight
    width: ListView.view ? Math.max(ListView.view.width - 34, 200) : 0
    x: 17

    property bool selected: ListView.isCurrentItem
    property string stateColor: model.state === 1 ? Theme.primary
                               : model.state === 2 ? Theme.warning
                               : model.state === 3 ? Theme.success
                               : model.state === 4 ? Theme.error
                               : model.state === 5 ? Theme.textSecondary
                               : Theme.primary

    Accessible.role: Accessible.Button
    Accessible.name: (model.title && model.title.length > 0 ? model.title : model.fileName)
                     + ", " + model.stateString

    TapHandler {
        onTapped: (button) => {
            ListView.view.currentIndex = index
            if (button === Qt.RightButton)
                menu.popup()
        }
        onDoubleTapped: ListView.view.openDetails(model.itemId)
    }

    HoverHandler { id: hover }

    Rectangle {
        anchors.fill: parent
        radius: Theme.radiusPanelItem
        color: root.selected ? Theme.selectedItem
             : hover.hovered ? Theme.listHovered
             : "transparent"
    }

    // Reference delimiter: starts after the thumbnail, ends 12 px from edge.
    Rectangle {
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.leftMargin: 94
        anchors.rightMargin: 12
        height: 1
        color: root.selected ? Theme.selectedDelimiter : Theme.delimiter
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 12

        Rectangle {
            Layout.preferredWidth: 86
            Layout.preferredHeight: 48
            radius: 2
            color: Theme.placeholder
            clip: true
            Image {
                id: thumbImage
                anchors.fill: parent
                source: model.thumbnailUrl && model.thumbnailUrl.length > 0
                        ? model.thumbnailUrl
                        : ""
                fillMode: Image.PreserveAspectCrop
                visible: model.thumbnailUrl && model.thumbnailUrl.length > 0
            }
            BusyIndicator {
                anchors.centerIn: parent
                running: thumbImage.status === Image.Loading
                visible: running
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Label {
                Layout.fillWidth: true
                text: model.title ? model.title : model.fileName
                color: Theme.text
                font.pixelSize: Theme.h2
                font.weight: Font.Medium
                elide: Text.ElideRight
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Label {
                    text: model.stateString
                    color: root.stateColor
                    font.pixelSize: Theme.h3
                    font.weight: Font.Medium
                    visible: model.state !== 3
                }
                Rectangle {
                    width: 3
                    height: 3
                    radius: 1.5
                    color: Theme.delimiter
                    visible: model.state !== 3
                }
                Label {
                    Layout.fillWidth: true
                    text: {
                        const bits = []
                        if (model.author && model.author.length > 0) bits.push(model.author)
                        if (model.format) bits.push(String(model.format).toUpperCase())
                        if (model.durationSeconds > 0) bits.push(formatDuration(model.durationSeconds))
                        if (model.bytesTotal > 0) bits.push(formatBytes(model.bytesTotal))
                        if (model.state === 1 && model.speed > 0) bits.push(formatSpeed(model.speed))
                        return bits.join(" · ")
                    }
                    color: Theme.textSecondary
                    font.pixelSize: Theme.h3
                    elide: Text.ElideRight
                }
            }

            AppProgressBar {
                visible: model.state === 1
                Layout.fillWidth: true
                value: model.progress / 100
                barColor: root.stateColor
            }

            Label {
                Layout.fillWidth: true
                visible: model.state === 4 && model.errorMessage
                text: model.errorMessage
                color: Theme.error
                font.pixelSize: Theme.h3
                elide: Text.ElideRight
            }
        }

        IconButton {
            Layout.preferredWidth: 32
            Layout.preferredHeight: 32
            icon.name: "more"
            text: qsTr("More")
            onClicked: menu.popup()
        }
    }

    AppMenu {
        id: menu
        AppMenuItem {
            text: qsTr("Open File")
            enabled: model.state === 3
            onTriggered: downloadManager.openFile(model.itemId)
        }
        AppMenuItem {
            text: qsTr("Show in Folder")
            onTriggered: downloadManager.openFolder(model.itemId)
        }
        MenuSeparator {}
        AppMenuItem {
            text: qsTr("Pause")
            enabled: model.state === 1 || model.state === 0
            onTriggered: downloadManager.pause(model.itemId)
        }
        AppMenuItem {
            text: qsTr("Resume")
            enabled: model.state === 2
            onTriggered: downloadManager.resume(model.itemId)
        }
        AppMenuItem {
            text: qsTr("Cancel")
            enabled: model.state === 1 || model.state === 0
            onTriggered: downloadManager.cancel(model.itemId)
        }
        AppMenuItem {
            text: qsTr("Redownload")
            onTriggered: downloadManager.redownload(model.itemId)
        }
        MenuSeparator {}
        AppMenuItem {
            text: qsTr("Convert…")
            enabled: model.state === 3
            onTriggered: appActions.openConvert(model.itemId)
        }
        AppMenuItem {
            text: qsTr("Save Subtitles")
            enabled: model.captionUrl && model.captionUrl.length > 0
            onTriggered: appActions.openSubtitles(model.itemId, model.captionUrl)
        }
        MenuSeparator {}
        AppMenuItem {
            text: qsTr("Remove")
            onTriggered: downloadManager.remove(model.itemId)
        }
    }

    function formatBytes(v) {
        if (v >= 1024 * 1024 * 1024) return (v / 1024 / 1024 / 1024).toFixed(2) + " GB"
        if (v >= 1024 * 1024) return (v / 1024 / 1024).toFixed(1) + " MB"
        if (v >= 1024) return (v / 1024).toFixed(0) + " kB"
        return v + " B"
    }

    function formatSpeed(v) {
        if (v >= 1024 * 1024) return (v / 1024 / 1024).toFixed(1) + " MB/s"
        if (v >= 1024) return (v / 1024).toFixed(0) + " kB/s"
        return v + " B/s"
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
