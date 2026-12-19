#!/usr/bin/env bash
set -euo pipefail

BUILD_DIR="${1:-build/EvolutionPoly_artefacts/Release}"
ICON_SRC="${2:-assets/icons/evolution_poly.svg}"

VST3_DEST="$HOME/.vst3/Evolution Poly.vst3"
BIN_DEST="$HOME/.local/bin/evolution-poly"
ICON_DEST="$HOME/.local/share/icons/hicolor/scalable/apps/evolution-poly.svg"
DESKTOP_DEST="$HOME/.local/share/applications/evolution-poly.desktop"

mkdir -p "$HOME/.vst3" "$HOME/.local/bin" \
         "$HOME/.local/share/icons/hicolor/scalable/apps" \
         "$HOME/.local/share/applications"

echo "Installing VST3 to $VST3_DEST..."
rm -rf "$VST3_DEST"
cp -r "$BUILD_DIR/VST3/Evolution Poly.vst3" "$VST3_DEST"

echo "Installing Standalone to $BIN_DEST..."
install -m 755 "$BUILD_DIR/Standalone/Evolution Poly" "$BIN_DEST"

echo "Installing launch icon..."
install -m 644 "$ICON_SRC" "$ICON_DEST"

cat > "$DESKTOP_DEST" <<EOF
[Desktop Entry]
Name=Evolution Poly
Comment=Polyphonic Hybrid Synthesizer by Signal Forge Audio Labs
Exec=$BIN_DEST
Icon=evolution-poly
Terminal=false
Type=Application
Categories=AudioVideo;Audio;Music;Synthesizer;
StartupWMClass=Evolution Poly
EOF
chmod 644 "$DESKTOP_DEST"

command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$HOME/.local/share/applications" || true
command -v gtk-update-icon-cache   >/dev/null 2>&1 && gtk-update-icon-cache -f -t "$HOME/.local/share/icons/hicolor" || true

echo "Evolution Poly installed cleanly."
