import QtQuick
import QtQuick.Controls.Basic as T
import QtQuick.Dialogs
import QtQuick.Shapes
import QtQml.Models
import FlashPrint
import "Icons.js" as Icons

Window {
    id: win
    width: 780
    height: 560
    minimumWidth: 680
    minimumHeight: 460
    title: qsTr("Flash Print Settings")

    // Follows the system light/dark preference.
    readonly property bool dark: Qt.styleHints.colorScheme !== Qt.ColorScheme.Light
    readonly property var pal: dark ? Theme.darkPalette : Theme.lightPalette
    property int page: 0
    color: pal.windowBg

    readonly property string pageKey: pages[page].key
    // Accepts an index or a page key ("toolbar", "about"…).
    function showPage(p) {
        if (typeof p === "number") { page = p; return }
        for (let i = 0; i < pages.length; ++i)
            if (pages[i].key === p) page = i
    }

    readonly property var pages: [
        { key: "general", title: qsTr("General"), icon: Icons.sliders },
        { key: "toolbar", title: qsTr("Toolbar"), icon: Icons.toolbar },
        { key: "shortcuts", title: qsTr("Shortcuts"), icon: Icons.keyboard },
        { key: "capture", title: qsTr("Capture"), icon: Icons.camera },
        { key: "about", title: qsTr("About"), icon: Icons.info }
    ]

    // ---- Sidebar ---------------------------------------------------------
    Rectangle {
        id: sidebar
        width: 212
        height: parent.height
        color: win.pal.sidebarBg

        Row {
            x: 20
            y: 22
            spacing: 10
            Logo { size: 30 }
            Column {
                anchors.verticalCenter: parent.verticalCenter
                Text { text: "Flash Print"; color: win.pal.text; font.pixelSize: 15; font.weight: Font.DemiBold }
                Text { text: qsTr("Version %1").arg(AppSettings.version); color: win.pal.textDim; font.pixelSize: 11 }
            }
        }

        Column {
            x: 10
            y: 84
            width: parent.width - 20
            spacing: 2
            Repeater {
                model: win.pages
                Rectangle {
                    id: navItem
                    required property var modelData
                    required property int index
                    readonly property bool active: win.page === index
                    width: parent.width
                    height: 36
                    radius: 9
                    color: active ? win.pal.activeFill : navArea.containsMouse ? win.pal.hover : "transparent"
                    Behavior on color { ColorAnimation { duration: Theme.fast } }
                    Row {
                        x: 12
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 10
                        Icon {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 17
                            height: 17
                            path: navItem.modelData.icon
                            color: navItem.active ? win.pal.text : win.pal.textDim
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: navItem.modelData.title
                            color: win.pal.text
                            font.pixelSize: 13
                            font.weight: navItem.active ? Font.DemiBold : Font.Normal
                        }
                    }
                    MouseArea {
                        id: navArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: win.page = navItem.index
                    }
                }
            }
        }
    }

    // ---- Content ---------------------------------------------------------
    Flickable {
        id: flick
        anchors.left: sidebar.right
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        contentHeight: content.height + 56
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        T.ScrollBar.vertical: T.ScrollBar { }

        Column {
            id: content
            x: 32
            y: 28
            width: flick.width - 64
            spacing: 22

            Text {
                text: win.pages[win.page].title
                color: win.pal.text
                font.pixelSize: 22
                font.weight: Font.DemiBold
            }

            // ---------------- General ----------------
            Column {
                visible: win.pageKey === "general"
                width: parent.width
                spacing: 22

                SettingsSection {
                    pal: win.pal
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("Language")
                        LanguagePicker { }
                    }
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("Start at login")
                        description: qsTr("Keeps Flash Print ready in the tray so captures open instantly.")
                        Toggle {
                            pal: win.pal
                            checked: AppSettings.startAtLogin
                            onToggled: (c) => AppSettings.startAtLogin = c
                        }
                    }
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("Light rendering")
                        description: AppSettings.softwareRendering !== AppSettings.softwareRenderingActive
                                     ? qsTr("Restart Flash Print to apply.")
                                     : qsTr("Draws with the processor instead of the graphics card. For older computers or graphics problems.")
                        last: true
                        Row {
                            spacing: 10
                            SmallButton {
                                anchors.verticalCenter: parent.verticalCenter
                                visible: AppSettings.softwareRendering !== AppSettings.softwareRenderingActive
                                text: qsTr("Restart now")
                                onClicked: AppSettings.restartApp()
                            }
                            Toggle {
                                anchors.verticalCenter: parent.verticalCenter
                                pal: win.pal
                                checked: AppSettings.softwareRendering
                                onToggled: (c) => AppSettings.softwareRendering = c
                            }
                        }
                    }
                }

            }

            // ---------------- Toolbar ----------------
            Column {
                visible: win.pageKey === "toolbar"
                width: parent.width
                spacing: 22

                Text {
                    width: parent.width
                    wrapMode: Text.WordWrap
                    text: qsTr("Choose the buttons that appear after you select an area. Hidden tools keep their keyboard shortcuts.")
                    color: win.pal.textDim
                    font.pixelSize: 13
                    lineHeight: 1.25
                }

                ToolbarPreview { }

                Text {
                    width: parent.width
                    wrapMode: Text.WordWrap
                    text: qsTr("Drag the buttons in the preview to change their order. Restore default brings back the original buttons and order.")
                    color: win.pal.textDim
                    font.pixelSize: 12
                    topPadding: -12
                }

                Row {
                    spacing: 8
                    SmallButton {
                        text: qsTr("Restore default")
                        enabled: AppSettings.toolbarItems.join() !== AppSettings.defaultToolbarItems.join()
                        onClicked: AppSettings.resetToolbar()
                    }
                    SmallButton {
                        text: qsTr("Show all")
                        enabled: AppSettings.toolbarItems.length < ToolbarCatalog.items.length
                        onClicked: AppSettings.showAllToolbarItems()
                    }
                }

                Repeater {
                    model: ToolbarCatalog.groupNames.length
                    SettingsSection {
                        id: groupSection
                        required property int index
                        readonly property var groupItems: ToolbarCatalog.itemsInGroup(index)
                        pal: win.pal
                        title: ToolbarCatalog.groupNames[index]
                        description: index === 0 ? qsTr("Without these buttons, areas are always rectangles.") : ""
                        Repeater {
                            model: groupSection.groupItems
                            ToolbarItemRow {
                                required property var modelData
                                required property int index
                                item: modelData
                                last: index === groupSection.groupItems.length - 1
                            }
                        }
                    }
                }

                SettingsSection {
                    pal: win.pal
                    title: qsTr("Appearance")
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("Toolbar colors")
                        description: qsTr("Automatic picks light or dark from what's behind the toolbar.")
                        last: true
                        Segmented {
                            pal: win.pal
                            value: AppSettings.toolbarTheme
                            model: [{ text: qsTr("Automatic"), value: 0 }, { text: qsTr("Light"), value: 1 }, { text: qsTr("Dark"), value: 2 }]
                            onActivated: (v) => AppSettings.toolbarTheme = v
                        }
                    }
                }
            }

            // ---------------- Shortcuts ----------------
            Column {
                visible: win.pageKey === "shortcuts"
                width: parent.width
                spacing: 22

                SettingsSection {
                    pal: win.pal
                    visible: AppSettings.globalShortcutsSupported
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("Use global shortcuts")
                        description: AppSettings.isGnome
                                     ? qsTr("Registers the keys below with GNOME and frees them from the built-in screenshot tool. Turning this off gives them back.")
                                     : qsTr("Listens for the keys below anywhere in the system while Flash Print is running.")
                        last: true
                        Toggle {
                            pal: win.pal
                            checked: AppSettings.shortcutsEnabled
                            onToggled: (c) => AppSettings.shortcutsEnabled = c
                        }
                    }
                }

                SettingsSection {
                    pal: win.pal
                    title: qsTr("Capture modes")
                    opacity: !AppSettings.globalShortcutsSupported || AppSettings.shortcutsEnabled ? 1 : 0.5
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("Select an area")
                        description: qsTr("Freeze the screen, select, annotate.")
                        ShortcutRecorder { pal: win.pal; value: AppSettings.shortcutArea; onEdited: (v) => AppSettings.shortcutArea = v }
                    }
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("Full screen")
                        description: qsTr("Captures everything at once, no editing.")
                        ShortcutRecorder { pal: win.pal; value: AppSettings.shortcutFull; onEdited: (v) => AppSettings.shortcutFull = v }
                    }
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("A window")
                        description: AppSettings.isWayland ? qsTr("Opens the system picker to choose a window.") : qsTr("Click the window you want.")
                        last: true
                        ShortcutRecorder { pal: win.pal; value: AppSettings.shortcutWindow; onEdited: (v) => AppSettings.shortcutWindow = v }
                    }
                }

                SettingsSection {
                    pal: win.pal
                    visible: !AppSettings.globalShortcutsSupported
                    title: qsTr("Set them up in your desktop")
                    description: qsTr("Your desktop doesn't let apps register keys directly. Add a custom shortcut in your system settings with one of these commands:")
                    Repeater {
                        model: [{ label: qsTr("Select an area"), mode: "area" }, { label: qsTr("Full screen"), mode: "full" }, { label: qsTr("A window"), mode: "window" }]
                        SettingsRow {
                            required property var modelData
                            required property int index
                            pal: win.pal
                            label: modelData.label
                            description: AppSettings.captureCommand(modelData.mode)
                            last: index === 2
                            PillButton {
                                pal: win.pal
                                icon: Icons.copy
                                label: qsTr("Copy")
                                onClicked: AppSettings.copyText(AppSettings.captureCommand(parent.parent.modelData.mode))
                            }
                        }
                    }
                }

                SettingsSection {
                    pal: win.pal
                    title: qsTr("Inside the editor")
                    SettingsRow { pal: win.pal; label: qsTr("Copy and close"); KeyCaps { keys: "Ctrl+C" } }
                    SettingsRow { pal: win.pal; label: qsTr("Save as…"); KeyCaps { keys: "Ctrl+S" } }
                    SettingsRow { pal: win.pal; label: qsTr("Undo / redo"); KeyCaps { keys: "Ctrl+Z" } }
                    SettingsRow { pal: win.pal; label: qsTr("Select the whole screen"); KeyCaps { keys: "Ctrl+A" } }
                    SettingsRow { pal: win.pal; label: qsTr("Tool options"); last: true
                        Text { text: qsTr("Double-click a tool"); color: win.pal.textDim; font.pixelSize: 12 } }
                }
            }

            // ---------------- Capture ----------------
            Column {
                visible: win.pageKey === "capture"
                width: parent.width
                spacing: 22

                SettingsSection {
                    pal: win.pal
                    title: qsTr("Full screen and window captures")
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("After capturing")
                        last: true
                        Segmented {
                            pal: win.pal
                            value: AppSettings.instantAction
                            model: [{ text: qsTr("Copy"), value: 0 }, { text: qsTr("Save"), value: 1 }, { text: qsTr("Both"), value: 2 }]
                            onActivated: (v) => AppSettings.instantAction = v
                        }
                    }
                }

                SettingsSection {
                    pal: win.pal
                    title: qsTr("Saving")
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("Folder")
                        description: AppSettings.saveFolder
                        PillButton {
                            pal: win.pal
                            icon: Icons.folder
                            label: qsTr("Choose…")
                            onClicked: folderDialog.open()
                        }
                    }
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("File name")
                        description: qsTr("Preview: %1").arg(AppSettings.previewFileName(nameField.text))
                        TextFieldStyled {
                            id: nameField
                            width: 240
                            text: AppSettings.fileNamePattern
                            onEditingFinished: AppSettings.fileNamePattern = text
                        }
                    }
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("Format")
                        last: AppSettings.imageFormat !== "jpg"
                        Segmented {
                            pal: win.pal
                            value: AppSettings.imageFormat
                            model: [{ text: "PNG", value: "png" }, { text: "JPG", value: "jpg" }]
                            onActivated: (v) => AppSettings.imageFormat = v
                        }
                    }
                    SettingsRow {
                        pal: win.pal
                        visible: AppSettings.imageFormat === "jpg"
                        label: qsTr("JPG quality")
                        last: true
                        Row {
                            spacing: 10
                            FpSlider {
                                pal: win.pal
                                width: 160
                                from: 30; to: 100; stepSize: 1
                                value: AppSettings.jpgQuality
                                onMoved: AppSettings.jpgQuality = value
                            }
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: AppSettings.jpgQuality + "%"
                                color: win.pal.textDim
                                font.pixelSize: 12
                            }
                        }
                    }
                }

                SettingsSection {
                    pal: win.pal
                    title: qsTr("Editor")
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("Magnifier")
                        description: qsTr("Zoomed view with pixel coordinates while selecting.")
                        Toggle { pal: win.pal; checked: AppSettings.showMagnifier; onToggled: (c) => AppSettings.showMagnifier = c }
                    }
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("Remember the last tool")
                        description: qsTr("Start with the tool you used last time instead of Move.")
                        last: true
                        Toggle { pal: win.pal; checked: AppSettings.rememberLastTool; onToggled: (c) => AppSettings.rememberLastTool = c }
                    }
                }
            }

            // ---------------- About ----------------
            Column {
                visible: win.pageKey === "about"
                width: parent.width
                spacing: 18

                Row {
                    spacing: 18
                    Logo { size: 72 }
                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 4
                        Text { text: "Flash Print"; color: win.pal.text; font.pixelSize: 24; font.weight: Font.Bold }
                        Text { text: qsTr("Version %1").arg(AppSettings.version); color: win.pal.textDim; font.pixelSize: 13 }
                    }
                }
                Text {
                    width: parent.width
                    wrapMode: Text.WordWrap
                    text: qsTr("Fast, beautiful screenshots with annotations you can keep editing. Free and open source under the MIT license.")
                    color: win.pal.text
                    font.pixelSize: 14
                    lineHeight: 1.3
                }
                Row {
                    spacing: 8
                    PillButton {
                        pal: win.pal
                        primary: true
                        icon: Icons.info
                        label: qsTr("Project page")
                        onClicked: AppSettings.openUrl("https://github.com/Frraz/flash-print")
                    }
                    PillButton {
                        pal: win.pal
                        icon: Icons.text
                        label: qsTr("Report a problem")
                        onClicked: AppSettings.openUrl("https://github.com/Frraz/flash-print/issues")
                    }
                }
                Text {
                    text: qsTr("Translations are community-maintained. Spotted a mistake? Pull requests are welcome.")
                    width: parent.width
                    wrapMode: Text.WordWrap
                    color: win.pal.textDim
                    font.pixelSize: 12
                }

                Item { width: 1; height: 6 }

                SettingsSection {
                    pal: win.pal
                    title: qsTr("Remove Flash Print")
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("Reset settings")
                        description: qsTr("Restores every option to its default and gives the screenshot keys back to the system.")
                        PillButton {
                            pal: win.pal
                            icon: Icons.undo
                            label: qsTr("Reset")
                            onClicked: confirm.ask(false)
                        }
                    }
                    SettingsRow {
                        pal: win.pal
                        label: qsTr("Uninstall Flash Print")
                        description: AppSettings.installDescription
                        last: true
                        PillButton {
                            pal: win.pal
                            icon: Icons.close
                            label: qsTr("Uninstall…")
                            onClicked: confirm.ask(true)
                        }
                    }
                }
            }
        }
    }

    // ---- Confirmation for reset / uninstall -------------------------------
    T.Popup {
        id: confirm
        property bool uninstalling: false
        property bool deleteData: true
        property string error: ""
        function ask(uninstall) {
            uninstalling = uninstall
            deleteData = true
            error = ""
            open()
        }
        parent: T.Overlay.overlay
        anchors.centerIn: parent
        width: 420
        modal: true
        padding: 22
        closePolicy: T.Popup.CloseOnEscape
        T.Overlay.modal: Rectangle { color: Qt.rgba(0, 0, 0, 0.45) }
        background: Rectangle {
            radius: 16
            color: win.pal.isDark ? "#1F1F22" : "#FFFFFF"
            border.color: win.pal.fieldBorder
        }
        contentItem: Column {
            spacing: 14
            Text {
                text: confirm.uninstalling ? qsTr("Uninstall Flash Print?") : qsTr("Reset all settings?")
                color: win.pal.text
                font.pixelSize: 17
                font.weight: Font.DemiBold
            }
            Text {
                width: parent.width
                wrapMode: Text.WordWrap
                color: win.pal.textDim
                font.pixelSize: 13
                lineHeight: 1.25
                text: confirm.error !== "" ? confirm.error
                      : confirm.uninstalling
                        ? qsTr("Your screenshot shortcuts go back to the system and Flash Print stops starting at login. %1").arg(AppSettings.installDescription)
                        : qsTr("Every option goes back to its default and the screenshot keys go back to the system. Your screenshots are not touched.")
            }
            Row {
                visible: confirm.uninstalling && confirm.error === ""
                spacing: 10
                Toggle {
                    pal: win.pal
                    checked: confirm.deleteData
                    onToggled: (c) => confirm.deleteData = c
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Also delete my settings")
                    color: win.pal.text
                    font.pixelSize: 13
                }
            }
            Row {
                anchors.right: parent.right
                spacing: 8
                PillButton {
                    pal: win.pal
                    icon: ""
                    label: confirm.error !== "" ? qsTr("Close") : qsTr("Cancel")
                    onClicked: {
                        confirm.close()
                        if (confirm.error !== "") AppSettings.quitApp()
                    }
                }
                PillButton {
                    visible: confirm.error === ""
                    pal: win.pal
                    primary: true
                    icon: confirm.uninstalling ? Icons.close : Icons.undo
                    label: confirm.uninstalling ? qsTr("Uninstall") : qsTr("Reset")
                    onClicked: {
                        if (!confirm.uninstalling) {
                            AppSettings.resetSettings()
                            confirm.close()
                            return
                        }
                        const err = AppSettings.uninstall(confirm.deleteData)
                        if (err === "") {
                            confirm.close()
                            AppSettings.quitApp()
                        } else {
                            confirm.error = err
                        }
                    }
                }
            }
        }
    }

    FolderDialog {
        id: folderDialog
        title: qsTr("Choose where screenshots are saved")
        currentFolder: "file://" + AppSettings.saveFolder
        onAccepted: AppSettings.saveFolder = AppSettings.urlToLocalFile(selectedFolder)
    }

    // ---- Small inline components ----------------------------------------

    // Live miniature of the capture toolbar over a mock screenshot. Its
    // buttons can be dragged to change their order.
    component ToolbarPreview: Rectangle {
        id: preview
        readonly property var pal: Theme.darkPalette
        property bool dragging: false
        property int orderRevision: 0   // bumps when the order changes, for the dividers
        property int pressRevision: 0   // orderRevision when the drag started
        width: parent.width
        height: 104
        radius: 12
        clip: true
        border.color: win.pal.fieldBorder
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: "#2B3240" }
            GradientStop { position: 1; color: "#3A2F3F" }
        }

        function sync() {
            arrangeModel.clear()
            for (const id of AppSettings.toolbarItems)
                arrangeModel.append({ itemId: id })
            orderRevision++
        }
        function commit() {
            const ids = []
            for (let i = 0; i < visualModel.items.count; ++i)
                ids.push(visualModel.items.get(i).model.itemId)
            AppSettings.toolbarItems = ids
        }
        function groupAt(i) {
            if (i < 0 || i >= visualModel.items.count)
                return -1
            const e = ToolbarCatalog.byId(visualModel.items.get(i).model.itemId)
            return e ? e.group : -1
        }
        Component.onCompleted: sync()
        Connections {
            target: AppSettings
            function onToolbarChanged() { if (!preview.dragging) preview.sync() }
        }

        // Selection edge, as in the editor
        Rectangle {
            x: 24; y: -1
            width: parent.width - 48
            height: 30
            color: Qt.rgba(1, 1, 1, 0.06)
            border.color: Qt.rgba(1, 1, 1, 0.7)
        }

        ListModel { id: arrangeModel }
        DelegateModel {
            id: visualModel
            model: arrangeModel
            delegate: MouseArea {
                id: slot
                required property string itemId
                readonly property int visualIndex: DelegateModel.itemsIndex
                readonly property var entry: ToolbarCatalog.byId(itemId) || ({})
                readonly property bool divider: (preview.orderRevision, visualIndex > 0
                                                 && preview.groupAt(visualIndex - 1) !== entry.group)
                readonly property real lead: (divider ? 11 : 0) + (entry.kind === "pill" ? 4 : 0)
                width: lead + face.width
                height: Theme.buttonSize
                hoverEnabled: true
                cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                drag.target: face
                drag.axis: Drag.XAxis
                onPressed: {
                    preview.dragging = true
                    preview.pressRevision = preview.orderRevision
                }
                onReleased: {
                    preview.dragging = false
                    // A plain click (no move) must not pin the current default as a custom layout.
                    if (preview.orderRevision !== preview.pressRevision)
                        preview.commit()
                }
                onCanceled: {
                    preview.dragging = false
                    preview.sync()
                }

                Divider { visible: slot.divider; pal: preview.pal }

                Item {
                    id: face
                    readonly property int visualIndex: slot.visualIndex
                    width: faceLoader.item ? faceLoader.item.width : Theme.buttonSize
                    height: Theme.buttonSize
                    anchors.right: slot.right
                    anchors.verticalCenter: slot.verticalCenter
                    z: Drag.active ? 50 : 0
                    scale: Drag.active ? 1.08 : 1
                    opacity: Drag.active ? 0.92 : 1
                    Behavior on scale { NumberAnimation { duration: Theme.fast } }
                    Drag.active: slot.drag.active
                    Drag.source: face
                    Drag.hotSpot.x: width / 2
                    Drag.hotSpot.y: height / 2

                    Loader {
                        id: faceLoader
                        readonly property var entry: slot.entry
                        readonly property bool hovered: slot.containsMouse && !slot.pressed
                        sourceComponent: slot.entry.kind === "pill" ? pillFace : iconFace
                    }
                    Tip {
                        text: slot.entry.label || ""
                        shortcut: slot.entry.shortcut || ""
                        hint: qsTr("Drag to move")
                        shown: slot.containsMouse && !preview.dragging
                    }
                    states: State {
                        when: face.Drag.active
                        ParentChange { target: face; parent: preview }
                        AnchorChanges {
                            target: face
                            anchors.right: undefined
                            anchors.verticalCenter: undefined
                        }
                    }
                }

                DropArea {
                    anchors.fill: parent
                    onEntered: (drag) => {
                        const from = drag.source.visualIndex
                        if (from === undefined || from === slot.visualIndex)
                            return
                        visualModel.items.move(from, slot.visualIndex)
                        preview.orderRevision++
                    }
                }
            }
        }

        Panel {
            id: previewPanel
            pal: preview.pal
            anchors.horizontalCenter: parent.horizontalCenter
            y: 44
            scale: Math.min(1, (preview.width - 24) / implicitWidth)
            transformOrigin: Item.Top
            Repeater { model: visualModel }
        }

        // Non-interactive look-alikes of the toolbar buttons (the slot handles the mouse).
        Component {
            id: iconFace
            Rectangle {
                readonly property var entry: parent ? parent.entry : ({})
                width: Theme.buttonSize
                height: Theme.buttonSize
                radius: Theme.buttonRadius
                color: parent && parent.hovered ? preview.pal.hover
                     : entry.id === "arrow" ? preview.pal.activeFill : "transparent"
                Icon {
                    anchors.centerIn: parent
                    width: 18; height: 18
                    path: parent.entry.icon || ""
                    filled: !!parent.entry.filled
                    dashed: !!parent.entry.dashed
                    stroke: 1.7
                    color: preview.pal.text
                }
            }
        }
        Component {
            id: pillFace
            Rectangle {
                readonly property var entry: parent ? parent.entry : ({})
                width: pillRow.implicitWidth + 26
                height: Theme.buttonSize
                radius: Theme.buttonRadius
                color: entry.primary ? preview.pal.primary : parent && parent.hovered ? preview.pal.hover : preview.pal.field
                border.color: entry.primary ? "transparent" : preview.pal.fieldBorder
                Row {
                    id: pillRow
                    anchors.centerIn: parent
                    spacing: 7
                    Icon {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 16; height: 16
                        path: parent.parent.entry.icon || ""
                        color: parent.parent.entry.primary ? preview.pal.primaryText : preview.pal.text
                        stroke: parent.parent.entry.primary ? 2.0 : 1.7
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: parent.parent.entry.label || ""
                        color: parent.parent.entry.primary ? preview.pal.primaryText : preview.pal.text
                        font.pixelSize: 13
                        font.weight: parent.parent.entry.primary ? Font.DemiBold : Font.Medium
                    }
                }
            }
        }
    }

    // One toolbar button: icon tile, name, shortcut, on/off.
    component ToolbarItemRow: Item {
        id: itemRow
        property var item
        property bool last: false
        readonly property bool shown: AppSettings.toolbarItems.indexOf(item.id) >= 0
        // Copy or Save must stay: otherwise there'd be no button to get the image out.
        readonly property bool locked: shown && (item.id === "copy" || item.id === "save")
                                       && AppSettings.toolbarItems.filter((i) => i === "copy" || i === "save").length === 1
        width: parent ? parent.width : 480
        height: (item.hint || locked) ? 60 : 52

        Rectangle {
            id: tile
            x: 14
            anchors.verticalCenter: parent.verticalCenter
            width: 32; height: 32
            radius: 9
            color: itemRow.shown ? win.pal.activeFill : win.pal.field
            border.color: win.pal.fieldBorder
            Behavior on color { ColorAnimation { duration: Theme.fast } }
            Icon {
                anchors.centerIn: parent
                width: 17; height: 17
                path: itemRow.item.icon
                filled: !!itemRow.item.filled
                dashed: !!itemRow.item.dashed
                color: itemRow.shown ? win.pal.text : win.pal.textDim
            }
        }
        Column {
            anchors.left: tile.right
            anchors.leftMargin: 12
            anchors.right: keyCap.left
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2
            Text {
                width: parent.width
                text: itemRow.item.label
                color: win.pal.text
                font.pixelSize: 13
                elide: Text.ElideRight
            }
            Text {
                visible: text !== ""
                width: parent.width
                text: itemRow.locked ? qsTr("Copy or Save must stay on the toolbar.") : (itemRow.item.hint || "")
                color: win.pal.textDim
                font.pixelSize: 12
                elide: Text.ElideRight
            }
        }
        Rectangle {
            id: keyCap
            visible: !!itemRow.item.shortcut
            anchors.right: toggle.left
            anchors.rightMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            width: visible ? keyText.implicitWidth + 12 : 0
            height: 22
            radius: 6
            color: win.pal.field
            border.color: win.pal.fieldBorder
            Text {
                id: keyText
                anchors.centerIn: parent
                text: AppSettings.nativeShortcutText((itemRow.item.shortcut || "").replace(/ /g, "+"))
                color: win.pal.textDim
                font.pixelSize: 11
                font.weight: Font.DemiBold
            }
        }
        Toggle {
            id: toggle
            pal: win.pal
            anchors.right: parent.right
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            checked: itemRow.shown
            enabled: !itemRow.locked
            opacity: enabled ? 1 : 0.45
            onToggled: (c) => AppSettings.setToolbarItemShown(itemRow.item.id, c)
        }
        Rectangle {
            visible: !itemRow.last
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.leftMargin: 58
            anchors.right: parent.right
            height: 1
            color: win.pal.divider
        }
    }

    component SmallButton: Rectangle {
        id: sb
        property string text
        signal clicked()
        width: sbText.implicitWidth + 24
        height: 30
        radius: 8
        opacity: enabled ? 1 : 0.45
        color: sbArea.pressed ? win.pal.pressed : sbArea.containsMouse ? win.pal.hover : win.pal.field
        border.color: win.pal.fieldBorder
        Behavior on color { ColorAnimation { duration: Theme.fast } }
        Text {
            id: sbText
            anchors.centerIn: parent
            text: sb.text
            color: win.pal.text
            font.pixelSize: 13
        }
        MouseArea {
            id: sbArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: sb.clicked()
        }
    }

    component Logo: Rectangle {
        property real size: 32
        width: size
        height: size
        radius: size * 0.25
        gradient: Gradient {
            GradientStop { position: 0; color: "#3A3A40" }
            GradientStop { position: 1; color: "#111114" }
        }
        border.color: Qt.rgba(1, 1, 1, 0.12)
        Icon {
            anchors.centerIn: parent
            width: parent.size * 0.72
            height: width
            path: Icons.bolt
            filled: true
            color: "#FFFFFF"
        }
    }

    component KeyCaps: Row {
        property string keys
        spacing: 4
        Repeater {
            model: AppSettings.nativeShortcutText(parent.keys).split("+")
            Rectangle {
                required property string modelData
                width: capText.implicitWidth + 12
                height: 22
                radius: 6
                color: win.pal.isDark ? Qt.rgba(1, 1, 1, 0.1) : "#FFFFFF"
                border.color: win.pal.fieldBorder
                Text {
                    id: capText
                    anchors.centerIn: parent
                    text: parent.modelData
                    color: win.pal.text
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                }
            }
        }
    }

    component TextFieldStyled: T.TextField {
        color: win.pal.text
        font.pixelSize: 13
        selectByMouse: true
        selectionColor: win.pal.activeFill
        leftPadding: 10
        rightPadding: 10
        background: Rectangle {
            implicitHeight: 32
            radius: 9
            color: win.pal.field
            border.color: parent.activeFocus ? win.pal.text : win.pal.fieldBorder
        }
    }

    component LanguagePicker: Item {
        id: picker
        width: 220
        height: 32
        readonly property var langs: AppSettings.languages
        function nameFor(code) {
            for (let l of langs) if (l.code === code) return l.code === "system" ? qsTr("System default") : l.name
            return code
        }
        Rectangle {
            anchors.fill: parent
            radius: 9
            color: langArea.containsMouse ? win.pal.hover : win.pal.field
            border.color: win.pal.fieldBorder
            Text {
                x: 12
                anchors.verticalCenter: parent.verticalCenter
                text: picker.nameFor(AppSettings.language)
                color: win.pal.text
                font.pixelSize: 13
            }
            Icon {
                anchors.right: parent.right
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                width: 14
                height: 14
                path: Icons.chevronDown
                color: win.pal.textDim
                stroke: 2
            }
        }
        MouseArea {
            id: langArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: langMenu.open()
        }
        T.Popup {
            id: langMenu
            y: parent.height + 6
            width: parent.width
            padding: 6
            background: Rectangle {
                radius: 12
                color: win.pal.isDark ? "#232326" : "#FFFFFF"
                border.color: win.pal.fieldBorder
            }
            contentItem: Column {
                Repeater {
                    model: picker.langs
                    Rectangle {
                        required property var modelData
                        width: picker.width - 12
                        height: 30
                        radius: 7
                        color: itemArea.containsMouse ? win.pal.hover : "transparent"
                        Text {
                            x: 10
                            anchors.verticalCenter: parent.verticalCenter
                            text: parent.modelData.code === "system" ? qsTr("System default") : parent.modelData.name
                            color: win.pal.text
                            font.pixelSize: 13
                        }
                        Icon {
                            visible: AppSettings.language === parent.modelData.code
                            anchors.right: parent.right
                            anchors.rightMargin: 8
                            anchors.verticalCenter: parent.verticalCenter
                            width: 14
                            height: 14
                            path: Icons.check
                            color: win.pal.text
                            stroke: 2
                        }
                        MouseArea {
                            id: itemArea
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                langMenu.close()
                                AppSettings.language = parent.modelData.code
                            }
                        }
                    }
                }
            }
        }
    }
}
