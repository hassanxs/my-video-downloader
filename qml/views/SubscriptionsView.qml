import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    ListModel { id: subModel }

    function repopulate() {
        subModel.clear()
        const items = subscriptionManager.list()
        for (let i = 0; i < items.length; ++i)
            subModel.append(items[i])
    }

    Component.onCompleted: repopulate()

    Connections {
        target: subscriptionManager
        function onChanged() { root.repopulate() }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Toolbar
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 56
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            spacing: 8

            Label {
                text: qsTr("Subscriptions")
                color: Theme.text
                font.pixelSize: Theme.h1
                font.weight: Font.Medium
            }
            Item { Layout.fillWidth: true }
            SecondaryButton {
                text: qsTr("Check All")
                onClicked: subscriptionManager.checkNow("")
            }
            PrimaryButton {
                text: qsTr("Add Subscription")
                onClicked: addDialog.open()
            }
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: subModel
            spacing: 8
            ScrollBar.vertical: ScrollBar {}

            delegate: Rectangle {
                width: list.width
                implicitHeight: 72
                radius: 4
                color: Theme.surface

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 6

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Label {
                            Layout.fillWidth: true
                            text: model.title && model.title.length > 0 ? model.title : model.url
                            color: Theme.text
                            font.pixelSize: Theme.h2
                            elide: Text.ElideMiddle
                        }
                        Label {
                            text: (model.serviceId || "").toUpperCase()
                            color: Theme.primary
                            font.pixelSize: Theme.h5
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        Label {
                            Layout.fillWidth: true
                            text: model.lastChecked && model.lastChecked.length > 0
                                  ? qsTr("Checked %1").arg(model.lastChecked.replace("T", " ").slice(0, 16))
                                  : qsTr("Never checked")
                            color: Theme.textSecondary
                            font.pixelSize: Theme.h3
                            elide: Text.ElideMiddle
                        }
                        AppSwitch {
                            text: qsTr("Auto-download")
                            checked: model.autoDownload === 1 || model.autoDownload === true
                            onToggled: subscriptionManager.setAutoDownload(model.id, checked)
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Label {
                            Layout.fillWidth: true
                            text: model.url
                            color: Theme.textDisabled
                            font.pixelSize: Theme.h5
                            elide: Text.ElideMiddle
                        }
                        SecondaryButton {
                            text: qsTr("Check Now")
                            onClicked: subscriptionManager.checkNow(model.id)
                        }
                        SecondaryButton {
                            text: qsTr("Remove")
                            onClicked: subscriptionManager.remove(model.id)
                        }
                    }
                }
            }

            EmptyState {
                anchors.centerIn: parent
                visible: subModel.count === 0
                title: qsTr("No subscriptions yet")
                subtitle: qsTr("Add a YouTube channel or playlist to download new videos automatically.")
            }
        }

        Label {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Automatic checks every %1 minutes").arg(subscriptionManager.checkIntervalMinutes)
            color: Theme.textDisabled
            font.pixelSize: Theme.h5
        }
    }

    Dialog {
        id: addDialog
        modal: true
        title: qsTr("Add Subscription")
        width: 520
        x: (parent.width - width) / 2
        y: (parent.height - height) / 2
        standardButtons: Dialog.Ok | Dialog.Cancel

        background: Rectangle {
            radius: 2
            color: Theme.popupBackground
            border.width: 1
            border.color: Theme.border
        }

        contentItem: AppTextField {
            id: field
            placeholderText: qsTr("https://www.youtube.com/@channel or /playlist?list=…")
        }

        onAccepted: if (field.text.trim().length > 0) subscriptionManager.add(field.text)
        onClosed: field.text = ""
    }
}
