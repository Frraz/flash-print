<p align="center">
  <img src="resources/io.github.flashprint.FlashPrint.svg" width="88" alt="Flash Print logo">
</p>

<h1 align="center">Flash Print</h1>

<p align="center">
  Press <kbd>Print Screen</kbd>, select, annotate, paste.<br>
  A fast screenshot tool with annotations you can keep editing — for Linux (including Wayland), Windows and macOS.
</p>

<p align="center">
  <a href="README.pt-BR.md">Português (Brasil)</a> ·
  <a href="docs/README.md">Documentation</a> ·
  <a href="https://github.com/Frraz/flash-print/releases/latest">Releases</a> ·
  <a href="CHANGELOG.md">Changelog</a>
</p>

<p align="center">
  <a href="https://github.com/Frraz/flash-print/actions/workflows/ci.yml"><img src="https://github.com/Frraz/flash-print/actions/workflows/ci.yml/badge.svg" alt="CI status"></a>
  <a href="https://github.com/Frraz/flash-print/releases/latest"><img src="https://img.shields.io/github/v/release/Frraz/flash-print?display_name=tag&sort=semver" alt="Latest release"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/Frraz/flash-print" alt="MIT license"></a>
</p>

<p align="center">
  <img src="docs/images/editor-dark.png" width="860" alt="Flash Print editing a screenshot: an arrow, outlined text, a label, numbered steps and the floating toolbar">
</p>

## Download

| Platform | Download | Notes |
| --- | --- | --- |
| **Linux** (any distro) | [**FlashPrint-x86_64.AppImage**](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-x86_64.AppImage) | Make it executable and run it. |
| **Ubuntu / Debian** | [**FlashPrint-amd64.deb**](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-amd64.deb) | Ubuntu 25.10+ / Debian 13+ (needs Qt 6.9 or newer). |
| **Windows** 10 / 11 | [**FlashPrint-Windows-x64-Setup.exe**](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-Windows-x64-Setup.exe) | Installs for your user, no admin rights needed. |
| **macOS** 12+ | [**FlashPrint-macOS.dmg**](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-macOS.dmg) | Apple Silicon and Intel. |

Step-by-step instructions for each platform, including the first-launch security prompts on Windows and macOS, are in the **[installation guide](docs/installation.md)**. To build from source: `./scripts/install.sh` ([details](docs/building.md)).

## What it does

- **Three capture modes**, each with its own shortcut: select an area (<kbd>Print Screen</kbd>), copy the full screen (<kbd>Shift</kbd>+<kbd>Print Screen</kbd>), or capture a window (<kbd>Alt</kbd>+<kbd>Print Screen</kbd>).
- **Any shape**: rectangle, ellipse, freehand or polygon. The region stays adjustable after you draw it.
- **Annotations that stay editable**: arrows, text, rectangles, ellipses, pen, highlighter, pixelate/blur and numbered steps. Click to select, drag to move, double-click text to rewrite it.
- **Crisp, readable text**: drawn as vectors at native resolution, with an automatic contrasting outline or a label background.
- **More options when you need them**: double-click any tool for arrow heads, fills, dashed lines, text shadow, bold and italic, blur strength and more.
- **Copy or save in one key**: <kbd>Ctrl</kbd>+<kbd>C</kbd> copies; <kbd>Ctrl</kbd>+<kbd>S</kbd> opens your system's own Save dialog with a ready-made file name.
- **Fits in**: the toolbar turns light or dark depending on what's behind it, and the interface is available in 10 languages.
- **Leaves cleanly**: uninstall from Settings, including your data and the shortcuts it registered.

<p align="center">
  <img src="docs/images/editor-light.png" width="420" alt="Toolbar in dark mode over a light screenshot">
  <img src="docs/images/tool-options.png" width="420" alt="Tool options opened by double-clicking a tool">
</p>

## Documentation

| Guide | |
| --- | --- |
| [Installation](docs/installation.md) | Linux, Windows and macOS, step by step |
| [Using Flash Print](docs/usage.md) | Capture modes, selection, tools and their options |
| [Keyboard shortcuts](docs/keyboard-shortcuts.md) | Global and in-editor keys |
| [Settings](docs/settings.md) | Every option explained |
| [Uninstalling](docs/uninstall.md) | Remove the app and everything it stored |
| [Troubleshooting](docs/troubleshooting.md) | Common problems and fixes |
| [How it works](docs/how-it-works.md) | Wayland portals, architecture |
| [Building from source](docs/building.md) | Dependencies, CMake, tests |
| [Translating](docs/translating.md) | Add or improve a language |
| [Releasing](docs/releasing.md) | How installers are produced |

## Languages

English, Português (Brasil), Español, Français, Deutsch, Italiano, Русский, 简体中文, 日本語 and 한국어. Flash Print follows your system language, and you can switch in Settings without restarting. [Help translate](docs/translating.md).

## Contributing

Bug reports, ideas and pull requests are welcome. Start with [CONTRIBUTING.md](CONTRIBUTING.md); please also read the [Code of Conduct](CODE_OF_CONDUCT.md). Security issues: see [SECURITY.md](SECURITY.md).

## License

Flash Print is free software under the [MIT license](LICENSE).
