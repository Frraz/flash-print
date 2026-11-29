import QtQuick
import QtQuick.Controls.Basic as T
import FlashPrint
import "Icons.js" as Icons

// Scrolling capture, on top of the (now transparent) overlay:
//  1. a frame around the region and a small panel with a live preview;
//     everything else lets the mouse wheel through to the page underneath;
//  2. the stitched result, to copy or save.
FocusScope {
    id: view
    property rect region            // the selection, overlay coordinates
    readonly property var pal: Theme.darkPalette
    readonly property int phase: ScrollSession.phase
    readonly property bool capturing: phase === ScrollSession.Starting || phase === ScrollSession.Capturing
    readonly property bool showingResult: phase === ScrollSession.Result

    // ---- layout: where the panel goes and what is actually captured --------
    readonly property real gap: 14
    readonly property real margin: 10
    readonly property size tallSize: Qt.size(232, tallPanel.implicitHeight)
    readonly property size barSize: Qt.size(barPanel.implicitWidth, barPanel.implicitHeight)

    // { kind: "tall" | "bar", x, y, capture }
    readonly property var layout: {
        const r = region, W = width, H = height, t = tallSize, b = barSize
        const clampY = (y, h) => Math.max(margin, Math.min(H - h - margin, y))
        const clampX = (x, w) => Math.max(margin, Math.min(W - w - margin, x))
        if (r.x + r.width + gap + t.width <= W - margin)
            return { kind: "tall", x: r.x + r.width + gap, y: clampY(r.y, t.height), capture: r }
        if (r.x - gap - t.width >= margin)
            return { kind: "tall", x: r.x - gap - t.width, y: clampY(r.y, t.height), capture: r }
        const bx = clampX(r.x + r.width / 2 - b.width / 2, b.width)
        if (r.y + r.height + gap + b.height <= H - margin)
            return { kind: "bar", x: bx, y: r.y + r.height + gap, capture: r }
        if (r.y - gap - b.height >= margin)
            return { kind: "bar", x: bx, y: r.y - gap - b.height, capture: r }
        // No room around the region: the bar sits inside it, below what is captured.
        const cut = b.height + 2 * gap
        return { kind: "bar", x: bx, y: r.y + r.height - gap - b.height,
                 capture: Qt.rect(r.x, r.y, r.width, Math.max(60, r.height - cut)) }
    }
    readonly property rect capture: layout.capture
    readonly property Item activePanel: layout.kind === "tall" ? tallPanel : barPanel

    function reportLayout() {
        ScrollSession.layoutReady(view.capture,
                                  Qt.rect(activePanel.x, activePanel.y, activePanel.width, activePanel.height))
    }
    Timer { // after the first frame with the new layout is on screen
        id: layoutTimer
        interval: 30
        onTriggered: if (view.visible && view.capturing) view.reportLayout()
    }
    // The panel grows as the status text and size change: the clickable area
    // (the window's input mask) has to follow it.
    readonly property string layoutKey: [capture.x, capture.y, capture.width, capture.height, activePanel.x,
                                         activePanel.y, activePanel.width, activePanel.height].join()
    onLayoutKeyChanged: if (capturing) layoutTimer.restart()
    onPhaseChanged: if (capturing) layoutTimer.restart()
    onVisibleChanged: if (visible && capturing) layoutTimer.restart()

    readonly property string statusText: {
        if (phase === ScrollSession.Starting) return qsTr("Starting…")
        switch (ScrollSession.status) {
        case ScrollSession.TooFast: return qsTr("Too fast. Scroll back up a little.")
        case ScrollSession.Full: return qsTr("Maximum length reached")
        case ScrollSession.Active: return qsTr("Keep scrolling, then press Done")
        }
        return ScrollSession.smooth ? qsTr("Scroll down slowly with the mouse wheel")
                                    : qsTr("Scroll down slowly: this desktop takes a few pictures per second")
    }
    readonly property bool warning: ScrollSession.status === ScrollSession.TooFast
    readonly property string sizeText: ScrollSession.imageWidth > 0
        ? qsTr("%1 × %2 px").arg(ScrollSession.imageWidth).arg(ScrollSession.imageHeight) : ""

    Keys.onPressed: (event) => {
        const ctrl = event.modifiers & (Qt.ControlModifier | Qt.MetaModifier)
        if (event.key === Qt.Key_Escape) ScrollSession.cancel()
        else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
            view.showingResult ? ScrollSession.copy() : ScrollSession.finish()
        else if (ctrl && event.key === Qt.Key_C && view.showingResult) ScrollSession.copy()
        else if (ctrl && event.key === Qt.Key_S && view.showingResult) ScrollSession.save()
        else return
        event.accepted = true
    }

    // ---- 1. capturing -------------------------------------------------------
    Item {
        anchors.fill: parent
        visible: view.capturing

        // Light dim outside the captured region (input passes through it).
        Rectangle { x: 0; y: 0; width: parent.width; height: view.capture.y; color: Qt.rgba(0, 0, 0, 0.28) }
        Rectangle { x: 0; y: view.capture.y + view.capture.height; width: parent.width
                    height: parent.height - y; color: Qt.rgba(0, 0, 0, 0.28) }
        Rectangle { x: 0; y: view.capture.y; width: view.capture.x; height: view.capture.height
                    color: Qt.rgba(0, 0, 0, 0.28) }
        Rectangle { x: view.capture.x + view.capture.width; y: view.capture.y
                    width: parent.width - x; height: view.capture.height; color: Qt.rgba(0, 0, 0, 0.28) }

        // Frame, drawn just outside so it never ends up in the picture.
        Rectangle {
            x: view.capture.x - 4; y: view.capture.y - 4
            width: view.capture.width + 8; height: view.capture.height + 8
            color: "transparent"
            radius: 4
            border.width: 1
            border.color: Qt.rgba(0, 0, 0, 0.5)
            Rectangle {
                anchors.fill: parent
                anchors.margins: 1
                radius: 3
                color: "transparent"
                border.width: 2
                border.color: view.warning ? "#FF9F0A" : "#FFFFFF"
                Behavior on border.color { ColorAnimation { duration: Theme.normal } }
            }
        }

        // Side panel with a live preview
        Panel {
            id: tallPanel
            visible: view.layout.kind === "tall"
            x: view.layout.kind === "tall" ? view.layout.x : 0
            y: view.layout.kind === "tall" ? view.layout.y : 0
            pal: view.pal
            padding: 10
            Column {
                width: view.tallSize.width - 20
                spacing: 10
                Row {
                    spacing: 8
                    Icon { width: 16; height: 16; path: Icons.scroll; color: view.pal.text; anchors.verticalCenter: parent.verticalCenter }
                    Text {
                        text: qsTr("Scrolling capture")
                        color: view.pal.text
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }
                }
                Rectangle { // preview, newest content at the bottom
                    id: previewBox
                    width: parent.width
                    height: 200
                    radius: 8
                    color: Qt.rgba(1, 1, 1, 0.05)
                    border.color: view.pal.fieldBorder
                    clip: true
                    Image {
                        id: previewImage
                        width: parent.width - 2
                        x: 1
                        y: Math.min(1, parent.height - 1 - height)
                        height: implicitWidth > 0 ? width * implicitHeight / implicitWidth : 0
                        source: ScrollSession.imageHeight > 0 && view.capturing
                                ? "image://capture/preview/" + ScrollSession.previewRevision : ""
                        cache: false
                        smooth: true
                        fillMode: Image.Stretch
                    }
                    BusyDots { anchors.centerIn: parent; visible: previewImage.status !== Image.Ready }
                }
                Text {
                    width: parent.width
                    text: view.statusText
                    color: view.warning ? "#FFB340" : view.pal.textDim
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
                Text {
                    visible: text !== ""
                    text: view.sizeText
                    color: view.pal.text
                    font.pixelSize: 12
                    font.features: { "tnum": 1 }
                }
                Row {
                    spacing: 6
                    PillButton { pal: view.pal; label: qsTr("Cancel"); tip: qsTr("Back to the editor"); shortcut: "Esc"
                                 onClicked: ScrollSession.cancel() }
                    PillButton { pal: view.pal; icon: Icons.check; label: qsTr("Done"); primary: true; shortcut: "Enter"
                                 onClicked: ScrollSession.finish() }
                }
            }
        }

        // Compact bar when there's no room at the sides
        Panel {
            id: barPanel
            visible: view.layout.kind === "bar"
            x: view.layout.kind === "bar" ? view.layout.x : 0
            y: view.layout.kind === "bar" ? view.layout.y : 0
            pal: view.pal
            Item { width: 6; height: 1 }
            Icon { width: 16; height: 16; path: Icons.scroll; color: view.pal.text; anchors.verticalCenter: parent.verticalCenter }
            Item { width: 8; height: 1 }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: view.statusText
                color: view.warning ? "#FFB340" : view.pal.text
                font.pixelSize: 13
            }
            Item { width: 10; height: 1 }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                visible: text !== ""
                text: view.sizeText
                color: view.pal.textDim
                font.pixelSize: 12
                font.features: { "tnum": 1 }
            }
            Item { width: 10; height: 1 }
            PillButton { pal: view.pal; label: qsTr("Cancel"); tip: qsTr("Back to the editor"); shortcut: "Esc"
                         onClicked: ScrollSession.cancel() }
            Item { width: 4; height: 1 }
            PillButton { pal: view.pal; icon: Icons.check; label: qsTr("Done"); primary: true; shortcut: "Enter"
                         onClicked: ScrollSession.finish() }
        }
    }

    // ---- 2. result ----------------------------------------------------------
    Item {
        id: result
        anchors.fill: parent
        visible: view.showingResult
        readonly property real ratio: Math.max(0.1, ScrollSession.pixelRatio)
        readonly property real logicalW: ScrollSession.imageWidth / ratio
        readonly property real logicalH: ScrollSession.imageHeight / ratio
        readonly property real sideW: 250
        readonly property real shownW: Math.max(40, Math.min(logicalW, width - sideW - 3 * 28))
        readonly property real shownH: logicalW > 0 ? shownW * logicalH / logicalW : 0

        Rectangle { anchors.fill: parent; color: Qt.rgba(0.05, 0.05, 0.06, 0.86) }
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons } // nothing reaches the editor

        Flickable {
            id: flick
            x: 28
            y: 28
            width: result.shownW + 14
            height: parent.height - 56
            contentWidth: result.shownW
            contentHeight: result.shownH
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            T.ScrollBar.vertical: T.ScrollBar { policy: T.ScrollBar.AsNeeded }
            Rectangle {
                width: result.shownW
                height: result.shownH
                color: "#202024"
                Image {
                    anchors.fill: parent
                    // GPU textures have a size limit: very long captures are shown scaled down.
                    sourceSize.width: Math.min(result.shownW * Screen.devicePixelRatio,
                                               15000 * result.logicalW / Math.max(1, result.logicalH))
                    source: view.showingResult ? "image://capture/scroll/" + ScrollSession.resultRevision : ""
                    cache: false
                    smooth: true
                    mipmap: true
                }
            }
        }

        Panel {
            x: flick.x + flick.width + 28
            y: 28
            pal: view.pal
            padding: 12
            Column {
                width: result.sideW - 24
                spacing: 10
                Text {
                    text: qsTr("Scrolling capture")
                    color: view.pal.text
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                }
                Text {
                    text: view.sizeText
                    color: view.pal.textDim
                    font.pixelSize: 13
                    font.features: { "tnum": 1 }
                }
                Item { width: 1; height: 4 }
                PillButton { pal: view.pal; icon: Icons.copy; label: qsTr("Copy"); primary: true
                             tip: qsTr("Copy to clipboard"); shortcut: "Ctrl C"; onClicked: ScrollSession.copy() }
                PillButton { pal: view.pal; icon: Icons.save; label: qsTr("Save"); tip: qsTr("Save as…")
                             shortcut: "Ctrl S"; onClicked: ScrollSession.save() }
                PillButton { pal: view.pal; icon: Icons.close; label: qsTr("Discard"); tip: qsTr("Back to the editor")
                             shortcut: "Esc"; onClicked: ScrollSession.cancel() }
            }
        }
    }

    component BusyDots: Row {
        spacing: 5
        Repeater {
            model: 3
            Rectangle {
                required property int index
                width: 6; height: 6; radius: 3
                color: view.pal.textDim
                SequentialAnimation on opacity {
                    loops: Animation.Infinite
                    running: view.capturing
                    PauseAnimation { duration: index * 140 }
                    NumberAnimation { from: 0.25; to: 1; duration: 320 }
                    NumberAnimation { from: 1; to: 0.25; duration: 320 }
                    PauseAnimation { duration: (2 - index) * 140 }
                }
            }
        }
    }
}
