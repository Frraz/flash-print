import QtQuick
import FlashPrint

// A titled group of settings rows on a card.
Column {
    id: section
    property string title
    property string description
    property var pal: Theme.pal
    default property alias rows: card.data

    width: parent ? parent.width : 480
    spacing: 8

    Text {
        visible: section.title !== ""
        text: section.title
        color: section.pal.text
        font.pixelSize: 13
        font.weight: Font.DemiBold
        leftPadding: 2
    }
    Text {
        visible: section.description !== ""
        width: parent.width
        wrapMode: Text.WordWrap
        text: section.description
        color: section.pal.textDim
        font.pixelSize: 12
        lineHeight: 1.25
        leftPadding: 2
    }
    Rectangle {
        width: parent.width
        height: card.implicitHeight
        radius: 12
        color: section.pal.isDark ? Qt.rgba(1, 1, 1, 0.035) : "#FFFFFF"
        border.color: section.pal.fieldBorder
        Column {
            id: card
            width: parent.width
        }
    }
}
