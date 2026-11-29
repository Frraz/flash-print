import QtQuick
import FlashPrint

Item {
    id: toggle
    property bool checked: false
    property var pal: Theme.pal
    signal toggled(bool checked)

    implicitWidth: 38
    implicitHeight: 22

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: toggle.checked ? toggle.pal.primary : toggle.pal.field
        border.color: toggle.checked ? "transparent" : toggle.pal.fieldBorder
        Behavior on color { ColorAnimation { duration: Theme.fast } }
    }
    Rectangle {
        width: parent.height - 6
        height: width
        radius: width / 2
        y: 3
        x: toggle.checked ? parent.width - width - 3 : 3
        color: toggle.checked ? toggle.pal.primaryText : toggle.pal.textDim
        Behavior on x { NumberAnimation { duration: Theme.normal; easing.type: Easing.OutCubic } }
    }
    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: toggle.toggled(!toggle.checked)
    }
}
