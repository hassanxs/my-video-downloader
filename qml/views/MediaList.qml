import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        MediaListHeader {
            Layout.fillWidth: true
            onCategorySelected: mediaProxy.category = index
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: mediaProxy.category === 5 ? 1 : 0

            Item {
                RowLayout {
                    anchors.fill: parent
                    spacing: 0

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        ListView {
                            id: list
                            anchors.fill: parent
                            clip: true
                            model: mediaProxy
                            property string currentId: ""

                            delegate: MediaItemDelegate {}

                            ScrollBar.vertical: ScrollBar {}

                            Keys.onDeletePressed: if (list.currentId.length > 0) downloadManager.remove(list.currentId)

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

                    MediaDetails {
                        Layout.preferredWidth: 300
                        Layout.fillHeight: true
                        selectedId: list.currentId
                    }
                }
            }

            SubscriptionsView {}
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
}
