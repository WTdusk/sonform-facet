#!/usr/bin/env bash
# Install the built plug-ins for the current user (no sudo needed):
#   ~/Library/Audio/Plug-Ins/Components/SONFORM Facet.component   -> Logic Pro, GarageBand, MainStage
#   ~/Library/Audio/Plug-Ins/VST3/SONFORM Facet.vst3              -> other VST3 hosts
#   ~/Applications/SONFORM Facet.app                             -> standalone
#
#   ./install-mac.sh            # from build-mac/
#   BUILD_DIR=build-xcode ./install-mac.sh
set -euo pipefail
cd "$(dirname "$0")"

BUILD_DIR="${BUILD_DIR:-build-mac}"
CONFIG="${CONFIG:-Release}"

AU="$BUILD_DIR/Facet_artefacts/$CONFIG/AU/SONFORM Facet.component"
VST3="$BUILD_DIR/Facet_artefacts/$CONFIG/VST3/SONFORM Facet.vst3"
APP="$BUILD_DIR/Facet_artefacts/$CONFIG/Standalone/SONFORM Facet.app"

if [ ! -d "$AU" ]; then
    echo "error: $AU not found — run ./build-mac.sh first" >&2
    exit 1
fi

AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
APP_DIR="$HOME/Applications"
mkdir -p "$AU_DIR" "$VST3_DIR" "$APP_DIR"

echo "==> Installing AU"
rm -rf "$AU_DIR/SONFORM Facet.component"
cp -R "$AU" "$AU_DIR/"

if [ -d "$VST3" ]; then
    echo "==> Installing VST3"
    rm -rf "$VST3_DIR/SONFORM Facet.vst3"
    cp -R "$VST3" "$VST3_DIR/"
fi

if [ -d "$APP" ]; then
    echo "==> Installing standalone"
    rm -rf "$APP_DIR/SONFORM Facet.app"
    cp -R "$APP" "$APP_DIR/"
fi

# Make the freshly copied bundle visible to the AudioComponent registry right away.
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo
echo "Installed:"
echo "  $AU_DIR/SONFORM Facet.component"
[ -d "$VST3_DIR/SONFORM Facet.vst3" ] && echo "  $VST3_DIR/SONFORM Facet.vst3"
[ -d "$APP_DIR/SONFORM Facet.app" ] && echo "  $APP_DIR/SONFORM Facet.app"
echo
echo "In Logic Pro: new Software Instrument track -> Instrument slot -> AU Instruments -> WTdusk -> SONFORM: Facet"
echo "Verify from the terminal:  auval -v aumu Tfac Hpmd"
