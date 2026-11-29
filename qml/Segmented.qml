import QtQuick
import FlashPrint

// Compact segmented control. model: [{ text, value }]
Item {
    id: seg
    property var model: []
    property var value
    property var pal: Theme.pal
    property int itemPadding: 12
    signal activated(var value)

    implicitWidth: row.implicitWidth + 6
    implicitHeight: 30

    Rectangle {
        anchors.fill: parent
        radius: 9
        color: seg.pal.field
        border.color: seg.pal.fieldBorder
    }

    Row {
        id: row
        x: 3
        y: 3
        spacing: 2
        Repeater {
            model: seg.model
            Item {
                id: cell
                required property var modelData
                readonly property bool active: seg.value === modelData.value
                width: label.implicitWidth + seg.itemPadding * 2
                height: seg.height - 6
                Rectangle {
                    anchors.fill: parent
                    radius: 7
                    color: cell.active ? seg.pal.primary : cellArea.containsMouse ? seg.pal.hover : "transparent"
                    Behavior on color { ColorAnimation { duration: Theme.fast } }
                }
                Text {
                    id: label
                    anchors.centerIn: parent
                    text: cell.modelData.text
                    color: cell.active ? seg.pal.primaryText : seg.pal.text
                    font.pixelSize: 12
                    font.weight: cell.active ? Font.DemiBold : Font.Medium
                }
                MouseArea {
                    id: cellArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: seg.activated(cell.modelData.value)
                }
            }
        }
    }
}
