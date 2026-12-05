import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Minimal directory/file picker used instead of QtQuick.Dialogs (not bundled
// with every Qt install). In folder mode it returns the browsed directory; in
// file mode it returns the chosen file path.
Dialog {
    id: root
    modal: true
    title: selectFile ? qsTr("Choose file") : qsTr("Choose folder")
    width: 560
    height: 440
    x: (parent.width - width) / 2
    y: (parent.height - height) / 2

    property string initialFolder: ""
    property bool selectFile: false
    property var nameFilters: []
    property string selectedPath: ""

    signal pathSelected(string path)

    background: Rectangle {
        radius: 2
        color: Theme.popupBackground
        border.width: 1
        border.color: Theme.border
    }

    FolderBrowser {
        id: fb
        folder: root.initialFolder.length > 0 ? root.initialFolder : settings.homeFolder
        showFiles: root.selectFile
        nameFilters: root.nameFilters
    }

    contentItem: ColumnLayout {
        anchors.fill: parent
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            spacing: 8

            IconButton {
                icon.name: "back"
                text: qsTr("Up")
                onClicked: fb.cdUp()
            }
            Label {
                Layout.fillWidth: true
                text: fb.folder
                color: Theme.textSecondary
                font.pixelSize: Theme.h3
                elide: Text.ElideMiddle
            }
        }

        ListView {
            id: view
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: fb
            highlight: Rectangle { color: Theme.selectedItem; radius: 4 }

            delegate: ItemDelegate {
                width: view.width
                implicitHeight: 36
                text: fileName
                icon.name: fileIsDir ? "folder" : "file"
                highlighted: ListView.isCurrentItem
                onClicked: {
                    view.currentIndex = index
                    if (fileIsDir)
                        fb.folder = filePath
                    else
                        root.selectedPath = filePath
                }
                onDoubleClicked: {
                    if (fileIsDir)
                        fb.folder = filePath
                    else {
                        root.selectedPath = filePath
                        root.pathSelected(filePath)
                        root.accept()
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            Layout.bottomMargin: 12
            spacing: 8

            Label {
                Layout.fillWidth: true
                text: root.selectFile
                      ? (root.selectedPath.length > 0 ? root.selectedPath : qsTr("No file selected"))
                      : fb.folder
                color: Theme.textSecondary
                font.pixelSize: Theme.h3
                elide: Text.ElideMiddle
            }
            SecondaryButton {
                text: qsTr("Cancel")
                onClicked: root.reject()
            }
            PrimaryButton {
                text: root.selectFile ? qsTr("Select File") : qsTr("Select This Folder")
                enabled: root.selectFile ? root.selectedPath.length > 0 : true
                onClicked: {
                    root.pathSelected(root.selectFile ? root.selectedPath : fb.folder)
                    root.accept()
                }
            }
        }
    }
}
