pragma Singleton
import QtQuick

// Design tokens for My Video Downloader.
// Type scale, spacing, radii and layout constants follow the recovered
// reference documentation; the palette is this project's own (indigo), not the
// reference app's green.
QtObject {
    // "system" follows the OS, "dark"/"light" force a palette.
    property string mode: "system"
    readonly property bool dark: mode === "dark"
                                 || (mode !== "light"
                                     && Qt.styleHints.colorScheme === Qt.ColorScheme.Dark)

    // --- Brand palette (matches the captured reference design tokens) ------
    readonly property color primary: dark ? "#5FB21F" : "#5CB400"
    readonly property color primaryDark: "#369300"
    readonly property color primaryText: "#FFFFFF"
    readonly property color accent: "#FFCB00"

    // Surfaces follow the recovered design tokens (light/dark).
    readonly property color background: dark ? "#292929" : "#FFFFFF"
    readonly property color surface: dark ? "#262626" : "#F2F2F2"
    readonly property color surfaceAlt: dark ? "#333333" : "#F6F6F6"
    readonly property color popupBackground: dark ? "#383838" : "#FFFFFF"
    readonly property color controlPanel: dark ? "#3C3C3C" : "#EAEAEA"
    readonly property color notification: dark ? "#333333" : "#FFFFFF"

    readonly property color text: dark ? "#FFFFFF" : "#000000"
    readonly property color textSecondary: "#8C8C8C"
    readonly property color textDisabled: "#B1B1B1"
    readonly property color statusText: "#7F7F7F"

    readonly property color border: "#E9E9E9"
    readonly property color delimiter: dark ? "#4D4D4D" : "#D1D1D1"

    readonly property color error: "#FC461E"
    readonly property color danger: "#FF2B00"
    readonly property color success: "#4BC70C"
    readonly property color warning: "#FFCB00"
    readonly property color attention: dark ? "#D55B00" : "#FC7B1E"
    readonly property color link: primary
    readonly property color linkHover: "#125688"

    readonly property color hovered: "#F7F7F7"
    readonly property color listHovered: "#E9E9E9"
    readonly property color selectedItem: dark ? "#383C40" : "#FDF8E6"
    readonly property color selectedDelimiter: "#F8E6AB"
    readonly property color placeholder: dark ? "#575757" : "#E4E4E4"
    readonly property color overlay: "#A6000000" // 65% black

    readonly property double disabledOpacity: dark ? 0.6 : 0.4

    // --- Type scale (from reference docs) ------------------------------------
    readonly property int h0: 28
    readonly property int h1: 18
    readonly property int h2: 14
    readonly property int h3: 12
    readonly property int h4: 14
    readonly property int h5: 10

    readonly property int h0LineHeight: 38
    readonly property int h1LineHeight: 24
    readonly property int h2LineHeight: 20
    readonly property int h3LineHeight: 20
    readonly property int h4LineHeight: 20
    readonly property int h5LineHeight: 10

    // --- Spacing / radius -----------------------------------------------------
    readonly property int spaceXS: 8
    readonly property int spaceS: 12
    readonly property int spaceM: 16
    readonly property int spaceL: 20
    readonly property int spaceXL: 24

    readonly property int radiusToolbar: 2
    readonly property int radiusPanel: 6
    readonly property int radiusPanelItem: 4
    readonly property int radiusDialog: 2

    // --- Layout --------------------------------------------------------------
    readonly property int windowMinWidth: 950
    readonly property int windowMinHeight: 640
    readonly property int toolbarHeight: 64
    readonly property int menuBarItemHeight: 30
    readonly property int mediaListItemHeight: 64
    readonly property int notificationWidth: 348
    readonly property int controlPanelWidth: 372
    readonly property int controlPanelMinHeight: 602

    // --- Motion --------------------------------------------------------------
    readonly property int motionDuration: 150
}
