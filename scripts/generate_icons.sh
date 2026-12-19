#!/usr/bin/env bash
set -euo pipefail

SVG_SRC="assets/evolution_poly_icon.svg"
if [[ ! -f "$SVG_SRC" && -f "assets/evoforge_icon.svg" ]]; then
    SVG_SRC="assets/evoforge_icon.svg"
fi
OUT_DIR="assets/icons"
ICONSET_DIR="$OUT_DIR/evolution_poly.iconset"

mkdir -p "$OUT_DIR" "$ICONSET_DIR"

if [[ ! -f "$SVG_SRC" ]]; then
    echo "Error: Master SVG not found at $SVG_SRC"
    exit 1
fi

render_png() {
    local size=$1
    local dest=$2
    if command -v rsvg-convert >/dev/null 2>&1; then
        rsvg-convert -w "$size" -h "$size" "$SVG_SRC" -o "$dest"
    elif command -v inkscape >/dev/null 2>&1; then
        inkscape "$SVG_SRC" --export-type=png --export-width="$size" --export-height="$size" --export-filename="$dest" >/dev/null 2>&1
    else
        magick -background none -density 384 "$SVG_SRC" -resize "${size}x${size}" "$dest"
    fi
}

echo "Rendering PNG sizes..."
for sz in 16 32 48 64 128 256 512 1024; do
    render_png "$sz" "$OUT_DIR/evolution_poly_${sz}.png"
done

# 1. Windows .ico (multi-resolution)
echo "Building Windows .ico..."
IM_CMD="magick"
if ! command -v magick >/dev/null 2>&1; then
    IM_CMD="convert"
fi
"$IM_CMD" "$OUT_DIR/evolution_poly_16.png" "$OUT_DIR/evolution_poly_32.png" \
          "$OUT_DIR/evolution_poly_48.png" "$OUT_DIR/evolution_poly_64.png" \
          "$OUT_DIR/evolution_poly_128.png" "$OUT_DIR/evolution_poly_256.png" \
          "$OUT_DIR/evolution_poly.ico"

# 2. macOS .icns
echo "Building macOS .icns..."
cp "$OUT_DIR/evolution_poly_16.png"   "$ICONSET_DIR/icon_16x16.png"
cp "$OUT_DIR/evolution_poly_32.png"   "$ICONSET_DIR/icon_16x16@2x.png"
cp "$OUT_DIR/evolution_poly_32.png"   "$ICONSET_DIR/icon_32x32.png"
cp "$OUT_DIR/evolution_poly_64.png"   "$ICONSET_DIR/icon_32x32@2x.png"
cp "$OUT_DIR/evolution_poly_128.png"  "$ICONSET_DIR/icon_128x128.png"
cp "$OUT_DIR/evolution_poly_256.png"  "$ICONSET_DIR/icon_128x128@2x.png"
cp "$OUT_DIR/evolution_poly_256.png"  "$ICONSET_DIR/icon_256x256.png"
cp "$OUT_DIR/evolution_poly_512.png"  "$ICONSET_DIR/icon_256x256@2x.png"
cp "$OUT_DIR/evolution_poly_512.png"  "$ICONSET_DIR/icon_512x512.png"
cp "$OUT_DIR/evolution_poly_1024.png" "$ICONSET_DIR/icon_512x512@2x.png"

if command -v iconutil >/dev/null 2>&1; then
    iconutil -c icns "$ICONSET_DIR" -o "$OUT_DIR/evolution_poly.icns"
elif command -v png2icns >/dev/null 2>&1; then
    png2icns "$OUT_DIR/evolution_poly.icns" "$OUT_DIR/evolution_poly_16.png" "$OUT_DIR/evolution_poly_32.png" \
             "$OUT_DIR/evolution_poly_128.png" "$OUT_DIR/evolution_poly_256.png" "$OUT_DIR/evolution_poly_512.png"
else
    echo "Warning: Neither iconutil (macOS) nor png2icns (Linux) found; skipping .icns."
fi

# 3. Linux scalable SVG copy
cp "$SVG_SRC" "$OUT_DIR/evolution_poly.svg"
echo "Done. Icons written to $OUT_DIR/"
