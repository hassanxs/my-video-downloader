import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    title: qsTr("Convert")
    modal: true
    width: 420
    x: (parent.width - width) / 2
    y: (parent.height - height) / 2
    standardButtons: Dialog.Ok | Dialog.Cancel

    property var itemId: ""

    background: Rectangle {
        radius: 2
        color: Theme.popupBackground
        border.width: 1
        border.color: Theme.border
    }

    contentItem: Item {
        implicitHeight: 150
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 24
            spacing: 12

            Label {
                Layout.fillWidth: true
                text: downloadManager.itemById(root.itemId)
                      ? downloadManager.itemById(root.itemId).fileName : ""
                color: Theme.textSecondary
                font.pixelSize: Theme.h3
                elide: Text.ElideMiddle
            }
            Label { text: qsTr("Output format"); color: Theme.text; font.pixelSize: Theme.h2; font.weight: Font.Medium }

            ComboBox {
                id: format
                Layout.fillWidth: true
                model: ["mp4", "mkv", "webm", "m4a"]
                Component.onCompleted: currentIndex = 0
            }
            Label {
                Layout.fillWidth: true
                text: {
                    switch (format.currentText) {
                    case "webm": return qsTr("WebM transcode (VP8 + Vorbis).")
                    case "m4a": return qsTr("M4A extracts the audio track.")
                    default: return qsTr("MP4/MKV remux copies streams (fast).")
                    }
                }
                color: Theme.textSecondary
                font.pixelSize: Theme.h3
                wrapMode: Text.Wrap
            }
        }
    }

    onAccepted: {
        if (root.itemId.length > 0)
            downloadManager.convert(root.itemId, format.currentText);
    }
}
