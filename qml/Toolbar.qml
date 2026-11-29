import QtQuick
import QtQuick.Dialogs
import FlashPrint
import "Icons.js" as Icons

// Main bar (region shape · tools · history · actions) plus a contextual
// bar that only appears while a drawing tool or an annotation is active.
Column {
    id: bar
    property Editor editor
    property bool flipped: false   // true when the bar sits above the selection
    property var pal: Theme.pal

    readonly property bool textContext: editor && (editor.tool === Editor.TextTool || editor.selectedType === Editor.TextTool)
    readonly property bool showStyle: editor && (editor.tool !== Editor.SelectTool || editor.selectedType >= 0)
    readonly property bool popupOpen: toolOptions.opened || valuePopover.opened || colorDialog.visible

    spacing: 8

    function openOptions(anchor) {
        valuePopover.close()
        toolOptions.openAt(anchor, bar.flipped)
    }
    function selectTool(t) { editor.tool = t }
    function openOptionsForDemo() { openOptions(mainPanel) }
    function toolButton(t, icon, tip, key, filled) {
        return { tool: t, icon: icon, tip: tip, key: key, filled: !!filled }
    }

    readonly property var tools: [
        toolButton(Editor.SelectTool, Icons.pointer, qsTr("Move & resize"), "V"),
        toolButton(Editor.ArrowTool, Icons.arrow, qsTr("Arrow"), "A"),
        toolButton(Editor.TextTool, Icons.text, qsTr("Text"), "T"),
        toolButton(Editor.RectTool, Icons.rect, qsTr("Rectangle"), "R"),
        toolButton(Editor.EllipseTool, Icons.ellipse, qsTr("Ellipse"), "E"),
        toolButton(Editor.PenTool, Icons.pen, qsTr("Pen"), "P"),
        toolButton(Editor.HighlighterTool, Icons.highlighter, qsTr("Highlighter"), "H"),
        toolButton(Editor.BlurTool, Icons.blur, qsTr("Pixelate"), "B", true),
        toolButton(Editor.CounterTool, Icons.counter, qsTr("Numbered step"), "N")
    ]

    // ---- contextual bar above the main bar when flipped -------------------
    Panel {
        x: (bar.width - width) / 2
        pal: bar.pal
        visible: bar.flipped && bar.showStyle
        StyleControls { }
    }

    // ---- main bar --------------------------------------------------------
    Panel {
        id: mainPanel
        x: (bar.width - width) / 2
        pal: bar.pal

        IconButton { pal: bar.pal; icon: Icons.selectRect; tip: qsTr("Rectangle region"); checked: bar.editor.selectionShape === Editor.RectShape; onClicked: bar.editor.selectionShape = Editor.RectShape }
        IconButton { pal: bar.pal; icon: Icons.selectEllipse; dashedIcon: true; tip: qsTr("Ellipse region"); checked: bar.editor.selectionShape === Editor.EllipseShape; onClicked: bar.editor.selectionShape = Editor.EllipseShape }
        IconButton { pal: bar.pal; icon: Icons.selectLasso; tip: qsTr("Freehand region"); checked: bar.editor.selectionShape === Editor.LassoShape; onClicked: bar.editor.selectionShape = Editor.LassoShape }
        IconButton { pal: bar.pal; icon: Icons.selectPolygon; tip: qsTr("Polygon region"); hint: qsTr("Click points, double-click to close"); checked: bar.editor.selectionShape === Editor.PolygonShape; onClicked: bar.editor.selectionShape = Editor.PolygonShape }

        Divider { pal: bar.pal }

        Repeater {
            model: bar.tools
            IconButton {
                id: toolBtn
                required property var modelData
                pal: bar.pal
                icon: modelData.icon
                filledIcon: modelData.filled
                tip: modelData.tip
                shortcut: modelData.key
                hint: modelData.tool !== Editor.SelectTool ? qsTr("Double-click for options") : ""
                checked: bar.editor.tool === modelData.tool
                onClicked: bar.selectTool(modelData.tool)
                onDoubleClicked: {
                    bar.selectTool(modelData.tool)
                    if (modelData.tool !== Editor.SelectTool)
                        bar.openOptions(toolBtn)
                }
            }
        }

        Divider { pal: bar.pal }

        IconButton { pal: bar.pal; icon: Icons.undo; tip: qsTr("Undo"); shortcut: "Ctrl Z"; enabled: bar.editor.canUndo; onClicked: bar.editor.undo() }
        IconButton { pal: bar.pal; icon: Icons.redo; tip: qsTr("Redo"); shortcut: "Ctrl Shift Z"; enabled: bar.editor.canRedo; onClicked: bar.editor.redo() }

        Divider { pal: bar.pal }

        IconButton { pal: bar.pal; icon: Icons.gear; tip: qsTr("Settings"); onClicked: bar.editor.requestSettings() }
        IconButton { pal: bar.pal; icon: Icons.close; tip: qsTr("Cancel"); shortcut: "Esc"; onClicked: bar.editor.requestClose() }
        Item { width: 4; height: 1 }
        PillButton { pal: bar.pal; icon: Icons.save; label: qsTr("Save"); tip: qsTr("Save as…"); shortcut: "Ctrl S"; onClicked: bar.editor.requestSave() }
        Item { width: 4; height: 1 }
        PillButton { pal: bar.pal; icon: Icons.copy; label: qsTr("Copy"); primary: true; tip: qsTr("Copy to clipboard"); shortcut: "Ctrl C"; onClicked: bar.editor.requestCopy() }
    }

    // ---- contextual bar below the main bar --------------------------------
    Panel {
        x: (bar.width - width) / 2
        pal: bar.pal
        visible: !bar.flipped && bar.showStyle
        StyleControls { }
    }

    ToolOptionsPopover { id: toolOptions; editor: bar.editor; pal: bar.pal }
    ValuePopover { id: valuePopover; editor: bar.editor; pal: bar.pal }

    ColorDialog {
        id: colorDialog
        title: qsTr("Pick a color")
        selectedColor: bar.editor ? bar.editor.color : "white"
        onAccepted: bar.editor.color = selectedColor
    }

    component StyleControls: Row {
        id: style
        spacing: 2

        Repeater {
            model: Theme.palette
            ColorSwatch {
                required property string modelData
                pal: bar.pal
                swatchColor: modelData
                selected: Qt.colorEqual(bar.editor.color, modelData)
                onClicked: bar.editor.color = modelData
            }
        }
        // Custom colour: shows the current colour when it isn't a palette one.
        Item {
            id: customSwatch
            readonly property bool isCustom: {
                for (let c of Theme.palette) if (Qt.colorEqual(bar.editor.color, c)) return false
                return true
            }
            width: 28
            height: Theme.buttonSize
            Rectangle {
                anchors.centerIn: parent
                width: 22
                height: 22
                radius: 11
                color: customSwatch.isCustom ? bar.editor.color : "transparent"
                border.width: customSwatch.isCustom ? 2 : 1.5
                border.color: customSwatch.isCustom ? bar.pal.text : bar.pal.textDim
                Icon {
                    visible: !customSwatch.isCustom
                    anchors.centerIn: parent
                    width: 14
                    height: 14
                    path: Icons.plus
                    color: bar.pal.textDim
                    stroke: 2
                }
            }
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: colorDialog.open()
            }
        }

        Divider { pal: bar.pal }

        // Stroke width / font size chip → slider popover
        Item {
            id: chip
            readonly property real value: bar.textContext ? bar.editor.fontSize : bar.editor.strokeWidth
            width: Math.max(58, chipRow.implicitWidth + 20)
            height: Theme.buttonSize
            z: chipArea.containsMouse ? 10 : 0

            Rectangle {
                anchors.fill: parent
                radius: Theme.buttonRadius
                color: valuePopover.opened ? bar.pal.activeFill : chipArea.containsMouse ? bar.pal.hover : bar.pal.field
                border.color: bar.pal.fieldBorder
                Behavior on color { ColorAnimation { duration: Theme.fast } }
            }
            Row {
                id: chipRow
                anchors.centerIn: parent
                spacing: 6
                Rectangle { // little stroke glyph
                    visible: !bar.textContext
                    anchors.verticalCenter: parent.verticalCenter
                    width: 12
                    height: Math.max(2, Math.min(10, chip.value / 2))
                    radius: height / 2
                    color: bar.pal.text
                }
                Text {
                    visible: bar.textContext
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Aa"
                    color: bar.pal.textDim
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: Math.round(chip.value) + (bar.textContext ? "" : " px")
                    color: bar.pal.text
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    font.features: { "tnum": 1 }
                }
                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 12
                    height: 12
                    path: Icons.chevronDown
                    color: bar.pal.textDim
                    stroke: 2
                }
            }
            MouseArea {
                id: chipArea
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    toolOptions.close()
                    valuePopover.fontMode = bar.textContext
                    valuePopover.parent = chip
                    valuePopover.above = bar.flipped
                    valuePopover.open()
                }
                onWheel: (wheel) => {
                    const step = wheel.angleDelta.y > 0 ? 1 : -1
                    if (bar.textContext) bar.editor.fontSize = bar.editor.fontSize + step
                    else bar.editor.strokeWidth = bar.editor.strokeWidth + step
                }
            }
        }

        IconButton {
            id: moreBtn
            pal: bar.pal
            icon: Icons.more
            stroke: 3
            tip: qsTr("More options")
            hint: qsTr("Or double-click a tool")
            checked: toolOptions.opened
            onClicked: toolOptions.opened ? toolOptions.close() : bar.openOptions(moreBtn)
        }
    }
}
