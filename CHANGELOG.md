# Changelog

All notable changes to Flash Print are documented here. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses [Semantic Versioning](https://semver.org/).

## [Unreleased]

## [0.4.0] - 2026-11-29

### Added
- **Scrolling capture**: select an area, press **Scrolling capture** (or <kbd>S</kbd>) and scroll; Flash Print stitches everything into one long image with a live preview, then copy or save it. Sticky headers and footers appear only once. On Wayland it uses the ScreenCast portal and PipeWire (the screen choice is remembered); X11, Windows and macOS grab the region directly.
- **Customizable toolbar**: new **Settings → Toolbar** page with a live preview to show or hide every button and drag them into any order; **Restore default** undoes it all. Right-click the toolbar for **Customize toolbar…**.
- **Line** tool (<kbd>L</kbd>) with dashed and shadow options.
- **Light rendering** (Settings → General) draws with the processor instead of the graphics card, for older computers and graphics driver problems. Flash Print also switches to it by itself if the graphics card fails.

### Performance
- The editor repaints only what changed instead of the whole screen on every mouse move: the magnifier redraws about 1–2% of the screen, drawing a stroke under 2%. Selecting, drawing and moving stay smooth on 4K screens and slow computers.
- Pixelate and blur are computed once and reused while editing.
- Scrolling capture stitches each frame about 3× faster (about 13 ms for a 4K-wide frame).
- Release builds use link-time optimisation and drop unused code (smaller, faster program).
- Memory from a capture (the frozen screen, effects, a long scrolling capture) is released as soon as it closes.

### Changed
- The toolbar starts with the essentials only: Move, Arrow, Line, Pen, Text, Undo, Redo, Scrolling capture, Settings, Cancel, Save and Copy. This also applies when upgrading: **Settings → Toolbar → Show all** brings every button back, including the region shapes. Hidden tools keep their keyboard shortcuts.
- *Toolbar appearance* moved from General to the new Toolbar page.
- Building on Linux uses `libpipewire-0.3-dev` (headers only, optional).
- Releases are published as soon as a version is tagged (they used to wait as a hidden draft), with notes taken from this changelog, so the README's download buttons always work.
- New README and screenshots.

### Fixed
- Screen capture permission kept being refused when Flash Print was started from a terminal or an IDE: the desktop portal attributed the screenshots to that program. Flash Print now moves itself into its own systemd scope at start-up, so permissions always belong to Flash Print, and **Allow** clears an earlier refusal so the system asks again.
- Scrolling capture explains that X11 needs a compositor instead of capturing a black screen.

## [0.3.0] - 2026-11-28

### Added
- Interface in 10 languages: English, Português (Brasil), Español, Français, Deutsch, Italiano, Русский, 简体中文, 日本語, 한국어. Switches instantly in Settings.
- Uninstall from **Settings → About**, on every platform: gives the screenshot keys back, removes start-at-login, optionally deletes settings, removes the program. Also `flashprint --uninstall [--keep-settings]`.
- **Reset settings** action.
- Global shortcuts on Windows (`RegisterHotKey`) and macOS (Carbon hot keys).
- Start at login on Windows and macOS.
- macOS: Screen Recording permission is requested with a clear message.
- Installers built automatically for every release: AppImage, `.deb`, Windows setup, macOS `.dmg`, with checksums.
- Complete documentation in `docs/`, a Portuguese README, contributing guidelines and issue templates.

### Changed
- The area outside the selection is darker, so it's clearer what will be captured.
- Window captures on Windows and macOS open the editor instead of capturing the whole screen.
- On Wayland the Screenshot portal is used even when Qt runs through XWayland.

### Fixed
- The chosen language wasn't applied (translations weren't built).
- Translations failed to configure when the source path contained spaces.

## [0.2.0] - 2026-11-28

### Added
- Three capture modes with their own shortcuts: area, full screen (straight to the clipboard), window.
- Settings window: language, start at login, toolbar appearance, shortcut recorder, save folder, file name pattern, format, magnifier.
- Tool options on double-click: arrow heads and shape; text outline, label, shadow, bold, italic; fills, dashed lines and corner radius; highlighter opacity; pixelate or blur with strength; numbering style.
- Free stroke width and font size with a slider, presets and mouse-wheel adjustment.
- Custom color picker and a refined 10-color palette.
- Toolbar switches between light and dark automatically from what's behind it.
- X11: click a window to select it.

### Changed
- New monochrome visual design and logo.

## [0.1.0] - 2026-11-28

### Added
- First version: frozen-screen overlay with rectangle, ellipse, freehand and polygon regions that stay editable.
- Arrows, text with contrasting outline, rectangles, ellipses, pen, highlighter, pixelate and numbered steps, all editable after drawing, with undo/redo.
- Copy with <kbd>Ctrl</kbd>+<kbd>C</kbd>, save with the native dialog via <kbd>Ctrl</kbd>+<kbd>S</kbd>.
- Wayland support through the XDG Screenshot portal; GNOME Print Screen integration.

[Unreleased]: https://github.com/Frraz/flash-print/compare/v0.4.0...HEAD
[0.4.0]: https://github.com/Frraz/flash-print/compare/v0.3.0...v0.4.0
[0.3.0]: https://github.com/Frraz/flash-print/compare/v0.2.0...v0.3.0
[0.2.0]: https://github.com/Frraz/flash-print/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/Frraz/flash-print/releases/tag/v0.1.0
