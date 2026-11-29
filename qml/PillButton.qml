import QtQuick
import FlashPrint

// Labelled action button. `primary` is the single highest-contrast element.
Item {
    id: btn
    property string icon
    property string label
    property string tip
    property string shortcut
    property bool primary: false
    property var pal: Theme.pal
    signal clicked()

    width: row.implicitWidth + 26
    height: Theme.buttonSize
    z: area.containsMouse ? 10 : 0

    Rectangle {
        anchors.fill: parent
        radius: Theme.buttonRadius
        color: btn.primary ? btn.pal.primary
             : area.pressed ? btn.pal.pressed : area.containsMouse ? btn.pal.hover : btn.pal.field
        border.color: btn.primary ? "transparent" : btn.pal.fieldBorder
        Behavior on color { ColorAnimation { duration: Theme.fast } }

        Rectangle { // hover / press veil on the primary button
            anchors.fill: parent
            radius: parent.radius
            visible: btn.primary
            color: area.pressed ? Qt.rgba(0.5, 0.5, 0.5, 0.25) : area.containsMouse ? Qt.rgba(0.5, 0.5, 0.5, 0.12) : "transparent"
            Behavior on color { ColorAnimation { duration: Theme.fast } }
        }
    }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 7
        scale: area.pressed ? 0.95 : 1
        Behavior on scale { NumberAnimation { duration: 90 } }
        Icon {
            visible: btn.icon !== ""
            anchors.verticalCenter: parent.verticalCenter
            width: 16
            height: 16
            path: btn.icon
            color: btn.primary ? btn.pal.primaryText : btn.pal.text
            stroke: btn.primary ? 2.0 : 1.7
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: btn.label
            color: btn.primary ? btn.pal.primaryText : btn.pal.text
            font.pixelSize: 13
            font.weight: btn.primary ? Font.DemiBold : Font.Medium
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: btn.clicked()
    }

    Timer {
        interval: 450
        running: area.containsMouse && btn.tip !== ""
        onTriggered: tipItem.shown = true
    }
    Connections {
        target: area
        function onContainsMouseChanged() { if (!area.containsMouse) tipItem.shown = false }
    }
    Tip {
        id: tipItem
        text: btn.tip
        shortcut: btn.shortcut
    }
}
