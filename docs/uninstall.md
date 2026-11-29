# Uninstalling

## From the app (all platforms)

Open **Settings → About → Uninstall Flash Print**. A confirmation explains what will happen; **Also delete my settings** is checked by default.

Flash Print then:

1. gives the screenshot keys back to the system (GNOME's own screenshot shortcuts are restored);
2. stops starting at login;
3. deletes its settings and cached data, if you kept the box checked;
4. removes the program, depending on how it was installed;
5. quits.

| Installed with | What step 4 does |
| --- | --- |
| `scripts/install.sh` (`~/.local`) | Deletes the program, menu entry, icon and metadata from `~/.local`. |
| `.deb` package | Runs `apt-get remove flashprint`; your system asks for your password. |
| AppImage | Deletes the `.AppImage` file. |
| Windows installer | Runs the Windows uninstaller, which also removes the Start menu entry and the *Apps* list entry. |
| macOS `.dmg` | Moves *Flash Print.app* to the Trash. |
| A build folder | Nothing; only settings and shortcuts are removed. |

Your screenshots are never touched.

**Reset settings** (next to Uninstall) restores every default and gives the keys back without removing the app.

## From the command line

```sh
flashprint --uninstall                 # everything, including settings
flashprint --uninstall --keep-settings # keep settings for a later reinstall
```

If you installed from source, `./scripts/uninstall.sh` does the same and also uses the build's install manifest.

## Using the system's own tools

| Platform | How |
| --- | --- |
| Ubuntu / Debian | `sudo apt remove flashprint` |
| Windows | **Settings → Apps → Installed apps → Flash Print → Uninstall** |
| macOS | Drag *Flash Print* from Applications to the Trash |

These remove the program only. Run `flashprint --remove-shortcuts` first on GNOME to give <kbd>Print Screen</kbd> back, or remove the leftovers manually:

## What Flash Print stores

| | Linux | Windows | macOS |
| --- | --- | --- | --- |
| Settings | `~/.config/FlashPrint/` | `HKCU\Software\FlashPrint` (registry) | `~/Library/Preferences/com.flashprint.flashprint.plist` |
| Start at login | `~/.config/autostart/io.github.flashprint.FlashPrint.desktop` | `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` → `FlashPrint` | `~/Library/LaunchAgents/io.github.flashprint.FlashPrint.plist` |
| Shortcuts (GNOME) | GNOME custom shortcuts named *Flash Print — …* | — | — |

Flash Print doesn't send data anywhere and has no account, analytics or update checks.
