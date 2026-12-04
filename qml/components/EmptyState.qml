import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    width: 360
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
            radius: 8
            color: Theme.placeholder
        }
        Label {
            Layout.alignment: Qt.AlignHCenter
            text: root.title
            color: Theme.textSecondary
            font.pixelSize: Theme.h2
            horizontalAlignment: Text.AlignHCenter
        }
        Label {
            Layout.fillWidth: true
            visible: root.subtitle.length > 0
            text: root.subtitle
            color: Theme.textDisabled
            font.pixelSize: Theme.h3
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
    }
}
