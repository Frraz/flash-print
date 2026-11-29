# Installation

All installers are on the [latest release](https://github.com/Frraz/flash-print/releases/latest) page. Each file name below is a direct download link.

- [Linux](#linux)
  - [AppImage (any distribution)](#appimage-any-distribution)
  - [.deb (Ubuntu, Debian)](#deb-ubuntu-debian)
  - [From source](#from-source)
- [Windows](#windows)
- [macOS](#macos)
- [After installing](#after-installing)

## Linux

### AppImage (any distribution)

Download [FlashPrint-x86_64.AppImage](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-x86_64.AppImage), then:

```sh
chmod +x FlashPrint-x86_64.AppImage
./FlashPrint-x86_64.AppImage
```

You can also right-click the file → **Properties** → **Allow executing as program**, then double-click it.

Keep the file somewhere permanent (for example `~/Applications`) before turning on **Start at login** or the keyboard shortcuts, because both point to the file's location.

> If it doesn't start, install FUSE 2: `sudo apt install libfuse2t64` on Ubuntu 24.04 and later, `sudo apt install libfuse2` on older releases.

### .deb (Ubuntu, Debian)

Requires Qt 6.9 or newer from your distribution: Ubuntu 25.10+, Debian 13+ and derivatives. On older releases, use the AppImage.

Download [FlashPrint-amd64.deb](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-amd64.deb), then:

```sh
sudo apt install ./FlashPrint-amd64.deb
```

Flash Print appears in your applications menu.

### From source

```sh
git clone https://github.com/Frraz/flash-print.git
cd flash-print
./scripts/install.sh
```

The script installs the build dependencies (apt, dnf or pacman; it asks for your password once), builds a release version and installs it for your user in `~/.local`. No files are written outside your home folder after the dependencies step. See [Building from source](building.md) for manual builds and options.

## Windows

1. Download [FlashPrint-Windows-x64-Setup.exe](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-Windows-x64-Setup.exe).
2. Open it. If Windows shows **"Windows protected your PC"**, click **More info → Run anyway**. Flash Print isn't signed with a paid certificate yet, so SmartScreen doesn't recognize it.
3. Follow the installer. It installs for your user only (no administrator rights) and can start Flash Print when you sign in.

Flash Print lives in the notification area (system tray). Windows may hide new tray icons under the **^** arrow; drag it to the taskbar to keep it visible.

**Print Screen on Windows 11**: Windows opens the Snipping Tool with <kbd>Print Screen</kbd> by default. To use the key for Flash Print, turn off **Settings → Accessibility → Keyboard → Use the Print screen key to open screen capture**, then restart Flash Print.

## macOS

1. Download [FlashPrint-macOS.dmg](https://github.com/Frraz/flash-print/releases/latest/download/FlashPrint-macOS.dmg) and open it.
2. Drag **Flash Print** into **Applications**.
3. The first time, **right-click Flash Print → Open**, then confirm. The app isn't notarized by Apple yet, so a normal double-click is blocked once.
4. On the first capture, macOS asks for **Screen Recording** permission. Allow Flash Print in **System Settings → Privacy & Security → Screen Recording**, then capture again.

Flash Print lives in the menu bar, not the Dock. Macs have no Print Screen key: pick shortcuts such as <kbd>⌘</kbd><kbd>⇧</kbd><kbd>3</kbd>/<kbd>4</kbd>/<kbd>5</kbd> or <kbd>F13</kbd> in **Settings → Shortcuts**. If you choose macOS's own screenshot keys, turn them off first in **System Settings → Keyboard → Keyboard Shortcuts → Screenshots**.

## After installing

On first launch Flash Print:

- shows a short welcome message;
- offers to use <kbd>Print Screen</kbd>, <kbd>Shift</kbd>+<kbd>Print Screen</kbd> and <kbd>Alt</kbd>+<kbd>Print Screen</kbd> for its three capture modes;
- offers to start when you log in, so captures open instantly.

Everything can be changed later in [Settings](settings.md). Next: [Using Flash Print](usage.md).
