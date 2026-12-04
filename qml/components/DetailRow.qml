import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    Layout.fillWidth: true
    spacing: 8

    property alias label: labelText.text
    property alias value: valueText.text

    Label {
        id: labelText
        Layout.preferredWidth: 110
        color: Theme.textSecondary
        font.pixelSize: Theme.h3
        elide: Text.ElideRight
    }
    Label {
        id: valueText
        Layout.fillWidth: true
        color: Theme.text
        font.pixelSize: Theme.h3
        elide: Text.ElideRight
    }
}
