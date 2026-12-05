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

                            onCurrentIndexChanged: {
                                currentId = currentIndex >= 0 && currentIndex < count
                                        ? model.idAt(currentIndex)
                                        : ""
                            }

                            EmptyState {
                                anchors.centerIn: parent
                                visible: mediaProxy.count === 0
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
    }
}
