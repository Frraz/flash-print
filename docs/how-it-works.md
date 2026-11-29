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
 │  Scrolling capture ──► FrameSource (ScreenCast+PipeWire / grabs) ──►           │
 │                        core/Stitcher (worker thread) ──► long image            │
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

The editor (`EditorItem`, a `QQuickPaintedItem`) repaints only what changed. Every state change records the bounds of what is drawn around the selection (the outline and handles, the size label, the magnifier, the hovered window, the selected annotation, the annotation being drawn) before and after, and asks for an update of their union only. Qt clips the painting to that rectangle and uploads only that part of the texture, so hovering with the magnifier touches about 1–2% of the screen instead of a full 4K frame. `FP_DEBUG_PAINT=1` logs each repaint. Pixelate and blur results are cached (`cachedEffect` in `core/Annotation.cpp`) and freed when the capture closes, together with the frozen screen, GPU resources and a `malloc_trim`.

*Light rendering* switches Qt Quick to its software renderer (`QQuickWindow::setGraphicsApi(Software)`) at start-up; it is turned on automatically, with a restart, if a window reports `sceneGraphError`. Panels then use a plain shadow instead of the shader one.

Annotations are vector data (`fp::Annotation`) until export. The editor paints them in logical coordinates; `fp::renderSelection` paints them again into an image at the screen's physical resolution, so text and arrows are sharp on HiDPI screens. Free-form selections are cut out with an anti-aliased mask and exported with transparency. Pixelate and blur always read from the original capture, so hidden content can't be recovered from the exported image.

## Scrolling capture

The overlay of the screen holding the selection turns transparent and gets an input mask covering only its own panel and frame, so the mouse wheel reaches the page underneath. A `FrameSource` delivers the region continuously:

| Platform | Source |
| --- | --- |
| Wayland with PipeWire | `org.freedesktop.portal.ScreenCast` (monitor, cursor hidden, `persist_mode` 2 with a saved restore token) and a PipeWire stream of shared-memory buffers. `libpipewire-0.3` is opened with `dlopen`, so it's only needed at build time as headers. |
| Wayland without PipeWire | Repeated `Screenshot` portal calls. |
| X11, Windows, macOS | `QScreen::grabWindow` on the region, about 14 times a second. |

`fp::Stitcher` (pure, unit-tested) compares each frame with the last accepted one. Each frame is converted to gray once (every other column for wide frames) and its rows are summarised as 16 column-band brightness signatures (integers, vectorised by the compiler). A coarse pass scores every possible shift on a sample of rows; the 48 best, plus the previous step, are scored exactly, and the winner is confirmed on real pixels, row by row. About 13 ms for a 4K-wide frame. Rows that don't move at the top and bottom (sticky headers and footers) are detected on the first scroll and kept out of the match, so they appear once; static columns (sidebars, scroll bars) are ignored for matching. On repetitive content a far-off match that disagrees with the previous scroll speed is rejected rather than guessed. New rows are kept as strips (no reallocation) with small preview copies for the live panel. Stitching runs on a worker thread; while it's busy only the newest frame is kept.

## Linux and Wayland

Wayland deliberately doesn't let applications read the screen or listen to global keys. Flash Print uses the standard, permission-based routes:

- **Screen capture**: `org.freedesktop.portal.Screenshot` over D-Bus. Non-interactive for area and full-screen captures; interactive (the system's own picker) for window captures. The portal writes a temporary file, which Flash Print reads and deletes. The portal is used whenever the session is Wayland, even when Qt runs through XWayland, because X11 grabbing returns black there.
- **Global shortcuts (GNOME)**: GNOME custom keyboard shortcuts (`org.gnome.settings-daemon.plugins.media-keys`) that run `flashprint --capture <mode>`. The command hands the request to the running instance over a local socket, so there is no start-up delay. Conflicting GNOME screenshot bindings are saved before being freed and restored when shortcuts are turned off or the app is uninstalled.
- **App identity**: the portal recognises non-sandboxed apps by their systemd scope. A Flash Print started from a terminal or an IDE would inherit that program's scope, so permissions would go to the terminal. At start-up (`app/AppScope.cpp`), Flash Print asks systemd (`StartTransientUnit` over D-Bus) to move it into `app-io.github.flashprint.FlashPrint-<pid>.scope`, as GNOME does when it launches an app.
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
