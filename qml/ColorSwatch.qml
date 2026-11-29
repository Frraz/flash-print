import QtQuick
import FlashPrint

Item {
    id: swatch
    property color swatchColor
    property bool selected: false
    property var pal: Theme.pal
    signal clicked()

    width: 26
    height: Theme.buttonSize

    Rectangle { // selection ring
        anchors.centerIn: parent
        width: 24
        height: 24
        radius: 12
        color: "transparent"
        border.width: 2
        border.color: swatch.selected ? swatch.pal.text : area.containsMouse ? swatch.pal.divider : "transparent"
        Behavior on border.color { ColorAnimation { duration: Theme.fast } }
    }
    Rectangle {
        anchors.centerIn: parent
        width: swatch.selected ? 15 : 17
        height: width
        radius: width / 2
        color: swatch.swatchColor
        border.width: 1
        border.color: swatch.pal.isDark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(0, 0, 0, 0.18)
        scale: area.pressed ? 0.85 : 1
        Behavior on width { NumberAnimation { duration: Theme.fast; easing.type: Easing.OutQuad } }
        Behavior on scale { NumberAnimation { duration: 90 } }
    }
    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: swatch.clicked()
    }
}
