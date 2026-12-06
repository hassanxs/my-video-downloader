import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    modal: true
    title: qsTr("ffmpeg")
    width: 520
    x: (parent.width - width) / 2
    y: (parent.height - height) / 2
    standardButtons: Dialog.Close

    background: Rectangle {
        radius: 2
        color: Theme.popupBackground
        border.width: 1
        border.color: Theme.border
    }

    contentItem: Item {
        implicitHeight: column.implicitHeight

        ColumnLayout {
            id: column
            anchors.fill: parent
            anchors.margins: 24
            spacing: 16

            Label {
                Layout.fillWidth: true
                text: ffmpegProvisioner.installed
                      ? qsTr("ffmpeg is available.")
                      : qsTr("ffmpeg was not found. It is required for HLS/DASH and 4K/8K adaptive downloads.")
                color: Theme.text
                font.pixelSize: Theme.h2
                wrapMode: Text.Wrap
            }

            Label {
                Layout.fillWidth: true
                visible: ffmpegProvisioner.installed
                text: settings.ffmpegPath.length > 0 ? settings.ffmpegPath
                                                     : qsTr("(found on PATH)")
                color: Theme.textSecondary
                font.pixelSize: Theme.h3
                elide: Text.ElideMiddle
            }

            AppProgressBar {
                Layout.fillWidth: true
                visible: ffmpegProvisioner.busy
                value: ffmpegProvisioner.progress
            }

            Label {
                Layout.fillWidth: true
                text: ffmpegProvisioner.statusText
                color: Theme.textSecondary
                font.pixelSize: Theme.h3
                wrapMode: Text.Wrap
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                PrimaryButton {
                    text: qsTr("Download ffmpeg %1").arg(ffmpegProvisioner.ffmpegVersion)
                    visible: !ffmpegProvisioner.installed && !ffmpegProvisioner.busy
                    onClicked: ffmpegProvisioner.downloadAndInstall()
                }
                SecondaryButton {
                    text: qsTr("Cancel Download")
                    visible: ffmpegProvisioner.busy
                    onClicked: ffmpegProvisioner.cancel()
                }
                Item { Layout.fillWidth: true }
                SecondaryButton {
                    text: qsTr("Close")
                    onClicked: root.close()
                }
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("The app downloads the pinned gyan.dev essentials build (GPL) into " +
                           "your application data folder and verifies its SHA-256 checksum. " +
                           "You can also place ffmpeg on your PATH or set it manually in Preferences.")
                color: Theme.textDisabled
                font.pixelSize: Theme.h5
                wrapMode: Text.Wrap
            }
        }
    }
}
