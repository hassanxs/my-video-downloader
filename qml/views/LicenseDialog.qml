import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    modal: true
    width: 560
    height: 480
    x: (parent.width - width) / 2
    y: (parent.height - height) / 2
    title: qsTr("License")
    standardButtons: Dialog.Close

    background: Rectangle {
        radius: 2
        color: Theme.popupBackground
        border.width: 1
        border.color: Theme.border
    }

    contentItem: ScrollView {
        clip: true

        ColumnLayout {
            id: column
            width: parent.width
            anchors.margins: 24
            spacing: 16

            RowLayout {
                Layout.fillWidth: true
                spacing: 16
                Rectangle {
                    Layout.preferredWidth: 64
                    Layout.preferredHeight: 64
                    radius: 32
                    color: Theme.success
                    Text {
                        anchors.centerIn: parent
                        text: "✓"
                        color: "#FFFFFF"
                        font.pixelSize: 32
                    }
                }
                ColumnLayout {
                    Label {
                        text: qsTr("My Video Downloader %1").arg(Qt.application.version)
                        color: Theme.text
                        font.pixelSize: Theme.h1
                        font.weight: Font.Medium
                    }
                    Label {
                        text: qsTr("Free, clean-room build")
                        color: Theme.success
                        font.pixelSize: Theme.h3
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("This build is an independent, MIT-licensed implementation. " +
                           "It contains no licensed activation system and no proprietary code.")
                color: Theme.text
                font.pixelSize: Theme.h2
                wrapMode: Text.Wrap
            }

            MenuSeparator {}

            Label { text: qsTr("Included"); color: Theme.textSecondary; font.pixelSize: Theme.h3 }
            Label {
                Layout.fillWidth: true
                text: qsTr("• Direct downloads and HLS/DASH via ffmpeg\n" +
                           "• YouTube, Vimeo, SoundCloud, Bilibili, TikTok and oEmbed services\n" +
                           "• Media list, details, convert/remux, subtitles\n" +
                           "• Smart Mode link detection")
                color: Theme.text
                font.pixelSize: Theme.h3
            }

            Label { text: qsTr("Not included"); color: Theme.textSecondary; font.pixelSize: Theme.h3 }
            Label {
                Layout.fillWidth: true
                text: qsTr("• License activation or feature unlocking\n" +
                           "• Cloud account sign-in\n" +
                           "• AI features")
                color: Theme.text
                font.pixelSize: Theme.h3
            }

            Item { Layout.fillHeight: true }

            SecondaryButton {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("Close")
                onClicked: root.close()
            }
        }
    }
}
