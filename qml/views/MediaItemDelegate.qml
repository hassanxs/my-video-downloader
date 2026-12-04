import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    implicitHeight: 64
    width: ListView.view ? ListView.view.width : 0

    property bool selected: false

    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        radius: 4
        color: root.selected ? Theme.selectedItem
             : root.hovered ? Theme.listHovered
             : "transparent"
    }

    HoverHandler { id: hover }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 12

        Rectangle {
            Layout.preferredWidth: 70
            Layout.preferredHeight: 40
            radius: 2
            color: Theme.placeholder
            Image {
                anchors.fill: parent
                source: "qrc:/qt/qml/MyVideoDownloader/resources/icons/app-icon.svg"
                fillMode: Image.PreserveAspectCrop
                visible: false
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
                text: {
                    const bits = []
                    if (model.format) bits.push(model.format)
                    if (model.bytesTotal > 0) bits.push(formatBytes(model.bytesTotal))
                    bits.push(model.stateString)
                    return bits.join(" · ")
                }
                color: Theme.textSecondary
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
            onClicked: menu.open()
        }
    }

    AppMenu {
        id: menu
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
        AppMenuItem {
            text: qsTr("Convert…")
            onTriggered: appActions.openConvert(model.itemId)
        }
        AppMenuItem {
            text: qsTr("Save Subtitles")
            enabled: model.captionUrl && model.captionUrl.length > 0
            onTriggered: appActions.openSubtitles(model.itemId, model.captionUrl)
        }
        AppMenuItem {
            text: qsTr("Show in Folder")
            onTriggered: downloadManager.openFolder(model.itemId)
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
}
