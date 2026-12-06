import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root
    spacing: 0

    property int currentIndex: 0
    property bool showFilter: false
    signal categorySelected(int index)

    RowLayout {
        Layout.fillWidth: true
        implicitHeight: 56
        spacing: 8

        Repeater {
            model: [qsTr("All"), qsTr("Video"), qsTr("Audio"), qsTr("Playlists"),
                    qsTr("Channels"), qsTr("Subscriptions"), qsTr("Processed")]
            TabLink {
                text: modelData
                selected: root.currentIndex === index
                onClicked: {
                    root.currentIndex = index
                    root.categorySelected(index)
                }
            }
        }

        Item { Layout.fillWidth: true }

        Label {
            text: qsTr("%1 items · %2 downloading")
                .arg(mediaProxy.count()).arg(downloadManager.activeCount)
            color: Theme.textSecondary
            font.pixelSize: Theme.h3
        }

        IconButton {
            icon.name: "filter"
            text: qsTr("Filter")
            onClicked: root.showFilter = !root.showFilter
        }
        IconButton {
            icon.name: "sort"
            text: qsTr("Sort")
            onClicked: sortMenu.open()
        }
    }

    RowLayout {
        Layout.fillWidth: true
        implicitHeight: 48
        visible: root.showFilter
        spacing: 8

        AppSearchBox {
            id: filterField
            Layout.fillWidth: true
            placeholderText: qsTr("Search by title, author, service or link")
            text: mediaProxy.filterText
            onTextChanged: mediaProxy.filterText = text
        }
        SecondaryButton {
            text: qsTr("Clear")
            onClicked: {
                filterField.clear()
                mediaProxy.filterText = ""
            }
        }
    }

    AppMenu {
        id: sortMenu
        AppMenuItem { text: qsTr("Date Added"); onTriggered: mediaProxy.sortMode = 0 }
        AppMenuItem { text: qsTr("Name"); onTriggered: mediaProxy.sortMode = 2 }
        AppMenuItem { text: qsTr("Largest first"); onTriggered: mediaProxy.sortMode = 4 }
        AppMenuItem { text: qsTr("State"); onTriggered: mediaProxy.sortMode = 5 }
    }
}
