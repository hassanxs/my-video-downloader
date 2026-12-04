import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtWebEngine

Item {
    id: root
    property string currentUrl: ""

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Nav bar
        Item {
            Layout.fillWidth: true
            implicitHeight: 56
            Rectangle { anchors.fill: parent; color: Theme.surface }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                spacing: 4

                IconButton { icon.name: "home"; text: qsTr("Show Home Page"); onClicked: root.currentUrl = "" }
                IconButton { icon.name: "back"; text: qsTr("Go Back"); enabled: view.canGoBack; onClicked: view.goBack() }
                IconButton { icon.name: "forward"; text: qsTr("Go Forward"); enabled: view.canGoForward; onClicked: view.goForward() }
                AppSearchBox {
                    Layout.fillWidth: true
                    onAccepted: root.currentUrl = text
                }
                Button {
                    text: qsTr("Search")
                    enabled: root.currentUrl.length > 0
                    onClicked: view.url = root.currentUrl
                }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.currentUrl.length > 0 ? 1 : 0

            // Home grid
            Item {
                GridLayout {
                    anchors.centerIn: parent
                    columns: 5
                    columnSpacing: 24
                    rowSpacing: 24
                    Repeater {
                        model: [
                            { name: qsTr("YouTube"), url: "https://www.youtube.com" },
                            { name: qsTr("Soundcloud"), url: "https://soundcloud.com" },
                            { name: qsTr("Facebook"), url: "https://www.facebook.com" },
                            { name: qsTr("Vimeo"), url: "https://vimeo.com" },
                            { name: qsTr("TikTok"), url: "https://www.tiktok.com" },
                            { name: qsTr("Naver.tv"), url: "https://tv.naver.com" },
                            { name: qsTr("Twitch"), url: "https://www.twitch.tv" },
                            { name: qsTr("Dailymotion"), url: "https://www.dailymotion.com" },
                            { name: qsTr("BiliBili"), url: "https://www.bilibili.com" },
                            { name: qsTr("Rumble"), url: "https://rumble.com" }
                        ]
                        Button {
                            text: modelData.name
                            onClicked: root.currentUrl = modelData.url
                        }
                    }
                }
            }

            WebEngineView {
                id: view
                Layout.fillWidth: true
                Layout.fillHeight: true
                url: root.currentUrl
                onLoadingChanged: {
                    if (loadRequest.status === WebEngineView.LoadSucceededStatus)
                        root.currentUrl = loadRequest.url.toString()
                }
            }
        }
    }
}
