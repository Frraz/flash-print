import QtQuick
import FlashPrint

Item {
    id: btn
    property string icon
    property bool checked: false
    property bool filledIcon: false
    property bool dashedIcon: false
    property string tip
    property string shortcut
    property string hint
    property real stroke: 1.7
    property var pal: Theme.pal
    signal clicked()
    signal doubleClicked()

    width: Theme.buttonSize
    height: Theme.buttonSize
    z: area.containsMouse ? 10 : 0
    opacity: enabled ? 1 : 0.3
    Behavior on opacity { NumberAnimation { duration: Theme.fast } }

    Rectangle {
        anchors.fill: parent
        radius: Theme.buttonRadius
        color: btn.checked ? btn.pal.activeFill
             : area.pressed ? btn.pal.pressed
             : area.containsMouse ? btn.pal.hover : "transparent"
        Behavior on color { ColorAnimation { duration: Theme.fast } }
    }

    Icon {
        anchors.centerIn: parent
        width: 18
        height: 18
        path: btn.icon
        filled: btn.filledIcon
        dashed: btn.dashedIcon
        stroke: btn.checked ? btn.stroke + 0.3 : btn.stroke
        color: btn.checked ? btn.pal.activeIcon : btn.pal.text
        scale: area.pressed ? 0.88 : 1
        Behavior on scale { NumberAnimation { duration: 90; easing.type: Easing.OutQuad } }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: btn.clicked()
        onDoubleClicked: btn.doubleClicked()
    }

    Timer {
        interval: 450
        running: area.containsMouse && btn.tip !== ""
        onTriggered: tipItem.shown = true
    }
    Connections {
        target: area
        function onContainsMouseChanged() { if (!area.containsMouse) tipItem.shown = false }
        function onPressed() { tipItem.shown = false }
    }
    Tip {
        id: tipItem
        text: btn.tip
        shortcut: btn.shortcut
        hint: btn.hint
    }
}
