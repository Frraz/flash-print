#!/usr/bin/env bash
# Removes a Flash Print installation made by scripts/install.sh.
#   ./scripts/uninstall.sh                  remove everything, including settings
#   ./scripts/uninstall.sh --keep-settings  keep settings for a later reinstall
set -euo pipefail

cd "$(dirname "$0")/.."
PREFIX="${PREFIX:-$HOME/.local}"
BIN="$PREFIX/bin/flashprint"

if [[ -x "$BIN" ]]; then
    # Gives the screenshot keys back, removes autostart, settings (unless kept) and the files.
    "$BIN" --uninstall "$@" || true
fi

# Anything left from the build's install manifest.
if [[ -f build-release/install_manifest.txt ]]; then
    xargs -d '\n' rm -f < build-release/install_manifest.txt
fi
rm -f "$HOME/.config/autostart/io.github.flashprint.FlashPrint.desktop"

echo "Flash Print was removed."
