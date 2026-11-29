# Building from source

## Requirements

- A C++20 compiler (GCC 11+, Clang 14+, MSVC 2022)
- CMake 3.21+ and Ninja (recommended)
- Qt **6.9 or newer**: Base, Declarative (Quick, QML, Controls, Dialogs, Shapes, Effects), Tools (LinguistTools), Wayland on Linux

### Ubuntu 25.10+ / Debian 13+

```sh
sudo apt install build-essential cmake ninja-build libxcb1-dev \
  qt6-base-dev qt6-declarative-dev qt6-tools-dev qt6-l10n-tools qt6-wayland \
  qml6-module-qtquick qml6-module-qtquick-shapes qml6-module-qtquick-effects \
  qml6-module-qtquick-controls qml6-module-qtquick-templates qml6-module-qtquick-layouts \
  qml6-module-qtquick-dialogs qml6-module-qtquick-window qml6-module-qtqml-workerscript
```

### Fedora

```sh
sudo dnf install gcc-c++ cmake ninja-build libxcb-devel \
  qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qttools-devel qt6-linguist qt6-qtwayland
```

### Arch Linux

```sh
sudo pacman -S --needed base-devel cmake ninja libxcb qt6-base qt6-declarative qt6-tools qt6-wayland
```

### Windows and macOS

Install Qt 6.9+ with the [Qt Online Installer](https://www.qt.io/download-qt-installer-oss) or [aqtinstall](https://github.com/miurahr/aqtinstall), plus CMake and Ninja. On Windows, build from a *Developer PowerShell for VS 2022*.

## Build

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/flashprint
```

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

The tests cover selection geometry, rendering (resolution, transparency masks, fills, blur), hit-testing, tool options, file names, shortcut conversion and install detection. They run headless (`QT_QPA_PLATFORM=offscreen` is set automatically).

## Screenshots without a display

The demo renderer draws the editor or the Settings window into a PNG; it's how the images in these docs are made:

```sh
export QT_QPA_PLATFORM=offscreen
./build/flashprint --demo-render docs/images/editor-dark.png
./build/flashprint --demo-render docs/images/editor-light.png --light
./build/flashprint --demo-render docs/images/tool-options.png --options
./build/flashprint --demo-render docs/images/settings.png --settings 1        # page 0–3
./build/flashprint --demo-render docs/images/editor-pt-BR.png --lang pt_BR
```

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
