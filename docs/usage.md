# Using Flash Print

- [Capture modes](#capture-modes)
- [Selecting](#selecting)
- [Annotating](#annotating)
- [Tool options](#tool-options)
- [Scrolling capture](#scrolling-capture)
- [Customizing the toolbar](#customizing-the-toolbar)
- [Copying and saving](#copying-and-saving)
- [From the command line](#from-the-command-line)

Flash Print runs in the background with an icon in the tray (menu bar on macOS). Click the icon to capture an area; right-click it for the menu.

## Capture modes

| Default shortcut | Mode | What happens |
| --- | --- | --- |
| <kbd>Print Screen</kbd> | **Select an area** | The screen freezes and darkens. Select a region, annotate it, then copy or save. |
| <kbd>Shift</kbd>+<kbd>Print Screen</kbd> | **Full screen** | The whole screen is captured at once, no editing. A small preview confirms it. |
| <kbd>Alt</kbd>+<kbd>Print Screen</kbd> | **A window** | On Wayland, your system's picker opens to choose a window. On X11 the editor opens and a click picks the window under the cursor. On Windows and macOS the editor opens so you can select the window's area (automatic window detection there is planned). |

What happens after a full-screen or window capture (copy, save to a folder, or both) is set in **Settings → Capture**. Shortcuts are set in **Settings → Shortcuts**.

## Selecting

When the screen freezes, everything outside your selection is darkened so you can see exactly what will be captured. A magnifier next to the cursor shows the pixels, their coordinates and color.

- **Drag** to select a rectangle. Hold <kbd>Shift</kbd> for a square.
- **Click** without dragging to select the window under the cursor (X11).
- <kbd>Ctrl</kbd>+<kbd>A</kbd> selects the whole screen.

Other region shapes can be added to the toolbar in **Settings → Toolbar** (they're hidden by default, so areas are rectangles):

| Shape | How |
| --- | --- |
| Rectangle | Drag. |
| Ellipse | Drag. <kbd>Shift</kbd> keeps it a circle. |
| Freehand | Drag around what you want. |
| Polygon | Click each corner; double-click, press <kbd>Enter</kbd> or click the first point to close. |

The selection stays editable: drag the round handles to resize, drag inside it to move it (with the **Move** tool), or use the arrow keys (<kbd>Shift</kbd> for 10 px, <kbd>Alt</kbd> to resize). The size label shows the result in real pixels.

Free-form selections are saved with a transparent background outside the shape.

## Annotating

Choose a tool in the toolbar (or press its letter) and draw inside the selection.

| Tool | Key | Notes |
| --- | --- | --- |
| Move & resize | <kbd>V</kbd> | Move or resize the selection and annotations. |
| Arrow | <kbd>A</kbd> | <kbd>Shift</kbd> snaps to 45°. |
| Line | <kbd>L</kbd> | Straight line. <kbd>Shift</kbd> snaps to 45°. |
| Text | <kbd>T</kbd> | Click and type. <kbd>Enter</kbd> finishes, <kbd>Shift</kbd>+<kbd>Enter</kbd> adds a line. |
| Rectangle | <kbd>R</kbd> | <kbd>Shift</kbd> for a square. |
| Ellipse | <kbd>E</kbd> | <kbd>Shift</kbd> for a circle. |
| Pen | <kbd>P</kbd> | Freehand line. |
| Highlighter | <kbd>H</kbd> | Translucent marker that doesn't hide the text under it. |
| Pixelate | <kbd>B</kbd> | Hides sensitive information. Uses the original pixels, so it can't be undone in the exported image. |
| Numbered step | <kbd>N</kbd> | Each click adds the next number. |

**Everything stays editable** until you copy or save:

- Click an annotation to select it; drag to move it; drag its handles to resize it.
- With an annotation selected, picking a color, size or option changes that annotation.
- Double-click a text (or click it with the Text tool) to change what it says.
- <kbd>Delete</kbd> removes the selected annotation. <kbd>Ctrl</kbd>+<kbd>Z</kbd> / <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>Z</kbd> undo and redo anything.

**Color and size.** The second bar shows the colors and a size chip. Click **+** for any custom color. Click the size chip for a slider and presets (stroke 1–40 px, text 8–200 px), or scroll over it to adjust by one.

## Tool options

**Double-click a tool** (or click **⋯** in the second bar) for its extra options. They apply to the selected annotation, and become the default for new ones.

| Tool | Options |
| --- | --- |
| Arrow | Heads (end, both, none) · shape (tapered or uniform) · shadow |
| Line | Dashed · shadow |
| Text | Style (outline, label, plain) · outline width · bold · italic · shadow |
| Rectangle | Fill (none, tint, solid) · corner radius · dashed · shadow |
| Ellipse | Fill · dashed · shadow |
| Pen | Smooth lines · shadow |
| Highlighter | Opacity · square tip |
| Pixelate | Effect (pixelate or blur) · strength |
| Numbered step | Outlined · shadow · restart numbering at 1 |

<p align="center"><img src="images/tool-options.png" width="640" alt="Options for the Rectangle tool"></p>

## Scrolling capture

Captures something longer than the screen (a web page, a chat, a document) by stitching it together while you scroll.

1. Select the area that scrolls (for example the page inside the browser, without the tabs).
2. Click **Scrolling capture** in the toolbar or press <kbd>S</kbd>.
3. The screen unfreezes and a frame stays around the area. **Scroll down with the mouse wheel**, without clicking: the panel next to it shows the image growing.
4. Press **Done** (<kbd>Enter</kbd>), then **Copy** (<kbd>Ctrl</kbd>+<kbd>C</kbd> / <kbd>Enter</kbd>) or **Save** (<kbd>Ctrl</kbd>+<kbd>S</kbd>). <kbd>Esc</kbd> goes back to the editor.

Tips:

- Scroll at a steady, moderate pace. If the frame turns orange (*Too fast*), scroll back up a little: it picks up again from where it matched.
- Fixed headers and footers (a site's menu bar, a chat's input box) are detected and appear only once.
- Scrolling back up is fine: nothing is added twice.
- The image stops growing at about 60,000 px tall (less for very wide areas, to keep memory in check).
- Annotations aren't carried over to the long image yet.

On **Wayland** the frames come from the system's screen sharing (the ScreenCast portal). The first time, GNOME and KDE ask which screen to share: pick the one with your selection. The choice is remembered, so later captures start straight away. While capturing, the desktop shows its usual "screen is being shared" indicator. Without PipeWire, Flash Print falls back to taking screenshots one after another, which works but needs slower scrolling.

## Customizing the toolbar

The toolbar starts small: Move, Arrow, Line, Pen, Text, Undo/Redo, Scrolling capture, Settings, Cancel, Save and Copy. Add or hide any button in **Settings → Toolbar**, or right-click the toolbar and choose **Customize toolbar…**. A preview shows the result as you go: **drag its buttons to change their order**. **Restore default** brings back the original buttons and order in one click; **Show all** adds everything.

Hidden tools keep their keyboard shortcuts. Copy or Save always stays, so there's always a way to get the image out.

## Copying and saving

| Action | Keys | Result |
| --- | --- | --- |
| Copy | <kbd>Ctrl</kbd>+<kbd>C</kbd> or <kbd>Enter</kbd> | Copies the image and closes. Paste it anywhere with <kbd>Ctrl</kbd>+<kbd>V</kbd>. |
| Save | <kbd>Ctrl</kbd>+<kbd>S</kbd> | Opens your system's Save dialog in the last folder you used, with a name like `FlashPrint 2026-11-28 19-08-33.png`. |
| Cancel | <kbd>Esc</kbd> | Steps back: deselects the annotation first, then closes. |

Images are saved at your screen's full resolution, so annotations stay sharp on HiDPI and 4K displays. PNG or JPG can be chosen in the dialog; the default and the file name pattern are in [Settings](settings.md).

## From the command line

```text
flashprint                     start in the tray (or capture, if already running)
flashprint --capture [mode]    capture now; mode: area (default), full, window
flashprint --settings          open Settings
flashprint --quit              quit the running instance
flashprint --remove-shortcuts  give the screenshot keys back to the desktop
flashprint --uninstall [--keep-settings]
flashprint --version
```

Commands sent while Flash Print is already running are handed to that instance, so they respond immediately.
