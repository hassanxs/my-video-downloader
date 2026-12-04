import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    id: root
    implicitHeight: 56
    spacing: 8

    property int currentIndex: 0
    signal filterRequested()
    signal sortRequested()

    Repeater {
        model: [qsTr("All"), qsTr("Video"), qsTr("Audio"), qsTr("Playlists"),
                qsTr("Channels"), qsTr("Subscriptions"), qsTr("Processed")]
        TabLink {
            text: modelData
            selected: root.currentIndex === index
            onClicked: root.currentIndex = index
        }
    }

    Item { Layout.fillWidth: true }

    Label {
        Layout.preferredWidth: 80
        text: qsTr("%n items", "", downloadModel.count)
        color: Theme.textSecondary
        font.pixelSize: Theme.h2
        horizontalAlignment: Text.AlignRight
    }

    IconButton {
        icon.name: "filter"
        text: qsTr("Show Filter Box")
        onClicked: root.filterRequested()
    }
    IconButton {
        icon.name: "sort"
        text: qsTr("Sort")
        onClicked: root.sortRequested()
    }
}
