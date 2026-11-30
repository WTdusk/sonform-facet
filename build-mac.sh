#!/usr/bin/env bash
# Build SONFORM Facet for macOS: AU (Logic Pro / GarageBand), VST3, and the standalone app.
#
#   ./build-mac.sh                 # Release, current architecture
#   UNIVERSAL=1 ./build-mac.sh     # Release, arm64 + x86_64
#   BUILD_DIR=build-xcode CONFIG=Debug ./build-mac.sh
set -euo pipefail
cd "$(dirname "$0")"

BUILD_DIR="${BUILD_DIR:-build-mac}"
CONFIG="${CONFIG:-Release}"
UNIVERSAL="${UNIVERSAL:-0}"

if ! command -v cmake >/dev/null 2>&1; then
    echo "error: CMake 3.22+ is required (brew install cmake)" >&2
    exit 1
fi
if ! xcode-select -p >/dev/null 2>&1; then
    echo "error: Xcode or the Command Line Tools are required (xcode-select --install)" >&2
    exit 1
fi

# Ninja keeps the build fast; fall back to Makefiles when it is not installed.
GENERATOR=(-G Ninja)
if ! command -v ninja >/dev/null 2>&1; then
    GENERATOR=()
fi

CMAKE_ARGS=(
    -DCMAKE_BUILD_TYPE="$CONFIG"
    -DCMAKE_C_COMPILER="$(xcrun -f clang)"
    -DCMAKE_CXX_COMPILER="$(xcrun -f clang++)"
)
if [ "$UNIVERSAL" = "1" ]; then
    CMAKE_ARGS+=(-DFACET_UNIVERSAL_BINARY=ON)
fi

JOBS="$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)"

echo "==> Configuring ($CONFIG, universal=$UNIVERSAL)"
cmake -S . -B "$BUILD_DIR" "${GENERATOR[@]}" "${CMAKE_ARGS[@]}"

echo "==> Building"
cmake --build "$BUILD_DIR" --target Facet_AU Facet_VST3 Facet_Standalone -j "$JOBS"

AU="$BUILD_DIR/Facet_artefacts/$CONFIG/AU/SONFORM Facet.component"
VST3="$BUILD_DIR/Facet_artefacts/$CONFIG/VST3/SONFORM Facet.vst3"
APP="$BUILD_DIR/Facet_artefacts/$CONFIG/Standalone/SONFORM Facet.app"

echo
echo "Artifacts:"
echo "  AU          $AU"
echo "  VST3        $VST3"
echo "  Standalone  $APP"
if [ -d "$AU" ]; then
    echo "  arch        $(lipo -archs "$AU/Contents/MacOS/SONFORM Facet")"
fi
echo
echo "Install for the current user:  ./install-mac.sh"
echo "Build a .pkg installer:        ./package-mac.sh"
