#!/usr/bin/env bash
set -euo pipefail

rm -rf "$HOME/.vst3/Evolution Poly.vst3"
rm -f  "$HOME/.local/bin/evolution-poly"
rm -f  "$HOME/.local/share/icons/hicolor/scalable/apps/evolution-poly.svg"
rm -f  "$HOME/.local/share/applications/evolution-poly.desktop"

command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$HOME/.local/share/applications" || true
command -v gtk-update-icon-cache   >/dev/null 2>&1 && gtk-update-icon-cache -f -t "$HOME/.local/share/icons/hicolor" || true

echo "Evolution Poly uninstalled. (User presets in ~/Documents/Signal Forge Audio Labs were preserved.)"
