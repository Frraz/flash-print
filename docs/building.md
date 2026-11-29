# Building from source

## Requirements

- A C++20 compiler (GCC 11+, Clang 14+, MSVC 2022)
- CMake 3.21+ and Ninja (recommended)
- Qt **6.9 or newer**: Base, Declarative (Quick, QML, Controls, Dialogs, Shapes, Effects), Tools (LinguistTools), Wayland on Linux
- Linux, optional but recommended: PipeWire headers (`libpipewire-0.3-dev`) for smooth scrolling captures on Wayland. Only the headers are needed: the library is loaded at run time, and without it scrolling captures fall back to one screenshot at a time.

### Ubuntu 25.10+ / Debian 13+

```sh
sudo apt install build-essential cmake ninja-build libxcb1-dev libpipewire-0.3-dev \
  qt6-base-dev qt6-declarative-dev qt6-tools-dev qt6-l10n-tools qt6-wayland \
  qml6-module-qtquick qml6-module-qtquick-shapes qml6-module-qtquick-effects \
  qml6-module-qtquick-controls qml6-module-qtquick-templates qml6-module-qtquick-layouts \
  qml6-module-qtquick-dialogs qml6-module-qtquick-window qml6-module-qtqml-workerscript
```

### Fedora

```sh
sudo dnf install gcc-c++ cmake ninja-build libxcb-devel pipewire-devel \
  qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qttools-devel qt6-linguist qt6-qtwayland
```

### Arch Linux

```sh
sudo pacman -S --needed base-devel cmake ninja libxcb libpipewire qt6-base qt6-declarative qt6-tools qt6-wayland
```

### Windows and macOS

Install Qt 6.9+ with the [Qt Online Installer](https://www.qt.io/download-qt-installer-oss) or [aqtinstall](https://github.com/miurahr/aqtinstall), plus CMake and Ninja. On Windows, build from a *Developer PowerShell for VS 2022*.

## Build

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/flashprint
```

**Judge speed on a Release build.** Debug builds are unoptimised and several times slower. Release builds also use link-time optimisation and drop unused code when the compiler supports it.

Only one Flash Print runs per user: if an installed copy is in the tray, quit it first (`flashprint --quit`), otherwise launching your build just hands the request to the running one.

CMake options:

| Option | Default | |
| --- | --- | --- |
| `FLASHPRINT_BUILD_TESTS` | `ON` | Build the unit tests |
| `FLASHPRINT_REQUIRE_TRANSLATIONS` | `OFF` | Fail instead of warning when Qt LinguistTools is missing (used for releases) |
| `CMAKE_INSTALL_PREFIX` | `/usr/local` | Where `cmake --install` puts files |

## Install for your user (Linux)

```sh
./scripts/install.sh          # dependencies + build + install to ~/.local
SKIP_DEPS=1 ./scripts/install.sh   # skip the package-manager step
NO_LAUNCH=1 ./scripts/install.sh   # don't start Flash Print afterwards
./scripts/uninstall.sh
```

## Tests

```sh
ctest --test-dir build --output-on-failure
```

The tests cover selection geometry, rendering (resolution, transparency masks, fills, blur), hit-testing, tool options, the Line tool, toolbar layouts, the scrolling-capture stitcher (plain scrolling, sticky headers and footers, scrolling too fast, scrolling back up, repetitive content, size limits), file names, shortcut conversion and install detection. They run headless (`QT_QPA_PLATFORM=offscreen` is set automatically).

Before a release, a sanitizer build catches memory errors and undefined behaviour:

```sh
cmake -S . -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
cmake --build build-asan && ctest --test-dir build-asan --output-on-failure
```

## Screenshots without a display

The demo renderer draws the editor (over a realistic sample desktop), a scrolling capture or the Settings window into a PNG. `--frame` presents it as a product shot (gradient backdrop, rounded corners, soft shadow) and `--width` sets the final width; render at 2× for sharp images. This regenerates every image in the README and these docs:

```sh
export QT_QPA_PLATFORM=offscreen QT_SCALE_FACTOR=2
export XDG_CONFIG_HOME="$(mktemp -d)"   # default settings, not yours
F="./build/flashprint --demo-render"
$F docs/images/hero.png --frame --width 1800
$F docs/images/hero-pt-BR.png --frame --width 1800 --lang pt_BR
$F docs/images/editor-light.png --light --frame --width 1200
$F docs/images/tool-options.png --options --frame --width 1200
$F docs/images/scrolling-capture.png --scroll capture --frame --width 1200
$F docs/images/scrolling-capture-pt-BR.png --scroll capture --frame --width 1200 --lang pt_BR
$F docs/images/toolbar-settings.png --settings toolbar --frame --width 1200
$F docs/images/toolbar-settings-pt-BR.png --settings toolbar --frame --width 1200 --lang pt_BR
$F docs/images/settings.png --settings shortcuts --frame --width 1200
```

Other views: `--scroll result` (the finished long image), `--prompt` (permission window), `--settings <page key or index>`. Pass an image path after the output file to annotate your own screenshot instead of the sample desktop.

`QT_QUICK_BACKEND=software` renders the way *Light rendering* looks.

## Diagnostics

- `FP_DEBUG_PAINT=1 ./build/flashprint` logs the area the editor repaints on each frame. Hovering and drawing should touch only a small part of the screen.
- `QT_LOGGING_RULES="qt.qpa.*=true"` helps with Wayland and portal issues.

## Packages

```sh
cd build && cpack -G DEB                     # .deb (build with -DCMAKE_INSTALL_PREFIX=/usr)
packaging/linux/build-appimage.sh build      # AppImage (downloads linuxdeploy)
```

Windows and macOS installers are produced by the release workflow; see [Releasing](releasing.md).

## Icons

The logo is painted in code (`src/app/AppIcon.cpp`). After changing it, regenerate the platform icons:

```sh
QT_QPA_PLATFORM=offscreen ./build/flashprint --export-icons resources/icons
python3 scripts/make_icns.py
```

Also update `resources/io.github.flashprint.FlashPrint.svg` to match.
