# How it works

## Overview

Flash Print is a single C++20 / Qt 6 executable with a Qt Quick (QML) interface. It stays resident in the tray, so a capture only has to grab the screen and show an already-built window.

```text
        keyboard shortcut / tray / CLI
                     │
   flashprint --capture area ──► SingleInstance (local socket) ──┐
                                                                  ▼
 ┌──────────────────────────── Application (resident) ───────────────────────────┐
 │  ScreenCapture ──► Wayland: XDG Screenshot portal (D-Bus)                      │
 │                └─► X11 / Windows / macOS: QScreen::grabWindow                 │
 │                                                                                │
 │  Area / X11 window ──► Overlay window per screen                               │
 │                          EditorItem (C++, QQuickPaintedItem): frozen image,    │
 │                          selection, annotations, undo                          │
 │                          Toolbar & popovers (QML)                              │
 │                                                                                │
 │  Full screen / Wayland window ──► instant output: clipboard and/or file,       │
 │                                    CaptureToast confirmation                   │
 │                                                                                │
 │  Output: core/Render ──► QImage at native resolution ──► clipboard / file      │
 │  Shortcuts: GnomeShortcut (gsettings) · NativeHotkeys (Windows, macOS)         │
 │  Settings (QSettings) · Translator (.qm) · Uninstaller                         │
 └────────────────────────────────────────────────────────────────────────────────┘
```

## Source layout

| Path | Contents |
| --- | --- |
| `src/core/` | Pure logic, no UI: annotations and their painting, selection geometry, rendering the final image, file names, key parsing, install detection. Unit-tested in `tests/`. |
| `src/editor/EditorItem.*` | The capture canvas: mouse/keyboard interaction, handles, magnifier, adaptive dimming, undo/redo. Exposed to QML as `Editor`. |
| `src/app/` | Application lifecycle, tray, settings, translations, GNOME shortcuts, uninstaller, icon, demo renderer. |
| `src/capture/` | Screen grabbing (portal or Qt) and X11 window list. |
| `src/hotkey/` | Native global hotkeys for Windows and macOS. |
| `qml/` | Toolbars, popovers, settings window, toast. `Theme.qml` holds the design tokens. |
| `i18n/` | Qt Linguist files and the JSON catalogs they are filled from. |
| `packaging/` | Windows installer, macOS Info.plist, AppImage script. |

## Rendering

Annotations are vector data (`fp::Annotation`) until export. The editor paints them in logical coordinates; `fp::renderSelection` paints them again into an image at the screen's physical resolution, so text and arrows are sharp on HiDPI screens. Free-form selections are cut out with an anti-aliased mask and exported with transparency. Pixelate and blur always read from the original capture, so hidden content can't be recovered from the exported image.

## Linux and Wayland

Wayland deliberately doesn't let applications read the screen or listen to global keys. Flash Print uses the standard, permission-based routes:

- **Screen capture**: `org.freedesktop.portal.Screenshot` over D-Bus. Non-interactive for area and full-screen captures; interactive (the system's own picker) for window captures. The portal writes a temporary file, which Flash Print reads and deletes. The portal is used whenever the session is Wayland, even when Qt runs through XWayland, because X11 grabbing returns black there.
- **Global shortcuts (GNOME)**: GNOME custom keyboard shortcuts (`org.gnome.settings-daemon.plugins.media-keys`) that run `flashprint --capture <mode>`. The command hands the request to the running instance over a local socket, so there is no start-up delay. Conflicting GNOME screenshot bindings are saved before being freed and restored when shortcuts are turned off or the app is uninstalled.
- **Focus**: the XDG activation token from the launching shortcut is forwarded to the resident instance so the overlay can take keyboard focus.
- **Clipboard**: Wayland only lets a focused client set the clipboard, so instant captures copy when their confirmation window gets focus.
- **Saving**: the XDG FileChooser portal, giving the desktop's native dialog.

On **X11**, Qt grabs the screen directly, and the list of windows (`_NET_CLIENT_LIST_STACKING`) lets a click select a window.

## Windows and macOS

- Capture: `QScreen::grabWindow`. On macOS, Screen Recording permission is checked first (`CGPreflightScreenCaptureAccess`) and requested if missing.
- Global shortcuts: `RegisterHotKey` + a native event filter on Windows; Carbon `RegisterEventHotKey` on macOS (no Accessibility permission needed).
- Start at login: the `Run` registry key on Windows; a LaunchAgent on macOS.
- macOS runs as a menu bar app (`LSUIElement`).

## Single instance and IPC

The first process listens on a local socket named `flashprint-<user>`. Later invocations (`--capture`, `--settings`, `--quit`, or launching the app again) connect, send one line and exit. That keeps the hotkey path to a tiny process start plus a socket write.
