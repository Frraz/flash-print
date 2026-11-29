import QtQuick
import FlashPrint
import QtQuick.Effects

// Floating panel with a double hairline (dark outside, light inside) so it
// separates from any background. Swallows clicks so they never reach the canvas.
Item {
    id: panel
    default property alias content: row.data
    property int padding: 5
    property var pal: Theme.pal
    signal rightClicked(real x, real y)

    implicitWidth: row.implicitWidth + padding * 2
    implicitHeight: row.implicitHeight + padding * 2

    // Shader shadow on the GPU; a plain soft edge with light (software) rendering.
    readonly property bool software: GraphicsInfo.api === GraphicsInfo.Software
    Rectangle {
        visible: panel.software
        anchors.fill: bg
        anchors.topMargin: 4
        anchors.bottomMargin: -6
        anchors.leftMargin: -1
        anchors.rightMargin: -1
        radius: bg.radius + 1
        color: Qt.rgba(0, 0, 0, panel.pal.shadowOpacity * 0.45)
    }
    RectangularShadow {
        visible: !panel.software
        anchors.fill: bg
        offset.y: 10
        blur: 32
        spread: -2
        radius: bg.radius
        color: Qt.rgba(0, 0, 0, panel.pal.shadowOpacity)
    }

    Rectangle {
        id: bg
        anchors.fill: parent
        radius: Theme.panelRadius
        color: panel.pal.surface
        border.color: panel.pal.outerBorder
        border.width: 1
        Behavior on color { ColorAnimation { duration: Theme.normal } }

        Rectangle { // inner hairline
            anchors.fill: parent
            anchors.margins: 1
            radius: parent.radius - 1
            color: "transparent"
            border.color: panel.pal.surfaceBorder
            border.width: 1
        }
        Rectangle { // top sheen
            x: 2; y: 2
            width: parent.width - 4
            height: parent.height / 2
            radius: parent.radius - 2
            gradient: Gradient {
                GradientStop { position: 0; color: panel.pal.highlight }
                GradientStop { position: 1; color: "transparent" }
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        hoverEnabled: true
        cursorShape: Qt.ArrowCursor
        onWheel: (wheel) => wheel.accepted = true
        onPressed: (mouse) => { if (mouse.button === Qt.RightButton) panel.rightClicked(mouse.x, mouse.y) }
    }

    Row {
        id: row
        x: panel.padding
        y: panel.padding
        spacing: 2
    }
}
