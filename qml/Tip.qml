import QtQuick
import FlashPrint

// Small tooltip shown above its parent after a short hover delay.
Item {
    id: tip
    property string text
    property string shortcut
    property string hint
    property bool shown: false
    property bool below: false

    anchors.horizontalCenter: parent.horizontalCenter
    y: below ? parent.height + 8 : -height - 8
    width: body.width
    height: body.height
    z: 100
    opacity: shown ? 1 : 0
    visible: opacity > 0.01
    Behavior on opacity { NumberAnimation { duration: Theme.fast } }

    Rectangle {
        id: body
        width: col.implicitWidth + 18
        height: col.implicitHeight + 12
        radius: 8
        color: Theme.darkPalette.tipBg
        border.color: Qt.rgba(1, 1, 1, 0.08)

        Column {
            id: col
            anchors.centerIn: parent
            spacing: 2
            Row {
                spacing: 8
                Text {
                    text: tip.text
                    color: "#F2F2F3"
                    font.pixelSize: 12
                    font.weight: Font.Medium
                    anchors.verticalCenter: parent.verticalCenter
                }
                Rectangle {
                    visible: tip.shortcut !== ""
                    width: key.implicitWidth + 8
                    height: 16
                    radius: 4
                    color: Qt.rgba(1, 1, 1, 0.1)
                    anchors.verticalCenter: parent.verticalCenter
                    Text {
                        id: key
                        anchors.centerIn: parent
                        text: tip.shortcut
                        color: "#B4B4BB"
                        font.pixelSize: 10
                        font.weight: Font.DemiBold
                    }
                }
            }
            Text {
                visible: tip.hint !== ""
                text: tip.hint
                color: "#8E8E96"
                font.pixelSize: 11
            }
        }
    }
}
