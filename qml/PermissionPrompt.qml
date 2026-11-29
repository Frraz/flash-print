import QtQuick
import FlashPrint
import "Icons.js" as Icons

// Asks for the one-time screen capture permission. GNOME only shows its own
// permission dialog to the focused app, so this window exists to hold focus
// while the system asks.
Window {
    id: win
    readonly property real contentHeight: content.implicitHeight + 56
    width: 460
    height: contentHeight
    minimumWidth: 460
    maximumWidth: 460
    minimumHeight: contentHeight
    maximumHeight: contentHeight
    title: qsTr("Allow screen capture")
    flags: Qt.Dialog
    modality: Qt.ApplicationModal

    // "ask" → "waiting" (system dialog open) → closes on success, or "denied"
    property string phase: "ask"

    signal allowRequested()
    signal dismissed()

    readonly property bool dark: Qt.styleHints.colorScheme !== Qt.ColorScheme.Light
    readonly property var pal: dark ? Theme.darkPalette : Theme.lightPalette
    color: pal.windowBg

    onClosing: dismissed()

    Column {
        id: content
        x: 28
        y: 28
        width: parent.width - 56
        spacing: 16

        Row {
            spacing: 14
            Rectangle {
                width: 44
                height: 44
                radius: 11
                gradient: Gradient {
                    GradientStop { position: 0; color: "#3A3A40" }
                    GradientStop { position: 1; color: "#111114" }
                }
                border.color: Qt.rgba(1, 1, 1, 0.12)
                Icon {
                    anchors.centerIn: parent
                    width: 30
                    height: 30
                    path: Icons.bolt
                    filled: true
                    color: "#FFFFFF"
                }
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: content.width - 58
                wrapMode: Text.WordWrap
                text: win.phase === "denied" ? qsTr("Screen capture is still not allowed")
                                             : qsTr("Allow Flash Print to capture the screen")
                color: win.pal.text
                font.pixelSize: 17
                font.weight: Font.DemiBold
            }
        }

        Text {
            width: parent.width
            wrapMode: Text.WordWrap
            lineHeight: 1.3
            color: win.pal.textDim
            font.pixelSize: 13
            text: win.phase === "waiting"
                  ? qsTr("Choose <b>Allow</b> in the system window that just opened.")
                  : win.phase === "denied"
                    ? qsTr("The system refused without asking. Click <b>Try again</b> and choose <b>Allow</b> if it asks. If it keeps refusing, quit Flash Print and open it from the app menu (not from a terminal), then try again.")
                    : qsTr("Your system asks once whether Flash Print may take screenshots. Click <b>Allow</b>, then confirm in the system window. You won't be asked again.")
            textFormat: Text.StyledText
        }

        Row {
            anchors.right: parent.right
            spacing: 8
            PillButton {
                pal: win.pal
                icon: ""
                label: qsTr("Not now")
                onClicked: win.close()
            }
            PillButton {
                pal: win.pal
                primary: true
                enabled: win.phase !== "waiting"
                opacity: enabled ? 1 : 0.5
                icon: Icons.check
                label: win.phase === "denied" ? qsTr("Try again") : qsTr("Allow")
                onClicked: {
                    win.phase = "waiting"
                    win.allowRequested()
                }
            }
        }
    }
}
