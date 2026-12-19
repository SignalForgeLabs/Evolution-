#!/usr/bin/env bash
set -euo pipefail

VERSION="1.0.0"
BUILD_DIR="build/EvolutionPoly_artefacts/Release"
STAGE_DIR="build/macos_pkg_stage"
OUT_DIR="dist/macos"

rm -rf "$STAGE_DIR"
mkdir -p "$STAGE_DIR/vst3" "$STAGE_DIR/au" "$STAGE_DIR/app" "$OUT_DIR"

cp -R "$BUILD_DIR/VST3/Evolution Poly.vst3"      "$STAGE_DIR/vst3/"
cp -R "$BUILD_DIR/AU/Evolution Poly.component"   "$STAGE_DIR/au/"
cp -R "$BUILD_DIR/Standalone/Evolution Poly.app" "$STAGE_DIR/app/"

pkgbuild --root "$STAGE_DIR/vst3" --identifier "digital.sfalabs.evolutionpoly.vst3" \
         --version "$VERSION" --install-location "/Library/Audio/Plug-Ins/VST3" \
         "$STAGE_DIR/EvolutionPoly_VST3.pkg"

pkgbuild --root "$STAGE_DIR/au"   --identifier "digital.sfalabs.evolutionpoly.au" \
         --version "$VERSION" --install-location "/Library/Audio/Plug-Ins/Components" \
         "$STAGE_DIR/EvolutionPoly_AU.pkg"

pkgbuild --root "$STAGE_DIR/app"  --identifier "digital.sfalabs.evolutionpoly.standalone" \
         --version "$VERSION" --install-location "/Applications" \
         "$STAGE_DIR/EvolutionPoly_Standalone.pkg"

productbuild --package "$STAGE_DIR/EvolutionPoly_VST3.pkg" \
             --package "$STAGE_DIR/EvolutionPoly_AU.pkg" \
             --package "$STAGE_DIR/EvolutionPoly_Standalone.pkg" \
             "$OUT_DIR/Evolution_Poly_v${VERSION}_macOS.pkg"

echo "Built $OUT_DIR/Evolution_Poly_v${VERSION}_macOS.pkg"
