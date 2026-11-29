import QtQuick
import QtQuick.Controls.Basic as T
import FlashPrint

// Extra options for the active tool (or the selected annotation).
// Opened by double-clicking a tool, or with the "More options" button.
T.Popup {
    id: pop
    property Editor editor
    property var pal: Theme.pal
    property bool above: false
    property real anchorX: 0   // horizontal centre, in parent coordinates

    readonly property int tool: editor ? editor.optionsTool : 0

    // Opens next to the whole toolbar (never over it), centred on `item`.
    function openAt(item, placeAbove) {
        anchorX = item.mapToItem(parent, item.width / 2, 0).x
        above = placeAbove
        open()
    }

    function specs(tool) {
        const shadow = { key: "shadow", label: qsTr("Shadow"), type: "switch" }
        switch (tool) {
        case Editor.ArrowTool: return [
            { key: "arrowHeads", label: qsTr("Heads"), type: "segment",
              options: [{ text: qsTr("End"), value: 0 }, { text: qsTr("Both"), value: 1 }, { text: qsTr("None"), value: 2 }] },
            { key: "arrowStyle", label: qsTr("Shape"), type: "segment",
              options: [{ text: qsTr("Tapered"), value: 0 }, { text: qsTr("Uniform"), value: 1 }] },
            shadow ]
        case Editor.TextTool: return [
            { key: "textStyle", label: qsTr("Style"), type: "segment",
              options: [{ text: qsTr("Outline"), value: 0 }, { text: qsTr("Label"), value: 1 }, { text: qsTr("Plain"), value: 2 }] },
            { key: "outline", label: qsTr("Outline width"), type: "slider", from: 0, to: 3, step: 0.1,
              format: (v) => Math.round(v * 100) + "%" },
            { key: "bold", label: qsTr("Bold"), type: "switch" },
            { key: "italic", label: qsTr("Italic"), type: "switch" },
            shadow ]
        case Editor.RectTool: return [
            { key: "fill", label: qsTr("Fill"), type: "segment",
              options: [{ text: qsTr("None"), value: 0 }, { text: qsTr("Tint"), value: 1 }, { text: qsTr("Solid"), value: 2 }] },
            { key: "cornerRadius", label: qsTr("Corner radius"), type: "slider", from: 0, to: 40, step: 1 },
            { key: "dashed", label: qsTr("Dashed"), type: "switch" },
            shadow ]
        case Editor.EllipseTool: return [
            { key: "fill", label: qsTr("Fill"), type: "segment",
              options: [{ text: qsTr("None"), value: 0 }, { text: qsTr("Tint"), value: 1 }, { text: qsTr("Solid"), value: 2 }] },
            { key: "dashed", label: qsTr("Dashed"), type: "switch" },
            shadow ]
        case Editor.PenTool: return [
            { key: "smooth", label: qsTr("Smooth lines"), type: "switch" },
            shadow ]
        case Editor.HighlighterTool: return [
            { key: "opacity", label: qsTr("Opacity"), type: "slider", from: 0.15, to: 0.85, step: 0.05,
              format: (v) => Math.round(v * 100) + "%" },
            { key: "flatCap", label: qsTr("Square tip"), type: "switch" } ]
        case Editor.BlurTool: return [
            { key: "blurMode", label: qsTr("Effect"), type: "segment",
              options: [{ text: qsTr("Pixelate"), value: 0 }, { text: qsTr("Blur"), value: 1 }] },
            { key: "intensity", label: qsTr("Strength"), type: "slider", from: 3, to: 40, step: 1 } ]
        case Editor.LineTool: return [
            { key: "dashed", label: qsTr("Dashed"), type: "switch" },
            shadow ]
        case Editor.CounterTool: return [
            { key: "counterOutline", label: qsTr("Outlined"), type: "switch" },
            shadow,
            { key: "", label: qsTr("Numbering"), type: "button", buttonText: qsTr("Restart at 1"),
              action: () => pop.editor.restartNumbering() } ]
        }
        return []
    }

    readonly property var toolName: [qsTr("Move"), qsTr("Arrow"), qsTr("Text"), qsTr("Rectangle"), qsTr("Ellipse"),
                                     qsTr("Pen"), qsTr("Highlighter"), qsTr("Pixelate"), qsTr("Numbered step"), qsTr("Line")]

    x: anchorX - width / 2
    y: above ? -height - 10 : (parent ? parent.height + 10 : 0)
    width: 330
    padding: 14
    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutsideParent
    onClosed: if (editor) editor.forceActiveFocus()

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.normal; easing.type: Easing.OutCubic }
        NumberAnimation { property: "scale"; from: 0.96; to: 1; duration: Theme.normal; easing.type: Easing.OutCubic }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; to: 0; duration: Theme.fast }
    }

    background: Panel { pal: pop.pal }

    contentItem: Column {
        spacing: 2
        Text {
            text: pop.toolName[pop.tool] || ""
            color: pop.pal.textDim
            font.pixelSize: 12
            font.weight: Font.DemiBold
            bottomPadding: 6
        }
        Text {
            visible: pop.specs(pop.tool).length === 0
            width: parent.width
            wrapMode: Text.WordWrap
            text: qsTr("Pick a drawing tool to see its options.")
            color: pop.pal.textDim
            font.pixelSize: 13
        }
        Repeater {
            model: pop.specs(pop.tool)
            OptionRow {
                editor: pop.editor
                pal: pop.pal
            }
        }
    }
}
