pragma Singleton
import QtQuick

// Monochrome, two-tone design. No brand hue: the primary action is simply the
// highest-contrast element (white on dark, ink on light).
QtObject {
    id: theme

    // Set by the overlay from the brightness behind the toolbar.
    property bool dark: true
    readonly property QtObject pal: dark ? darkPalette : lightPalette

    readonly property QtObject darkPalette: QtObject {
        readonly property bool isDark: true
        readonly property color surface: Qt.rgba(28 / 255, 28 / 255, 31 / 255, 0.97)
        readonly property color surfaceBorder: Qt.rgba(1, 1, 1, 0.10)
        readonly property color outerBorder: Qt.rgba(0, 0, 0, 0.55)
        readonly property color highlight: Qt.rgba(1, 1, 1, 0.045)
        readonly property color hover: Qt.rgba(1, 1, 1, 0.08)
        readonly property color pressed: Qt.rgba(1, 1, 1, 0.14)
        readonly property color divider: Qt.rgba(1, 1, 1, 0.10)
        readonly property color text: "#F2F2F3"
        readonly property color textDim: "#9A9AA1"
        readonly property color activeFill: Qt.rgba(1, 1, 1, 0.15)
        readonly property color activeIcon: "#FFFFFF"
        readonly property color primary: "#F5F5F6"
        readonly property color primaryText: "#0A0A0B"
        readonly property color field: Qt.rgba(1, 1, 1, 0.06)
        readonly property color fieldBorder: Qt.rgba(1, 1, 1, 0.10)
        readonly property color windowBg: "#161618"
        readonly property color sidebarBg: "#1C1C1F"
        readonly property color tipBg: "#0E0E10"
        readonly property real shadowOpacity: 0.55
    }

    readonly property QtObject lightPalette: QtObject {
        readonly property bool isDark: false
        readonly property color surface: Qt.rgba(250 / 255, 250 / 255, 250 / 255, 0.97)
        readonly property color surfaceBorder: Qt.rgba(1, 1, 1, 0.9)
        readonly property color outerBorder: Qt.rgba(0, 0, 0, 0.16)
        readonly property color highlight: Qt.rgba(1, 1, 1, 0.6)
        readonly property color hover: Qt.rgba(0, 0, 0, 0.055)
        readonly property color pressed: Qt.rgba(0, 0, 0, 0.10)
        readonly property color divider: Qt.rgba(0, 0, 0, 0.10)
        readonly property color text: "#18181B"
        readonly property color textDim: "#6B6B73"
        readonly property color activeFill: Qt.rgba(24 / 255, 24 / 255, 27 / 255, 0.10)
        readonly property color activeIcon: "#0A0A0B"
        readonly property color primary: "#18181B"
        readonly property color primaryText: "#FFFFFF"
        readonly property color field: Qt.rgba(0, 0, 0, 0.04)
        readonly property color fieldBorder: Qt.rgba(0, 0, 0, 0.10)
        readonly property color windowBg: "#F4F4F5"
        readonly property color sidebarBg: "#EBEBED"
        readonly property color tipBg: "#18181B"
        readonly property real shadowOpacity: 0.28
    }

    readonly property real panelRadius: 16
    readonly property real buttonRadius: 10
    readonly property int buttonSize: 34
    readonly property int fast: 110
    readonly property int normal: 170

    // Annotation colours: vivid, readable on light and dark captures.
    readonly property var palette: ["#FF453A", "#FF9F0A", "#FFD60A", "#32D74B", "#64D2FF",
                                    "#0A84FF", "#BF5AF2", "#FF375F", "#FFFFFF", "#1C1C1E"]
    readonly property var strokePresets: [2, 3, 5, 8, 12, 20]
    readonly property var fontPresets: [14, 18, 24, 32, 48, 72]
}
