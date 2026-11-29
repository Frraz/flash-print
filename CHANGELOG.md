# Changelog

All notable changes to Flash Print are documented here. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses [Semantic Versioning](https://semver.org/).

## [Unreleased]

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

[Unreleased]: https://github.com/Frraz/flash-print/compare/v0.3.0...HEAD
[0.3.0]: https://github.com/Frraz/flash-print/compare/v0.2.0...v0.3.0
[0.2.0]: https://github.com/Frraz/flash-print/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/Frraz/flash-print/releases/tag/v0.1.0
