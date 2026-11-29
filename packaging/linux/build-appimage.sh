#!/usr/bin/env bash
# Builds FlashPrint-x86_64.AppImage from a release build directory.
# Usage: packaging/linux/build-appimage.sh <build-dir>   (Qt's qmake must be on PATH)
set -euo pipefail

BUILD_DIR="${1:-build-release}"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
APPDIR="$ROOT/AppDir"
TOOLS="$ROOT/.appimage-tools"

mkdir -p "$TOOLS"
fetch() { [[ -f "$TOOLS/$1" ]] || curl -fsSL -o "$TOOLS/$1" "$2"; chmod +x "$TOOLS/$1"; }
fetch linuxdeploy-x86_64.AppImage \
  https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage
fetch linuxdeploy-plugin-qt-x86_64.AppImage \
  https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage

rm -rf "$APPDIR"
DESTDIR="$APPDIR" cmake --install "$BUILD_DIR" --prefix /usr

export QML_SOURCES_PATHS="$ROOT/qml"

# Wayland platform plugin names differ between Qt versions
# (6.9: libqwayland-generic.so + libqwayland-egl.so, 6.10+: libqwayland.so),
# so bundle whichever ones this Qt actually ships.
QMAKE_BIN="${QMAKE:-$(command -v qmake6 || command -v qmake || true)}"
if [[ -z "$QMAKE_BIN" ]]; then
    echo "qmake not found: put Qt's bin directory on PATH" >&2
    exit 1
fi
export QMAKE="$QMAKE_BIN"
PLATFORMS_DIR="$("$QMAKE_BIN" -query QT_INSTALL_PLUGINS)/platforms"
wayland_plugins=()
for candidate in libqwayland.so libqwayland-generic.so libqwayland-egl.so; do
    [[ -f "$PLATFORMS_DIR/$candidate" ]] && wayland_plugins+=("$candidate")
done
if (( ${#wayland_plugins[@]} )); then
    EXTRA_PLATFORM_PLUGINS="$(IFS=';'; echo "${wayland_plugins[*]}")"
    export EXTRA_PLATFORM_PLUGINS
    export EXTRA_QT_MODULES="waylandclient"
    echo "Bundling Wayland platform plugins: $EXTRA_PLATFORM_PLUGINS"
else
    # Still works on Wayland desktops through XWayland; capture uses the portal either way.
    echo "warning: no Qt Wayland platform plugin in $PLATFORMS_DIR, the AppImage will use XWayland" >&2
fi
export LDAI_OUTPUT="FlashPrint-x86_64.AppImage"
export APPIMAGE_EXTRACT_AND_RUN=1

LINUXDEPLOY=("$TOOLS/linuxdeploy-x86_64.AppImage" --appdir "$APPDIR"
  --desktop-file "$APPDIR/usr/share/applications/io.github.flashprint.FlashPrint.desktop"
  --icon-file "$ROOT/resources/icons/flashprint-256.png" --icon-filename io.github.flashprint.FlashPrint)

# 1) Deploy the app, Qt libraries, QML modules and plugins.
"${LINUXDEPLOY[@]}" --plugin qt

# 2) linuxdeploy-plugin-qt skips Wayland's graphics integration plugins; without
#    them Qt Quick can't create an OpenGL context on Wayland. Add them and their deps.
QT_PLUGINS_DIR="$("$QMAKE_BIN" -query QT_INSTALL_PLUGINS)"
extra_dirs=()
for dir in wayland-graphics-integration-client wayland-decoration-client wayland-shell-integration; do
    if [[ -d "$QT_PLUGINS_DIR/$dir" ]]; then
        mkdir -p "$APPDIR/usr/plugins/$dir"
        cp -n "$QT_PLUGINS_DIR/$dir"/*.so "$APPDIR/usr/plugins/$dir/"
        extra_dirs+=(--deploy-deps-only "$APPDIR/usr/plugins/$dir")
    fi
done

# 3) Resolve their dependencies and produce the AppImage.
"${LINUXDEPLOY[@]}" "${extra_dirs[@]}" --output appimage
echo "Built $LDAI_OUTPUT"
