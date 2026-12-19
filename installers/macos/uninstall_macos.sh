#!/usr/bin/env bash
set -euo pipefail

sudo rm -rf "/Library/Audio/Plug-Ins/VST3/Evolution Poly.vst3"
sudo rm -rf "/Library/Audio/Plug-Ins/Components/Evolution Poly.component"
sudo rm -rf "/Applications/Evolution Poly.app"

sudo pkgutil --forget "digital.sfalabs.evolutionpoly.vst3"       2>/dev/null || true
sudo pkgutil --forget "digital.sfalabs.evolutionpoly.au"         2>/dev/null || true
sudo pkgutil --forget "digital.sfalabs.evolutionpoly.standalone" 2>/dev/null || true

echo "Evolution Poly uninstalled cleanly."
