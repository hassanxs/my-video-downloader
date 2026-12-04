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
        implicitHeight: 120
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 20
            spacing: 12
            Label { text: qsTr("Output format"); color: Theme.textSecondary; font.pixelSize: Theme.h3 }
            ComboBox {
                id: format
                Layout.fillWidth: true
                model: ["mp4", "webm", "mkv", "m4a"]
            }
            Label { text: qsTr("Remux copies streams (fast); M4A extracts audio."); color: Theme.textSecondary; font.pixelSize: Theme.h5 }
        }
    }

    onAccepted: {
        if (root.itemId.length > 0)
            downloadManager.convert(root.itemId, format.currentText);
    }
}
