#!/usr/bin/env bash
# Flash Print installer: installs build dependencies, compiles a release build
# and installs it for the current user in ~/.local (no root needed for that part).
set -euo pipefail

cd "$(dirname "$0")/.."
PREFIX="${PREFIX:-$HOME/.local}"
BUILD_DIR="build-release"

bold() { printf '\033[1m%s\033[0m\n' "$*"; }
info() { printf '  %s\n' "$*"; }

bold "⚡ Flash Print installer"

if [[ "${SKIP_DEPS:-0}" != "1" ]]; then
    bold "1/3  Installing build dependencies (asks for your password)"
    if command -v apt-get >/dev/null; then
        sudo apt-get update -qq
        sudo apt-get install -y build-essential cmake ninja-build libxcb1-dev libpipewire-0.3-dev \
            qt6-base-dev qt6-declarative-dev qt6-tools-dev qt6-l10n-tools qt6-wayland \
            qml6-module-qtquick qml6-module-qtquick-shapes qml6-module-qtquick-effects \
            qml6-module-qtquick-controls qml6-module-qtquick-templates qml6-module-qtquick-layouts \
            qml6-module-qtquick-dialogs qml6-module-qtquick-window qml6-module-qtqml-workerscript
    elif command -v dnf >/dev/null; then
        sudo dnf install -y gcc-c++ cmake ninja-build libxcb-devel pipewire-devel \
            qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qttools-devel qt6-linguist qt6-qtwayland
    elif command -v pacman >/dev/null; then
        sudo pacman -S --needed --noconfirm base-devel cmake ninja libxcb libpipewire \
            qt6-base qt6-declarative qt6-tools qt6-wayland
    else
        info "Unknown package manager. Install CMake, Ninja and Qt 6.9+ (Base, Declarative, Tools, Wayland) yourself,"
        info "then run again with SKIP_DEPS=1."
        exit 1
    fi
else
    bold "1/3  Skipping dependencies (SKIP_DEPS=1)"
fi

bold "2/3  Building"
cmake -S . -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PREFIX" \
      -DFLASHPRINT_BUILD_TESTS=OFF >/dev/null
cmake --build "$BUILD_DIR" --parallel

bold "3/3  Installing to $PREFIX"
flashprint_running=0
if command -v flashprint >/dev/null && flashprint --quit 2>/dev/null; then flashprint_running=1; fi
cmake --install "$BUILD_DIR" >/dev/null
command -v update-desktop-database >/dev/null && update-desktop-database -q "$PREFIX/share/applications" || true
command -v gtk-update-icon-cache >/dev/null && gtk-update-icon-cache -q -t "$PREFIX/share/icons/hicolor" || true

echo
bold "✓ Flash Print is installed."
case ":$PATH:" in
    *":$PREFIX/bin:"*) ;;
    *) info "Note: $PREFIX/bin is not in your PATH. Log out and back in, or add it to your shell profile." ;;
esac
info "Find it in your app menu, or run: flashprint"
info "Uninstall any time with: ./scripts/uninstall.sh"

if [[ "${NO_LAUNCH:-0}" != "1" ]]; then
    nohup "$PREFIX/bin/flashprint" >/dev/null 2>&1 &
    disown || true
    [[ $flashprint_running == 1 ]] && info "Restarted the running instance."
fi
