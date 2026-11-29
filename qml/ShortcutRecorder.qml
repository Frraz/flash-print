import QtQuick
import QtQuick.Controls.Basic as T
import FlashPrint
import "Icons.js" as Icons

// Click, press the keys, done. A preset menu covers keys the desktop may
// swallow before we see them (like Print Screen on GNOME).
Row {
    id: rec
    property string value
    property var pal: Theme.pal
    property bool recording: false
    signal edited(string value)

    spacing: 6

    readonly property var presets: ["Print", "Shift+Print", "Alt+Print", "Ctrl+Print", "Ctrl+Shift+Print",
                                    "Meta+Shift+S", "Meta+Shift+3", "Meta+Shift+4", "Meta+Shift+5"]

    Rectangle {
        id: field
        width: 190
        height: 32
        radius: 9
        color: rec.recording ? rec.pal.activeFill : rec.pal.field
        border.color: rec.recording ? rec.pal.text : rec.pal.fieldBorder
        border.width: rec.recording ? 1.5 : 1
        Behavior on color { ColorAnimation { duration: Theme.fast } }

        Row {
            anchors.centerIn: parent
            spacing: 4
            visible: !rec.recording && rec.value !== ""
            Repeater {
                model: AppSettings.nativeShortcutText(rec.value).split("+")
                Rectangle {
                    required property string modelData
                    width: keyLabel.implicitWidth + 12
                    height: 22
                    radius: 6
                    color: rec.pal.isDark ? Qt.rgba(1, 1, 1, 0.1) : "#FFFFFF"
                    border.color: rec.pal.fieldBorder
                    Text {
                        id: keyLabel
                        anchors.centerIn: parent
                        text: parent.modelData
                        color: rec.pal.text
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }
                }
            }
        }
        Text {
            anchors.centerIn: parent
            visible: rec.recording || rec.value === ""
            text: rec.recording ? qsTr("Press keys…") : qsTr("Not set")
            color: rec.pal.textDim
            font.pixelSize: 12
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                rec.recording = true
                catcher.forceActiveFocus()
            }
        }

        Item {
            id: catcher
            focus: rec.recording
            onActiveFocusChanged: if (!activeFocus) rec.recording = false
            Keys.onPressed: (event) => {
                event.accepted = true
                if (event.key === Qt.Key_Escape) { rec.recording = false; return }
                if (event.key === Qt.Key_Backspace || event.key === Qt.Key_Delete) {
                    rec.recording = false
                    rec.edited("")
                    return
                }
                const seq = AppSettings.keySequenceText(event.key, event.modifiers)
                if (seq === "") return // waiting for a non-modifier key
                rec.recording = false
                rec.edited(seq)
            }
        }
    }

    IconButton {
        id: presetBtn
        pal: rec.pal
        width: 32
        height: 32
        icon: Icons.chevronDown
        tip: qsTr("Common shortcuts")
        onClicked: presetMenu.open()

        T.Popup {
            id: presetMenu
            y: parent.height + 6
            x: parent.width - width
            width: 200
            padding: 6
            background: Rectangle {
                radius: 12
                color: rec.pal.isDark ? "#232326" : "#FFFFFF"
                border.color: rec.pal.fieldBorder
            }
            contentItem: Column {
                Repeater {
                    model: rec.presets
                    Rectangle {
                        required property string modelData
                        width: 188
                        height: 30
                        radius: 7
                        color: presetArea.containsMouse ? rec.pal.hover : "transparent"
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            x: 10
                            text: AppSettings.nativeShortcutText(parent.modelData)
                            color: rec.pal.text
                            font.pixelSize: 13
                        }
                        Icon {
                            visible: rec.value === parent.modelData
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.right: parent.right
                            anchors.rightMargin: 8
                            width: 14
                            height: 14
                            path: Icons.check
                            color: rec.pal.text
                            stroke: 2
                        }
                        MouseArea {
                            id: presetArea
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                presetMenu.close()
                                rec.edited(parent.modelData)
                            }
                        }
                    }
                }
            }
        }
    }
}
