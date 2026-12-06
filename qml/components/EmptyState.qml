import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    width: 400
    implicitHeight: column.implicitHeight

    property string title: ""
    property string subtitle: ""

    ColumnLayout {
        id: column
        anchors.centerIn: parent
        width: parent.width
        spacing: 12

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            width: 96
            height: 96
            radius: Theme.radiusPanel
            color: Theme.surfaceAlt
            border.width: 1
            border.color: Theme.delimiter
            Text {
                anchors.centerIn: parent
                text: "↓"
                color: Theme.primary
                font.pixelSize: 40
                font.weight: Font.Medium
            }
        }
        Label {
            Layout.fillWidth: true
            text: root.title
            color: Theme.text
            font.pixelSize: Theme.h1
            font.weight: Font.Medium
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
        Label {
            Layout.fillWidth: true
            visible: root.subtitle.length > 0
            text: root.subtitle
            color: Theme.textSecondary
            font.pixelSize: Theme.h3
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
    }
}
