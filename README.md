<p align="center">
  <img src="resources/io.github.flashprint.FlashPrint.svg" width="96" alt="Flash Print logo">
</p>

<h1 align="center">Flash Print</h1>

<p align="center">
  <b>Press <kbd>Print Screen</kbd>. Select. Annotate. Paste.</b><br>
  A fast, beautiful screenshot tool whose annotations stay editable,<br>
  with scrolling capture and first-class Wayland support. For Linux, Windows and macOS.
</p>

<p align="center">
  <a href="https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-Windows-x64-Setup.exe"><img alt="Download for Windows 10 and 11" src="https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4?style=for-the-badge&logo=data:image/svg%2bxml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCI+PHBhdGggZmlsbD0id2hpdGUiIGQ9Ik0zIDNoOC41djguNUgzek0xMi41IDNIMjF2OC41aC04LjV6TTMgMTIuNWg4LjVWMjFIM3pNMTIuNSAxMi41SDIxVjIxaC04LjV6Ii8+PC9zdmc+"></a>
  <a href="https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-macOS.dmg"><img alt="Download for macOS" src="https://img.shields.io/badge/macOS-12%2B-111111?style=for-the-badge&logo=apple&logoColor=white"></a>
  <a href="https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-x86_64.AppImage"><img alt="Download the Linux AppImage" src="https://img.shields.io/badge/Linux-AppImage-F5A623?style=for-the-badge&logo=linux&logoColor=white"></a>
  <a href="https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-amd64.deb"><img alt="Download for Ubuntu and Debian" src="https://img.shields.io/badge/Ubuntu%20%2F%20Debian-.deb-E95420?style=for-the-badge&logo=ubuntu&logoColor=white"></a>
</p>

<p align="center">
  <a href="https://github.com/Frraz/flash-print/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/Frraz/flash-print?display_name=tag&sort=semver&label=release&color=6366F1"></a>
  <a href="https://github.com/Frraz/flash-print/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/Frraz/flash-print/actions/workflows/ci.yml/badge.svg"></a>
  <a href="LICENSE"><img alt="MIT license" src="https://img.shields.io/github/license/Frraz/flash-print?color=6366F1"></a>
  <img alt="10 languages" src="https://img.shields.io/badge/languages-10-6366F1">
</p>

<p align="center">
  <a href="README.pt-BR.md">Português (Brasil)</a> ·
  <a href="docs/installation.md">Installation</a> ·
  <a href="docs/README.md">Documentation</a> ·
  <a href="CHANGELOG.md">What's new</a>
</p>

<p align="center">
  <img src="docs/images/hero.png" width="900" alt="Flash Print editing a screenshot of a dashboard: a highlighted figure, an arrow with outlined text, numbered steps, pixelated e-mail addresses and the floating toolbar">
</p>

## Why Flash Print

<table>
  <tr>
    <td width="50%" valign="top">
      <h3>Annotations you can keep editing</h3>
      Arrows, lines, text with a contrasting outline, shapes, pen, highlighter, numbered steps and pixelate. Click any of them later to move, resize, recolor or rewrite it, until you copy.
    </td>
    <td width="50%" valign="top">
      <h3>Scrolling capture</h3>
      Select an area, press <kbd>S</kbd> and scroll: the whole page, chat or document becomes one long image. Sticky headers appear once.
    </td>
  </tr>
  <tr>
    <td valign="top">
      <h3>Made for Wayland</h3>
      Uses the system's own screenshot and screen-sharing portals, the sanctioned way on GNOME and KDE Wayland. Works on X11, Windows and macOS too.
    </td>
    <td valign="top">
      <h3>Fast and light</h3>
      Native C++ and Qt, no browser engine inside. Opens instantly from the tray, repaints only what changes, and stays smooth on 4K screens and older computers alike.
    </td>
  </tr>
  <tr>
    <td valign="top">
      <h3>Only the tools you use</h3>
      The toolbar starts small. Add, hide and reorder buttons in Settings, with a live preview.
    </td>
    <td valign="top">
      <h3>Private by design</h3>
      Pixelate reads the original pixels, so hidden details can't be recovered. Nothing leaves your computer.
    </td>
  </tr>
</table>

## A closer look

<table>
  <tr>
    <td width="50%"><img src="docs/images/scrolling-capture.png" alt="Scrolling capture: a frame around a web page and a panel with a live preview of the long image"></td>
    <td width="50%"><img src="docs/images/toolbar-settings.png" alt="Settings, Toolbar page: a live preview of the toolbar and a switch for every button"></td>
  </tr>
  <tr>
    <td align="center"><b>Scrolling capture</b> with a live preview</td>
    <td align="center"><b>Your toolbar</b>: show, hide and reorder buttons</td>
  </tr>
  <tr>
    <td><img src="docs/images/tool-options.png" alt="Rectangle options: fill, corner radius, dashed line and shadow"></td>
    <td><img src="docs/images/editor-light.png" alt="The toolbar turns dark over a light screenshot"></td>
  </tr>
  <tr>
    <td align="center"><b>More options</b>: double-click any tool</td>
    <td align="center"><b>Fits in</b>: light or dark, automatically</td>
  </tr>
</table>

## Download

| Platform | File | Notes |
| --- | --- | --- |
| **Windows** 10 / 11 | [FlashPrint-Windows-x64-Setup.exe](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-Windows-x64-Setup.exe) | Installs for your user, no admin rights needed. |
| **macOS** 12+ | [FlashPrint-macOS.dmg](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-macOS.dmg) | Apple Silicon and Intel. |
| **Linux** (any distribution) | [FlashPrint-x86_64.AppImage](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-x86_64.AppImage) | `chmod +x` it and run it. |
| **Ubuntu / Debian** | [FlashPrint-amd64.deb](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-amd64.deb) | Ubuntu 25.10+ / Debian 13+: `sudo apt install ./FlashPrint-amd64.deb` |

The first launch on Windows and macOS shows a security prompt because the app isn't signed with a paid certificate yet: the [installation guide](docs/installation.md) walks you through it. All versions and checksums are on the [releases page](https://github.com/Frraz/flash-print/releases). To build from source: `./scripts/install.sh` ([details](docs/building.md)).

## Keys to remember

| Keys | Action |
| --- | --- |
| <kbd>Print Screen</kbd> | Select an area |
| <kbd>Shift</kbd>+<kbd>Print Screen</kbd> | Full screen, straight to the clipboard |
| <kbd>Alt</kbd>+<kbd>Print Screen</kbd> | A window |
| <kbd>A</kbd> <kbd>L</kbd> <kbd>T</kbd> <kbd>P</kbd> <kbd>B</kbd> | Arrow, line, text, pen, pixelate ([all tools](docs/keyboard-shortcuts.md)) |
| <kbd>S</kbd> | Scrolling capture |
| <kbd>Ctrl</kbd>+<kbd>C</kbd> / <kbd>Ctrl</kbd>+<kbd>S</kbd> | Copy / save |

## Documentation

| Guide | |
| --- | --- |
| [Installation](docs/installation.md) | Linux, Windows and macOS, step by step |
| [Using Flash Print](docs/usage.md) | Capture modes, selection, tools, scrolling capture |
| [Keyboard shortcuts](docs/keyboard-shortcuts.md) | Global and in-editor keys |
| [Settings](docs/settings.md) | Every option explained |
| [Uninstalling](docs/uninstall.md) | Remove the app and everything it stored |
| [Troubleshooting](docs/troubleshooting.md) | Common problems and fixes |
| [How it works](docs/how-it-works.md) | Architecture, Wayland portals, rendering |
| [Building from source](docs/building.md) | Dependencies, CMake, tests, screenshots |
| [Translating](docs/translating.md) | Add or improve a language |
| [Releasing](docs/releasing.md) | How installers are produced |

## Languages

English, Português (Brasil), Español, Français, Deutsch, Italiano, Русский, 简体中文, 日本語 and 한국어. Flash Print follows your system language, and you can switch in Settings without restarting. [Help translate](docs/translating.md).

## Contributing

Bug reports, ideas and pull requests are welcome. Start with [CONTRIBUTING.md](CONTRIBUTING.md) and the [Code of Conduct](CODE_OF_CONDUCT.md). Security issues: see [SECURITY.md](SECURITY.md).

## License

Flash Print is free software under the [MIT license](LICENSE).
