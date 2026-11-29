# Troubleshooting

- [Print Screen does nothing](#print-screen-does-nothing)
- [GNOME asks for permission to take a screenshot](#gnome-asks-for-permission-to-take-a-screenshot)
- [The tray icon is missing (GNOME)](#the-tray-icon-is-missing-gnome)
- [The capture is black or empty](#the-capture-is-black-or-empty)
- [Nothing is pasted after a full-screen capture](#nothing-is-pasted-after-a-full-screen-capture)
- [The keyboard doesn't respond in the editor](#the-keyboard-doesnt-respond-in-the-editor)
- [The interface is in the wrong language](#the-interface-is-in-the-wrong-language)
- [Windows: "Windows protected your PC"](#windows-windows-protected-your-pc)
- [macOS: "cannot be opened" or blank captures](#macos-cannot-be-opened-or-blank-captures)
- [Reporting a bug](#reporting-a-bug)

## Print Screen does nothing

1. Make sure Flash Print is running (icon in the tray / menu bar). Turn on **Settings → General → Start at login** so it always is.
2. Check **Settings → Shortcuts → Use global shortcuts** is on.
3. **GNOME**: open **Settings → Keyboard → View and Customize Shortcuts → Custom Shortcuts**. You should see *Flash Print — area*, *full screen* and *window*. If not, toggle *Use global shortcuts* off and on.
4. **KDE, Hyprland, Sway, XFCE…**: these desktops don't let apps register keys. Bind the commands shown in **Settings → Shortcuts** in your desktop's shortcut settings.
5. **Windows 11**: turn off **Settings → Accessibility → Keyboard → Use the Print screen key to open screen capture**, then restart Flash Print.
6. Another app may own the key. Flash Print shows a notification when a shortcut can't be registered; pick a different one.

You can always test without shortcuts: `flashprint --capture`.

## GNOME asks for permission to take a screenshot

On Wayland, screenshots go through the system's Screenshot portal, which may ask once whether Flash Print may capture the screen. Choose **Allow**. GNOME remembers the answer.

## The tray icon is missing (GNOME)

GNOME doesn't show tray icons without an extension. Ubuntu includes it; on other distributions install **AppIndicator and KStatusNotifierItem Support** (`gnome-shell-extension-appindicator`) and log in again. Flash Print works without the icon: use the shortcuts or `flashprint --settings`.

## The capture is black or empty

- **Linux under Wayland with an older build**: update. Flash Print uses the Screenshot portal whenever the session is Wayland, even when running through XWayland.
- Make sure `xdg-desktop-portal` and your desktop's backend (`xdg-desktop-portal-gnome`, `-kde`, `-wlr`, `-hyprland`) are installed.
- **macOS**: see below.

## Nothing is pasted after a full-screen capture

On Wayland an app can only set the clipboard while one of its windows has focus. Flash Print shows a small confirmation preview and copies at that moment. If your desktop doesn't give the preview focus, the copy can fail: set **Settings → Capture → After capturing** to **Both** so the image is also saved, and [open an issue](https://github.com/Frraz/flash-print/issues) with your desktop and version.

Clipboard contents belong to the app that copied them: if you quit Flash Print, the last screenshot disappears from the clipboard. Keep it running in the tray.

## The keyboard doesn't respond in the editor

Some Wayland compositors don't give keyboard focus to a window opened by a background app. Click once anywhere on the frozen screen and the keys work. If it happens every time, please report your desktop and version.

## The interface is in the wrong language

**Settings → General → Language**. *System default* uses your computer's language when it's one of the 10 supported, and English otherwise.

## Windows: "Windows protected your PC"

The installer isn't signed with a paid code-signing certificate yet. Click **More info → Run anyway**. Check the download against `SHA256SUMS.txt` on the release page if you want to verify it.

## macOS: "cannot be opened" or blank captures

- **"Flash Print can't be opened because Apple cannot check it"**: right-click the app → **Open** → **Open**. Needed once.
- **Captures only show the wallpaper or are blank**: allow Flash Print in **System Settings → Privacy & Security → Screen Recording**, then quit and reopen it.

## Reporting a bug

[Open an issue](https://github.com/Frraz/flash-print/issues/new/choose) with:

- Flash Print version (`flashprint --version`) and how you installed it;
- operating system and version; on Linux, desktop (GNOME, KDE…) and Wayland or X11 (`echo $XDG_SESSION_TYPE`);
- what you did, what you expected and what happened;
- output from running `flashprint` in a terminal, if any.

## Scrolling capture

**It asks which screen to share every time.** Your portal doesn't support remembering the choice (it needs xdg-desktop-portal 1.12+ with ScreenCast version 4). Pick the screen with your selection.

**"Share the screen that contains the selected area."** Another monitor was picked. The choice was forgotten; start the scrolling capture again and pick the right one.

**The frame turns orange ("Too fast").** Two consecutive pictures had nothing in common. Scroll back up a little until it continues, then scroll more slowly. Pages that animate while scrolling (parallax, autoplaying video) can also cause this.

**The panel and frame disappeared.** Clicking the page underneath gives it focus, and some desktops then raise it above Flash Print. Just scroll, without clicking. Press <kbd>Esc</kbd> or click the Flash Print panel to get back.

**Scrolling capture is slow on Wayland.** Flash Print was built without PipeWire headers or `libpipewire-0.3` isn't installed, so it falls back to one screenshot at a time. Install `libpipewire-0.3-0` (it's present on virtually every modern desktop) and, when building yourself, `libpipewire-0.3-dev`.

## Screen capture permission is always refused (GNOME/Wayland)

The desktop identifies apps by how they were started. Flash Print moves itself into its own systemd scope at start-up (`app-io.github.flashprint.FlashPrint-<pid>.scope`), so the permission belongs to Flash Print even when it's started from a terminal or an IDE, and clicking **Allow** removes an earlier refusal so the system asks again.

If it still refuses, check which app the permission is stored for:

```sh
gdbus call --session --dest org.freedesktop.impl.portal.PermissionStore \
  --object-path /org/freedesktop/impl/portal/PermissionStore \
  --method org.freedesktop.impl.portal.PermissionStore.Lookup screenshot screenshot
```

`'io.github.flashprint.FlashPrint': ['yes']` is what you want. To make the system ask again, remove the entry:

```sh
gdbus call --session --dest org.freedesktop.impl.portal.PermissionStore \
  --object-path /org/freedesktop/impl/portal/PermissionStore \
  --method org.freedesktop.impl.portal.PermissionStore.DeletePermission screenshot screenshot io.github.flashprint.FlashPrint
```

## Flash Print feels slow

- Make sure you run a **Release** build (installers and `./scripts/install.sh` are). Builds made with `-DCMAKE_BUILD_TYPE=Debug` are several times slower.
- On older computers, virtual machines or with graphics driver problems, turn on **Settings → General → Light rendering**.
- To see what the editor repaints, start it with `FP_DEBUG_PAINT=1 flashprint` from a terminal: moving the mouse should repaint only a small part of the screen.

