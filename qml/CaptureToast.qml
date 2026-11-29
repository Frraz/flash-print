import QtQuick
import FlashPrint
import "Icons.js" as Icons

// Brief confirmation after an instant (full screen / window) capture.
Item {
    id: toast
    property string message
    property string detail
    property int imageRevision: 0
    readonly property var pal: Theme.darkPalette

    width: 340
    height: 92

    Panel {
        id: panel
        anchors.fill: parent
        anchors.margins: 8
        pal: toast.pal
        scale: 0.96
        opacity: 0
        Component.onCompleted: appear.start()
        Connections {
            target: toast
            function onImageRevisionChanged() { appear.restart() }
        }
        ParallelAnimation {
            id: appear
            NumberAnimation { target: panel; property: "opacity"; from: 0; to: 1; duration: Theme.normal; easing.type: Easing.OutCubic }
            NumberAnimation { target: panel; property: "scale"; from: 0.96; to: 1; duration: Theme.normal; easing.type: Easing.OutCubic }
        }

        Row {
            x: 6
            y: 6
            spacing: 12
            Rectangle {
                width: 84
                height: 52
                radius: 8
                color: "#000000"
                clip: true
                Image {
                    anchors.fill: parent
                    source: "image://capture/" + toast.imageRevision
                    sourceSize: Qt.size(168, 104)
                    fillMode: Image.PreserveAspectCrop
                    cache: false
                    asynchronous: false
                }
                Rectangle {
                    anchors.fill: parent
                    radius: 8
                    color: "transparent"
                    border.color: Qt.rgba(1, 1, 1, 0.12)
                }
            }
            Column {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 3
                Row {
                    spacing: 6
                    Icon {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 16
                        height: 16
                        path: Icons.check
                        color: toast.pal.text
                        stroke: 2.2
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: toast.message
                        color: toast.pal.text
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }
                }
                Text {
                    visible: toast.detail !== ""
                    width: 200
                    elide: Text.ElideMiddle
                    text: toast.detail
                    color: toast.pal.textDim
                    font.pixelSize: 12
                }
            }
        }
    }
}
