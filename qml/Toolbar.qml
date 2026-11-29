import QtQuick
import QtQuick.Controls.Basic as T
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
    readonly property bool popupOpen: toolOptions.opened || valuePopover.opened || colorDialog.visible || customizeMenu.opened

    spacing: 8

    function openOptions(anchor) {
        valuePopover.close()
        toolOptions.openAt(anchor, bar.flipped)
    }
    function selectTool(t) { editor.tool = t }
    function openOptionsForDemo() { openOptions(mainPanel) }
    readonly property var entries: ToolbarCatalog.entries(AppSettings.toolbarItems)

    function isChecked(item) {
        if (item.kind === "tool") return editor.tool === item.value
        if (item.kind === "shape") return editor.selectionShape === item.value
        return false
    }
    function isEnabled(item) {
        if (item.id === "undo") return editor.canUndo
        if (item.id === "redo") return editor.canRedo
        if (item.id === "scroll") return editor.selectionShape === Editor.RectShape
        return true
    }
    function trigger(item) {
        switch (item.kind) {
        case "tool": selectTool(item.value); return
        case "shape": editor.selectionShape = item.value; return
        }
        switch (item.id) {
        case "undo": editor.undo(); break
        case "redo": editor.redo(); break
        case "scroll": editor.requestScrollCapture(); break
        case "settings": editor.requestSettings(""); break
        case "cancel": editor.requestClose(); break
        case "save": editor.requestSave(); break
        case "copy": editor.requestCopy(); break
        }
    }

    // ---- contextual bar above the main bar when flipped -------------------
    Panel {
        x: (bar.width - width) / 2
        pal: bar.pal
        visible: bar.flipped && bar.showStyle
        StyleControls { }
    }

    // ---- main bar (buttons chosen in Settings → Toolbar) ---------------------
    Panel {
        id: mainPanel
        x: (bar.width - width) / 2
        pal: bar.pal
        onRightClicked: (px, py) => customizeMenu.popup(mainPanel, px, py)

        Repeater {
            model: bar.entries
            Loader {
                required property var modelData
                readonly property var entry: modelData
                sourceComponent: modelData.divider ? dividerComponent
                               : modelData.kind === "pill" ? pillComponent : buttonComponent
            }
        }
    }

    Component {
        id: dividerComponent
        Divider { pal: bar.pal }
    }
    Component {
        id: buttonComponent
        IconButton {
            id: btn
            readonly property var entry: parent ? parent.entry : ({})
            pal: bar.pal
            icon: entry.icon || ""
            filledIcon: !!entry.filled
            dashedIcon: !!entry.dashed
            tip: entry.label || ""
            shortcut: entry.shortcut || ""
            hint: entry.kind === "tool" && entry.value !== Editor.SelectTool ? qsTr("Double-click for options")
                  : (entry.hint || "")
            checked: bar.isChecked(entry)
            enabled: bar.isEnabled(entry)
            onClicked: bar.trigger(entry)
            onDoubleClicked: {
                if (entry.kind !== "tool") return
                bar.selectTool(entry.value)
                if (entry.value !== Editor.SelectTool)
                    bar.openOptions(btn)
            }
        }
    }
    Component {
        id: pillComponent
        Row {
            readonly property var entry: parent ? parent.entry : ({})
            Item { width: 4; height: 1 }
            PillButton {
                pal: bar.pal
                icon: parent.entry.icon
                label: parent.entry.label
                primary: !!parent.entry.primary
                tip: parent.entry.tip || ""
                shortcut: parent.entry.shortcut || ""
                onClicked: bar.trigger(parent.entry)
            }
        }
    }

    // Right-click on the toolbar
    T.Menu {
        id: customizeMenu
        width: 220
        padding: 5
        onClosed: if (bar.editor) bar.editor.forceActiveFocus()
        background: Panel { pal: bar.pal }
        delegate: T.MenuItem {
            id: menuItem
            implicitHeight: 34
            leftPadding: 10
            rightPadding: 10
            contentItem: Row {
                spacing: 9
                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 16; height: 16
                    path: Icons.sliders
                    color: bar.pal.text
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: menuItem.text
                    color: bar.pal.text
                    font.pixelSize: 13
                }
            }
            background: Rectangle {
                radius: Theme.buttonRadius - 2
                color: menuItem.highlighted ? bar.pal.hover : "transparent"
            }
        }
        T.Action {
            text: qsTr("Customize toolbar…")
            onTriggered: bar.editor.requestSettings("toolbar")
        }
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
