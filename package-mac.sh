#!/usr/bin/env bash
# Build a macOS installer package (.pkg) for SONFORM Facet.
#
#   ./package-mac.sh
#   CODESIGN_IDENTITY="Developer ID Application: Your Name (TEAMID)" ./package-mac.sh
#   CODESIGN_IDENTITY="..." NOTARY_PROFILE="facet-notary" ./package-mac.sh
#
# Without CODESIGN_IDENTITY the bundles are ad-hoc signed, which is fine for local use
# but will trigger Gatekeeper on other Macs. NOTARY_PROFILE refers to a keychain profile
# created with:  xcrun notarytool store-credentials facet-notary
set -euo pipefail
cd "$(dirname "$0")"

VERSION="${VERSION:-0.4.0}"
BUILD_DIR="${BUILD_DIR:-build-mac}"
CONFIG="${CONFIG:-Release}"
OUT_DIR="${OUT_DIR:-dist}"
SIGN_ID="${CODESIGN_IDENTITY:-}"

AU="$BUILD_DIR/Facet_artefacts/$CONFIG/AU/SONFORM Facet.component"
VST3="$BUILD_DIR/Facet_artefacts/$CONFIG/VST3/SONFORM Facet.vst3"
APP="$BUILD_DIR/Facet_artefacts/$CONFIG/Standalone/SONFORM Facet.app"

if [ ! -d "$AU" ]; then
    echo "error: $AU not found — run ./build-mac.sh first" >&2
    exit 1
fi

# Preflight: a distributable package needs a Developer ID Application certificate and a
# notarytool keychain profile. Ad-hoc signing only keeps the package usable on this Mac,
# because Gatekeeper rejects anything that is not notarized by Apple.
if [ -n "$SIGN_ID" ]; then
    if ! security find-identity -v -p codesigning | grep -qF "$SIGN_ID"; then
        echo "error: signing identity not found in the keychain: $SIGN_ID" >&2
        echo "       available identities:" >&2
        security find-identity -v -p codesigning | sed 's/^/         /' >&2
        exit 1
    fi
    case "$SIGN_ID" in
        "Developer ID Application"*) ;;
        *)
            echo "error: '$SIGN_ID' is not a Developer ID Application certificate." >&2
            echo "       Development certificates cannot be notarized or distributed." >&2
            echo "       Xcode > Settings > Accounts > Manage Certificates > + > Developer ID Application" >&2
            exit 1
            ;;
    esac
else
    echo "warning: CODESIGN_IDENTITY is not set — signing ad-hoc." >&2
    echo "         The package will install here, but other Macs will block it via Gatekeeper." >&2
fi

if [ -n "${NOTARY_PROFILE:-}" ]; then
    if [ -z "$SIGN_ID" ]; then
        echo "error: NOTARY_PROFILE requires a Developer ID Application signature." >&2
        exit 1
    fi
    if ! xcrun notarytool history --keychain-profile "$NOTARY_PROFILE" >/dev/null 2>&1; then
        echo "error: no notarytool credentials for profile '$NOTARY_PROFILE'." >&2
        echo "       create them once with:" >&2
        echo "       xcrun notarytool store-credentials \"$NOTARY_PROFILE\" \\" >&2
        echo "            --apple-id <your-apple-id> --team-id <TEAMID> --password <app-specific-password>" >&2
        exit 1
    fi
fi

rm -rf "$OUT_DIR"
mkdir -p "$OUT_DIR"

sign() {
    local target="$1"
    if [ -n "$SIGN_ID" ]; then
        codesign --force --deep --options runtime --timestamp --sign "$SIGN_ID" "$target"
    else
        codesign --force --deep --sign - "$target"
    fi
}

echo "==> Signing"
sign "$AU"
[ -d "$VST3" ] && sign "$VST3"
[ -d "$APP" ] && sign "$APP"

STAGE="$OUT_DIR/root"
mkdir -p "$STAGE/Library/Audio/Plug-Ins/Components" \
         "$STAGE/Library/Audio/Plug-Ins/VST3" \
         "$STAGE/Applications"

cp -R "$AU" "$STAGE/Library/Audio/Plug-Ins/Components/"
[ -d "$VST3" ] && cp -R "$VST3" "$STAGE/Library/Audio/Plug-Ins/VST3/"
[ -d "$APP" ] && cp -R "$APP" "$STAGE/Applications/"
cp LICENSE.md "$STAGE/Library/Audio/Plug-Ins/Components/SONFORM Facet.component/Contents/Resources/LICENSE.md" 2>/dev/null || true

PKG="$OUT_DIR/SONFORM-Facet-$VERSION-macOS.pkg"

echo "==> Building package"
pkgbuild --root "$STAGE" \
         --identifier com.sonform.facet.pkg \
         --version "$VERSION" \
         --install-location / \
         "$PKG"

if [ -n "${NOTARY_PROFILE:-}" ] && [ -n "$SIGN_ID" ]; then
    echo "==> Notarizing (this can take a few minutes)"
    xcrun notarytool submit "$PKG" --keychain-profile "$NOTARY_PROFILE" --wait
    xcrun stapler staple "$PKG"
fi

rm -rf "$STAGE"

echo
echo "Done: $PKG"
echo "Install with:  sudo installer -pkg \"$PKG\" -target /"
echo "Verify with:   auval -v aumu Tfac Hpmd"
