import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    StackLayout {
        anchors.fill: parent
        currentIndex: list.detailsId.length > 0 ? 1 : 0

        // ---- Main list ------------------------------------------------------
        ColumnLayout {
            opacity: StackLayout.isCurrentItem ? 1 : 0
            visible: opacity > 0.01
            Behavior on opacity { NumberAnimation { duration: Theme.motionDuration; easing.type: Easing.InOutQuad } }
            spacing: 0

            MediaListHeader {
                Layout.fillWidth: true
                onCategorySelected: mediaProxy.category = index
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ListView {
                    id: list
                    anchors.fill: parent
                    clip: true
                    model: mediaProxy
                    property string currentId: ""
                    property string detailsId: ""

                    delegate: MediaItemDelegate {}

                    add: Transition {
                        NumberAnimation { properties: "y"; from: -12; duration: Theme.motionDuration; easing.type: Easing.InOutQuad }
                    }
                    move: Transition {
                        NumberAnimation { properties: "x,y"; duration: Theme.motionDuration; easing.type: Easing.InOutQuad }
                    }
                    remove: Transition {
                        NumberAnimation { property: "opacity"; to: 0; duration: 120; easing.type: Easing.InOutQuad }
                    }

                    ScrollBar.vertical: ScrollBar {}

                    Keys.onDeletePressed: if (list.currentId.length > 0) downloadManager.remove(list.currentId)

                    function openDetails(id) {
                        list.currentId = id
                        list.detailsId = id
                    }

                    onCurrentIndexChanged: {
                        currentId = currentIndex >= 0 && currentIndex < count
                                ? model.idAt(currentIndex)
                                : ""
                    }

                    EmptyState {
                        anchors.centerIn: parent
                        visible: mediaProxy.count() === 0
                        title: downloadModel.count === 0
                               ? qsTr("No items to see yet")
                               : qsTr("No matching items")
                        subtitle: downloadModel.count === 0
                                  ? qsTr("Paste a link or browse to a supported site.")
                                  : qsTr("Try a different search or category.")
                    }
                }
            }

            // Footer status bar (34 px)
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 34
                color: Theme.surface
                Rectangle { anchors.top: parent.top; width: parent.width; height: 1; color: Theme.delimiter }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 16

                    Label {
                        text: qsTr("%1 items").arg(mediaProxy.count())
                        color: Theme.textSecondary
                        font.pixelSize: Theme.h3
                    }
                    Label {
                        text: qsTr("%1 downloading").arg(downloadManager.activeCount)
                        color: downloadManager.activeCount > 0 ? Theme.primary : Theme.statusText
                        font.pixelSize: Theme.h3
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: settings.smartMode ? qsTr("Smart Mode on") : qsTr("Smart Mode off")
                        color: settings.smartMode ? Theme.primary : Theme.statusText
                        font.pixelSize: Theme.h3
                    }
                }
            }
        }

        // ---- Details screen (reference S05) ----------------------------------
        Item {
            opacity: StackLayout.isCurrentItem ? 1 : 0
            visible: opacity > 0.01
            Behavior on opacity { NumberAnimation { duration: Theme.motionDuration; easing.type: Easing.InOutQuad } }

            MediaDetails {
                anchors.fill: parent
                selectedId: list.detailsId
            }

            IconButton {
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.margins: Theme.spaceM
                icon.name: "back"
                text: qsTr("Back")
                onClicked: list.detailsId = ""
            }
        }
    }
}
