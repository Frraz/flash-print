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
export EXTRA_PLATFORM_PLUGINS="libqwayland.so"
export EXTRA_QT_MODULES="waylandclient"
export LDAI_OUTPUT="FlashPrint-x86_64.AppImage"
export APPIMAGE_EXTRACT_AND_RUN=1

"$TOOLS/linuxdeploy-x86_64.AppImage" --appdir "$APPDIR" \
  --desktop-file "$APPDIR/usr/share/applications/io.github.flashprint.FlashPrint.desktop" \
  --icon-file "$ROOT/resources/icons/flashprint-256.png" --icon-filename io.github.flashprint.FlashPrint \
  --plugin qt --output appimage
echo "Built $LDAI_OUTPUT"
