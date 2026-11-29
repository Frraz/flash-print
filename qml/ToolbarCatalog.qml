pragma Singleton
import QtQuick
import FlashPrint
import "Icons.js" as Icons

// Every button the capture toolbar can show, in the default order. Which ones
// are shown, and in what order, is AppSettings.toolbarItems (core/ToolbarLayout.h).
QtObject {
    id: catalog

    readonly property var groupNames: [qsTr("Region shapes"), qsTr("Drawing tools"), qsTr("History"),
                                       qsTr("Capture"), qsTr("Actions")]

    // kind: "shape" (value = Editor shape), "tool" (value = Editor tool),
    //       "action" (icon button), "pill" (labelled button).
    readonly property var items: [
        { id: "regionRect", group: 0, kind: "shape", value: Editor.RectShape, icon: Icons.selectRect,
          label: qsTr("Rectangle region") },
        { id: "regionEllipse", group: 0, kind: "shape", value: Editor.EllipseShape, icon: Icons.selectEllipse,
          dashed: true, label: qsTr("Ellipse region") },
        { id: "regionLasso", group: 0, kind: "shape", value: Editor.LassoShape, icon: Icons.selectLasso,
          label: qsTr("Freehand region") },
        { id: "regionPolygon", group: 0, kind: "shape", value: Editor.PolygonShape, icon: Icons.selectPolygon,
          label: qsTr("Polygon region"), hint: qsTr("Click points, double-click to close") },

        { id: "move", group: 1, kind: "tool", value: Editor.SelectTool, icon: Icons.pointer,
          label: qsTr("Move & resize"), shortcut: "V" },
        { id: "arrow", group: 1, kind: "tool", value: Editor.ArrowTool, icon: Icons.arrow,
          label: qsTr("Arrow"), shortcut: "A" },
        { id: "line", group: 1, kind: "tool", value: Editor.LineTool, icon: Icons.line,
          label: qsTr("Line"), shortcut: "L" },
        { id: "pen", group: 1, kind: "tool", value: Editor.PenTool, icon: Icons.pen,
          label: qsTr("Pen"), shortcut: "P" },
        { id: "text", group: 1, kind: "tool", value: Editor.TextTool, icon: Icons.text,
          label: qsTr("Text"), shortcut: "T" },
        { id: "rect", group: 1, kind: "tool", value: Editor.RectTool, icon: Icons.rect,
          label: qsTr("Rectangle"), shortcut: "R" },
        { id: "ellipse", group: 1, kind: "tool", value: Editor.EllipseTool, icon: Icons.ellipse,
          label: qsTr("Ellipse"), shortcut: "E" },
        { id: "highlighter", group: 1, kind: "tool", value: Editor.HighlighterTool, icon: Icons.highlighter,
          label: qsTr("Highlighter"), shortcut: "H" },
        { id: "pixelate", group: 1, kind: "tool", value: Editor.BlurTool, icon: Icons.blur, filled: true,
          label: qsTr("Pixelate"), shortcut: "B" },
        { id: "counter", group: 1, kind: "tool", value: Editor.CounterTool, icon: Icons.counter,
          label: qsTr("Numbered step"), shortcut: "N" },

        { id: "undo", group: 2, kind: "action", icon: Icons.undo, label: qsTr("Undo"), shortcut: "Ctrl Z" },
        { id: "redo", group: 2, kind: "action", icon: Icons.redo, label: qsTr("Redo"), shortcut: "Ctrl Shift Z" },

        { id: "scroll", group: 3, kind: "action", icon: Icons.scroll, label: qsTr("Scrolling capture"),
          shortcut: "S", hint: qsTr("Scroll the page to capture more than fits on screen") },

        { id: "settings", group: 4, kind: "action", icon: Icons.gear, label: qsTr("Settings") },
        { id: "cancel", group: 4, kind: "action", icon: Icons.close, label: qsTr("Cancel"), shortcut: "Esc" },
        { id: "save", group: 4, kind: "pill", icon: Icons.save, label: qsTr("Save"), tip: qsTr("Save as…"),
          shortcut: "Ctrl S" },
        { id: "copy", group: 4, kind: "pill", icon: Icons.copy, label: qsTr("Copy"), primary: true,
          tip: qsTr("Copy to clipboard"), shortcut: "Ctrl C" }
    ]

    function itemsInGroup(group) {
        return items.filter((it) => it.group === group)
    }

    function byId(id) {
        for (const it of items)
            if (it.id === id) return it
        return null
    }

    // Shown items in the user's order, with { divider: true } markers where
    // the group changes.
    function entries(shown) {
        const out = []
        let lastGroup = -1
        for (const id of shown) {
            const it = byId(id)
            if (!it)
                continue
            if (lastGroup >= 0 && it.group !== lastGroup)
                out.push({ divider: true, id: "divider" + out.length })
            out.push(it)
            lastGroup = it.group
        }
        return out
    }
}
