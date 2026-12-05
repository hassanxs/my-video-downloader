import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtWebEngine

Item {
    id: root
    property string currentUrl: ""

    function looksLikeUrl(text) {
        return /^[a-zA-Z][a-zA-Z0-9+.-]*:\/\//.test(text)
               || /^[\w-]+(\.[\w-]+)+([/?#].*)?$/.test(text)
    }

    function navigateTo(text) {
        const value = text.trim()
        if (!value)
            return
        currentUrl = looksLikeUrl(value) ? value
                                         : "https://www.google.com/search?q=" + encodeURIComponent(value)
    }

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

                IconButton { icon.name: "home"; text: qsTr("Home"); onClicked: currentUrl = "" }
                IconButton { icon.name: "back"; text: qsTr("Back"); enabled: view.canGoBack; onClicked: view.goBack() }
                IconButton { icon.name: "forward"; text: qsTr("Forward"); enabled: view.canGoForward; onClicked: view.goForward() }
                IconButton { icon.name: "refresh"; text: qsTr("Reload"); onClicked: view.reload() }
                AppSearchBox {
                    Layout.fillWidth: true
                    placeholderText: qsTr("Search or enter address")
                    onAccepted: root.navigateTo(text)
                }
                PrimaryButton {
                    text: qsTr("Download This Page")
                    visible: downloadManager.supportsUrl(currentUrl)
                    onClicked: downloadManager.pasteUrl(currentUrl)
                }
                SecondaryButton {
                    text: qsTr("Subscribe")
                    visible: currentUrl.indexOf("/channel/") >= 0
                             || currentUrl.indexOf("list=") >= 0
                             || currentUrl.indexOf("/@") >= 0
                    onClicked: subscriptionManager.add(currentUrl)
                }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: currentUrl.length > 0 ? 1 : 0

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
                        delegate: Button {
                            text: modelData.name
                            onClicked: currentUrl = modelData.url
                        }
                    }
                }
            }

            WebEngineView {
                id: view
                Layout.fillWidth: true
                Layout.fillHeight: true
                onLoadingChanged: {
                    if (loadRequest.status === WebEngineView.LoadSucceededStatus)
                        currentUrl = loadRequest.url.toString()
                }
            }
        }

        // Explicit navigation is driven from the nav bar so the URL field is
        // never overwritten mid-load.
        Connections {
            target: root
            function onCurrentUrlChanged() {
                if (currentUrl.length > 0 && QUrl(view.url) !== QUrl(currentUrl))
                    view.url = currentUrl
            }
        }
    }
}
