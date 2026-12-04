import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    implicitHeight: Theme.mediaListItemHeight
    width: ListView.view ? ListView.view.width : 0

    property bool selected: ListView.isCurrentItem

    TapHandler {
        onTapped: (button) => {
            ListView.view.currentIndex = index
            if (button === Qt.RightButton)
                menu.popup()
        }
        onDoubleTapped: downloadManager.openFile(model.itemId)
    }

    HoverHandler { id: hover }

    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        radius: 4
        color: root.selected ? Theme.selectedItem
             : hover.hovered ? Theme.listHovered
             : "transparent"
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 12

        // Thumbnail
        Rectangle {
            Layout.preferredWidth: 96
            Layout.preferredHeight: 54
            radius: 2
            color: Theme.placeholder
            clip: true
            Image {
                anchors.fill: parent
                source: model.thumbnailUrl && model.thumbnailUrl.length > 0
                        ? model.thumbnailUrl
                        : "qrc:/qt/qml/MyVideoDownloader/resources/icons/app-icon.svg"
                fillMode: Image.PreserveAspectCrop
                visible: model.thumbnailUrl && model.thumbnailUrl.length > 0
                BusyIndicator {
                    anchors.centerIn: parent
                    running: parent.status === Image.Loading
                    visible: running
                }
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
                elide: Text.ElideRight
            }
            Label {
                Layout.fillWidth: true
                visible: model.author && model.author.length > 0
                text: model.author
                color: Theme.textSecondary
                font.pixelSize: Theme.h3
                elide: Text.ElideRight
            }
            Label {
                Layout.fillWidth: true
                text: {
                    const bits = []
                    if (model.format) bits.push(model.format.toUpperCase())
                    if (model.durationSeconds > 0) bits.push(formatDuration(model.durationSeconds))
                    if (model.bytesTotal > 0) bits.push(formatBytes(model.bytesTotal))
                    bits.push(model.stateString)
                    if (model.state === 4 && model.errorMessage) bits.push("— " + model.errorMessage)
                    return bits.join(" · ")
                }
                color: model.state === 4 ? Theme.error : Theme.textSecondary
                font.pixelSize: Theme.h3
                elide: Text.ElideRight
            }
            AppProgressBar {
                visible: model.state === 1 // Downloading
                Layout.fillWidth: true
                value: model.progress / 100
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
