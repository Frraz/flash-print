import QtQuick
import FlashPrint

// One per screen: frozen screenshot canvas + floating toolbars + inline text editor.
Item {
    id: root
    width: 1600
    height: 900

    // Set by Application while a scrolling capture runs on this screen.
    property rect scrollRegion: Qt.rect(0, 0, 0, 0)
    readonly property bool scrollMode: scrollRegion.width > 0 && ScrollSession.phase !== ScrollSession.Idle
    onScrollModeChanged: scrollMode ? scrollView.forceActiveFocus() : editor.forceActiveFocus()

    Editor {
        id: editor
        objectName: "editor"
        anchors.fill: parent
        focus: true
        visible: !root.scrollMode

        onTextEditStarted: (text) => {
            textInput.text = text
            textInput.visible = true
            textInput.cursorPosition = textInput.length
            textInput.forceActiveFocus()
        }
        onTextEditEnded: {
            textInput.visible = false
            editor.forceActiveFocus()
        }
        onScreenRevisionChanged: themeTimer.restart()
        onSelectionChanged: themeTimer.restart()
    }

    // --- Automatic light/dark toolbar --------------------------------------
    // Light bar over dark content, dark bar over light content, with a
    // little hysteresis so it doesn't flicker while the selection moves.
    function updateTheme() {
        const pref = AppSettings.toolbarTheme
        if (pref === AppSettings.LightTheme) { Theme.dark = false; return }
        if (pref === AppSettings.DarkTheme) { Theme.dark = true; return }
        const lum = editor.luminanceAt(Qt.rect(toolbar.x, toolbar.y, toolbar.width, toolbar.height))
        if (lum < 0.30) Theme.dark = false
        else if (lum > 0.40) Theme.dark = true
    }
    Timer {
        id: themeTimer
        interval: 40
        onTriggered: root.updateTheme()
    }
    Connections {
        target: AppSettings
        function onChanged() { themeTimer.restart() }
    }

    // The canvas renders the styled text live; this editor is invisible ink
    // that only contributes the caret and selection highlight.
    TextEdit {
        id: textInput
        visible: false
        x: editor.textOrigin.x
        y: editor.textOrigin.y
        font.family: editor.fontFamily
        font.pixelSize: Math.round(editor.fontSize)
        font.weight: (editor.optionsRevision, editor.option("bold")) ? Font.DemiBold : Font.Normal
        font.italic: (editor.optionsRevision, !!editor.option("italic"))
        color: "transparent"
        selectionColor: Qt.rgba(0.5, 0.6, 1.0, 0.35)
        selectedTextColor: "transparent"
        selectByMouse: true
        cursorDelegate: Rectangle {
            width: Math.max(2, editor.fontSize / 14)
            color: editor.color
            border.color: Qt.rgba(1, 1, 1, 0.8)
            border.width: 0.5
            SequentialAnimation on opacity {
                running: textInput.visible
                loops: Animation.Infinite
                NumberAnimation { to: 1; duration: 0 }
                PauseAnimation { duration: 520 }
                NumberAnimation { to: 0; duration: 120 }
                PauseAnimation { duration: 380 }
                NumberAnimation { to: 1; duration: 120 }
            }
        }
        onTextChanged: if (visible) editor.updateEditingText(text)
        Keys.onPressed: (event) => {
            if (event.key === Qt.Key_Escape) {
                editor.finishTextEdit()
                event.accepted = true
            } else if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
                       && !(event.modifiers & Qt.ShiftModifier)) {
                editor.finishTextEdit()
                event.accepted = true
            }
        }
    }

    Toolbar {
        id: toolbar
        objectName: "toolbar"
        editor: editor

        readonly property rect sel: editor.selectionRect
        readonly property real gap: 12
        readonly property bool fitsBelow: sel.y + sel.height + gap + height <= root.height - 8
        readonly property bool fitsAbove: sel.y - gap - height >= 8
        flipped: !fitsBelow && fitsAbove

        x: Math.max(8, Math.min(root.width - width - 8, sel.x + sel.width / 2 - width / 2))
        y: fitsBelow ? sel.y + sel.height + gap
           : fitsAbove ? sel.y - gap - height
           : Math.max(8, sel.y + sel.height - height - gap)
        onXChanged: themeTimer.restart()
        onYChanged: themeTimer.restart()
        onHeightChanged: themeTimer.restart()

        readonly property bool shown: editor.hasSelection && !editor.interacting && !root.scrollMode
        opacity: shown ? 1 : 0
        visible: opacity > 0.01
        transform: Translate { y: toolbar.shown ? 0 : (toolbar.flipped ? -6 : 6); Behavior on y { NumberAnimation { duration: Theme.normal; easing.type: Easing.OutCubic } } }
        Behavior on opacity { NumberAnimation { duration: Theme.normal; easing.type: Easing.OutCubic } }
    }

    ScrollCaptureView {
        id: scrollView
        anchors.fill: parent
        visible: root.scrollMode
        region: root.scrollRegion
    }

    // First-moment hint, before anything is selected.
    Rectangle {
        id: hint
        readonly property bool shown: !editor.hasSelection && !editor.interacting && !root.scrollMode
        readonly property var pal: Theme.darkPalette
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 40
        width: hintRow.implicitWidth + 28
        height: 38
        radius: 19
        color: pal.surface
        border.color: pal.surfaceBorder
        opacity: shown ? 1 : 0
        visible: opacity > 0.01
        Behavior on opacity { NumberAnimation { duration: Theme.normal } }

        Row {
            id: hintRow
            anchors.centerIn: parent
            spacing: 18
            HintItem { keyLabel: qsTr("Drag"); action: qsTr("select an area") }
            HintItem { keyLabel: qsTr("Click"); action: qsTr("pick a window"); visible: editor.hasWindows }
            HintItem { keyLabel: "Shift"; action: qsTr("keep it square") }
            HintItem { keyLabel: "Ctrl A"; action: qsTr("whole screen") }
            HintItem { keyLabel: "Esc"; action: qsTr("cancel") }
        }
    }

    component HintItem: Row {
        id: hintItem
        property string keyLabel
        property string action
        spacing: 6
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: keyText.implicitWidth + 10
            height: 20
            radius: 5
            color: Qt.rgba(1, 1, 1, 0.1)
            border.color: Qt.rgba(1, 1, 1, 0.08)
            Text {
                id: keyText
                anchors.centerIn: parent
                text: hintItem.keyLabel
                color: "#F2F2F3"
                font.pixelSize: 11
                font.weight: Font.DemiBold
            }
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: hintItem.action
            color: "#9A9AA1"
            font.pixelSize: 12
        }
    }
}
