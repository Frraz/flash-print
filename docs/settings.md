# Settings

Open Settings from the tray menu, the ⚙ button in the editor toolbar, or `flashprint --settings`. Changes apply immediately; there is no Save button.

<p align="center"><img src="images/settings.png" width="640" alt="The Shortcuts page of the Settings window"></p>

## General

| Option | What it does |
| --- | --- |
| Language | Interface language. *System default* follows your computer. Switching takes effect immediately. |
| Start at login | Starts Flash Print in the tray when you log in, so captures open instantly. Uses the XDG autostart folder on Linux, the *Run* registry key on Windows and a LaunchAgent on macOS. |
| Light rendering | Draws with the processor instead of the graphics card: for older computers, virtual machines and graphics driver problems. Takes effect after a restart (**Restart now** appears when needed). Flash Print turns it on by itself if the graphics card fails. |

## Toolbar

Choose which buttons appear after you select an area, and in what order: **drag the buttons in the preview** to rearrange them. The toolbar starts with the essentials (Move, Arrow, Line, Pen, Text, Undo, Redo, Scrolling capture, Settings, Cancel, Save, Copy); everything else is one switch away. Right-clicking the toolbar in the editor opens this page.

| Option | What it does |
| --- | --- |
| Region shapes | Rectangle, ellipse, freehand and polygon regions. When none is shown, areas are rectangles. |
| Drawing tools, History, Capture, Actions | Show or hide each button. Hidden tools keep their keyboard shortcuts. Copy or Save must stay. |
| Restore default | Back to the original buttons in the original order, undoing every change. |
| Show all | Adds every hidden button, each next to its group. |
| Toolbar colors | *Automatic* picks a light toolbar over dark content and a dark one over light content. *Light* and *Dark* force one. |

## Shortcuts

| Option | What it does |
| --- | --- |
| Use global shortcuts | Turns the three capture shortcuts on or off. On GNOME they are registered as GNOME keyboard shortcuts, and GNOME's own screenshot keys are freed (and given back when you turn this off). On Windows and macOS they work while Flash Print is running. |
| Select an area / Full screen / A window | Click the field and press the keys you want. <kbd>Esc</kbd> cancels, <kbd>Backspace</kbd> clears. The ▾ menu lists common choices, useful when the desktop intercepts a key (like <kbd>Print Screen</kbd> on GNOME) before Flash Print sees it. |

On desktops that don't let apps register keys (KDE, Hyprland, Sway, XFCE…), this page shows the exact commands to bind in your system's own shortcut settings, with a **Copy** button for each.

## Capture

| Option | What it does |
| --- | --- |
| After capturing | For full-screen and window captures: **Copy** to the clipboard, **Save** to the folder below, or **Both**. |
| Folder | Where those captures are saved. Defaults to your Pictures folder. |
| File name | Pattern for new files. Tokens: `{date}` (2026-11-28), `{time}` (19-08-33), `{n}` (a number). The preview shows the result. |
| Format | PNG (lossless, supports transparency) or JPG (smaller files). |
| JPG quality | 30–100 when JPG is selected. |
| Magnifier | Shows a zoomed view with pixel coordinates and color while selecting. |
| Remember the last tool | Opens the editor with the tool you used last instead of *Move*. |

Tool options (arrow heads, text outline, fills…) and the last color and size are remembered automatically per tool.

## About

Version, project links and two maintenance actions:

| Action | What it does |
| --- | --- |
| Reset settings | Every option goes back to its default and the screenshot keys go back to the system. Your screenshots are not touched. |
| Uninstall Flash Print | See [Uninstalling](uninstall.md). |

## Where settings are stored

| Platform | Location |
| --- | --- |
| Linux | `~/.config/FlashPrint/flashprint.conf` |
| Windows | Registry: `HKEY_CURRENT_USER\Software\FlashPrint\flashprint` |
| macOS | `~/Library/Preferences/com.flashprint.flashprint.plist` |
