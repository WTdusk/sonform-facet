#!/usr/bin/env bash
# Bundle the .pkg and the first-launch instructions into a distributable .dmg.
#
#   ./make-dmg.sh
#   VERSION=0.4.1 ./make-dmg.sh
#
# Run ./package-mac.sh first (or ./package-mac.sh cert-profile for a notarized build).
set -euo pipefail
cd "$(dirname "$0")"

VERSION="${VERSION:-0.4.0}"
OUT_DIR="${OUT_DIR:-dist}"
PKG="$OUT_DIR/SONFORM-Facet-$VERSION-macOS.pkg"
NOTES="docs/install-macOS.txt"
DMG="$OUT_DIR/SONFORM-Facet-$VERSION-macOS.dmg"

if [ ! -f "$PKG" ]; then
    echo "error: $PKG not found — run ./package-mac.sh first" >&2
    exit 1
fi
if [ ! -f "$NOTES" ]; then
    echo "error: $NOTES not found" >&2
    exit 1
fi

STAGE="$OUT_DIR/dmg-stage"
rm -rf "$STAGE"
mkdir -p "$STAGE"
cp "$PKG" "$STAGE/"
cp "$NOTES" "$STAGE/安装说明.txt"

rm -f "$DMG"
hdiutil create -quiet \
    -volname "SONFORM Facet $VERSION" \
    -srcfolder "$STAGE" \
    -fs HFS+ \
    -format UDZO \
    "$DMG"

rm -rf "$STAGE"

echo "Done: $DMG  ($(du -h "$DMG" | cut -f1))"
echo "Contents:"
hdiutil imageinfo "$DMG" >/dev/null
echo "  $(basename "$PKG")"
echo "  安装说明.txt"
