import QtQuick
import FlashPrint

Item {
    property var pal: Theme.pal
    width: 11
    height: Theme.buttonSize
    Rectangle {
        anchors.centerIn: parent
        width: 1
        height: 18
        color: parent.pal.divider
    }
}
