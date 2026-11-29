import QtQuick
import QtQuick.Controls.Basic as T
import FlashPrint

T.Slider {
    id: slider
    property var pal: Theme.pal

    implicitWidth: 200
    implicitHeight: 24

    background: Rectangle {
        x: slider.leftPadding
        y: slider.topPadding + slider.availableHeight / 2 - height / 2
        width: slider.availableWidth
        height: 4
        radius: 2
        color: slider.pal.field
        border.color: slider.pal.fieldBorder
        Rectangle {
            width: slider.visualPosition * parent.width
            height: parent.height
            radius: 2
            color: slider.pal.primary
        }
    }

    handle: Rectangle {
        x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
        y: slider.topPadding + slider.availableHeight / 2 - height / 2
        width: 16
        height: 16
        radius: 8
        color: slider.pal.isDark ? "#FFFFFF" : "#FFFFFF"
        border.color: slider.pal.isDark ? Qt.rgba(0, 0, 0, 0.4) : Qt.rgba(0, 0, 0, 0.25)
        border.width: 1
        scale: slider.pressed ? 1.12 : 1
        Behavior on scale { NumberAnimation { duration: 90 } }
    }
}
