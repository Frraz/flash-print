import QtQuick
import FlashPrint

// One row of the tool-options popover, driven by a descriptor:
//   { key, label, type: "segment" | "switch" | "slider" | "button", ... }
Item {
    id: row
    required property var modelData
    readonly property var spec: modelData
    property Editor editor
    property var pal: Theme.pal

    // Re-read whenever any option changes.
    readonly property var current: editor ? (editor.optionsRevision, editor.option(spec.key || "")) : undefined

    width: parent ? parent.width : 280
    height: 36

    Text {
        anchors.verticalCenter: parent.verticalCenter
        text: row.spec.label
        color: row.pal.text
        font.pixelSize: 13
    }

    Loader {
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        sourceComponent: row.spec.type === "segment" ? segmentC
                       : row.spec.type === "switch" ? switchC
                       : row.spec.type === "slider" ? sliderC : buttonC
    }

    Component {
        id: segmentC
        Segmented {
            pal: row.pal
            model: row.spec.options
            value: row.current
            itemPadding: 10
            onActivated: (v) => row.editor.setOption(row.spec.key, v)
        }
    }
    Component {
        id: switchC
        Toggle {
            pal: row.pal
            checked: !!row.current
            onToggled: (c) => row.editor.setOption(row.spec.key, c)
        }
    }
    Component {
        id: sliderC
        Row {
            spacing: 8
            FpSlider {
                anchors.verticalCenter: parent.verticalCenter
                pal: row.pal
                width: 130
                from: row.spec.from
                to: row.spec.to
                stepSize: row.spec.step || 1
                value: Number(row.current)
                onMoved: row.editor.setOption(row.spec.key, value)
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: 38
                horizontalAlignment: Text.AlignRight
                text: row.spec.format ? row.spec.format(Number(row.current)) : Math.round(Number(row.current))
                color: row.pal.textDim
                font.pixelSize: 12
                font.features: { "tnum": 1 }
            }
        }
    }
    Component {
        id: buttonC
        PillButton {
            pal: row.pal
            label: row.spec.buttonText
            icon: ""
            height: 28
            onClicked: row.spec.action()
        }
    }
}
