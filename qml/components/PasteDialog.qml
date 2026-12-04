import QtQuick
import QtQuick.Controls

Dialog {
    id: root
    title: qsTr("Paste Link")
    modal: true
    width: 520
    x: (parent.width - width) / 2
    y: (parent.height - height) / 2
    standardButtons: Dialog.Ok | Dialog.Cancel

    onAccepted: if (field.text.length > 0) downloadManager.pasteUrl(field.text)

    contentItem: AppTextField {
        id: field
        placeholderText: qsTr("https://...")
    }
}
