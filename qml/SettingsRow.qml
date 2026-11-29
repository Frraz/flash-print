import QtQuick
import FlashPrint

// Label (+ optional description) on the left, control on the right.
Item {
    id: row
    property string label
    property string description
    property var pal: Theme.pal
    property bool last: false
    default property alias control: slot.data

    width: parent ? parent.width : 480
    height: Math.max(52, texts.implicitHeight + 24, slot.childrenRect.height + 20)

    Column {
        id: texts
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.right: slot.left
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        spacing: 3
        Text {
            width: parent.width
            text: row.label
            color: row.pal.text
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
        Text {
            visible: row.description !== ""
            width: parent.width
            text: row.description
            color: row.pal.textDim
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }

    Item {
        id: slot
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        width: childrenRect.width
        height: childrenRect.height
    }

    Rectangle {
        visible: !row.last
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.right: parent.right
        height: 1
        color: row.pal.divider
    }
}
