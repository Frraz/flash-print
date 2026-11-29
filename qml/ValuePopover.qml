import QtQuick
import QtQuick.Controls.Basic as T
import FlashPrint

// Slider + presets + live preview for stroke width or font size.
T.Popup {
    id: pop
    property Editor editor
    property var pal: Theme.pal
    property bool above: false
    property bool fontMode: false

    readonly property real value: editor ? (fontMode ? editor.fontSize : editor.strokeWidth) : 0
    function setValue(v) {
        if (fontMode) editor.fontSize = v
        else editor.strokeWidth = v
    }

    x: parent ? (parent.width - width) / 2 : 0
    y: above ? -height - 10 : (parent ? parent.height + 10 : 0)
    width: 280
    padding: 14
    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutsideParent
    onClosed: if (editor) editor.forceActiveFocus()

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.normal; easing.type: Easing.OutCubic }
        NumberAnimation { property: "scale"; from: 0.96; to: 1; duration: Theme.normal; easing.type: Easing.OutCubic }
    }
    exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: Theme.fast } }

    background: Panel { pal: pop.pal }

    contentItem: Column {
        spacing: 12

        // Live preview
        Rectangle {
            width: parent.width
            height: 64
            radius: 10
            color: pop.pal.field
            border.color: pop.pal.fieldBorder
            clip: true
            Rectangle {
                visible: !pop.fontMode
                anchors.centerIn: parent
                width: parent.width - 48
                height: Math.min(pop.value, 48)
                radius: height / 2
                color: pop.editor ? pop.editor.color : "white"
            }
            Text {
                visible: pop.fontMode
                anchors.centerIn: parent
                text: "Aa"
                color: pop.editor ? pop.editor.color : "white"
                font.family: pop.editor ? pop.editor.fontFamily : ""
                font.pixelSize: Math.min(pop.value, 56)
                font.weight: Font.DemiBold
                style: Text.Outline
                styleColor: pop.pal.isDark ? "#00000066" : "#FFFFFF"
            }
        }

        Row {
            width: parent.width
            spacing: 10
            FpSlider {
                id: slider
                pal: pop.pal
                width: parent.width - valueLabel.width - 10
                anchors.verticalCenter: parent.verticalCenter
                from: pop.fontMode ? 8 : 1
                to: pop.fontMode ? 200 : 40
                stepSize: 1
                value: pop.value
                onMoved: pop.setValue(value)
            }
            Text {
                id: valueLabel
                width: 52
                anchors.verticalCenter: parent.verticalCenter
                horizontalAlignment: Text.AlignRight
                text: Math.round(pop.value) + (pop.fontMode ? "" : " px")
                color: pop.pal.text
                font.pixelSize: 13
                font.weight: Font.DemiBold
                font.features: { "tnum": 1 }
            }
        }

        Row {
            spacing: 4
            Repeater {
                model: pop.fontMode ? Theme.fontPresets : Theme.strokePresets
                Item {
                    id: preset
                    required property int modelData
                    readonly property bool active: Math.abs(pop.value - modelData) < 0.5
                    width: 38
                    height: 30
                    Rectangle {
                        anchors.fill: parent
                        radius: 8
                        color: preset.active ? pop.pal.primary : presetArea.containsMouse ? pop.pal.hover : pop.pal.field
                        Behavior on color { ColorAnimation { duration: Theme.fast } }
                    }
                    Text {
                        anchors.centerIn: parent
                        text: preset.modelData
                        color: preset.active ? pop.pal.primaryText : pop.pal.text
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }
                    MouseArea {
                        id: presetArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: pop.setValue(preset.modelData)
                    }
                }
            }
        }
    }
}
