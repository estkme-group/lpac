#!/bin/bash
# This script is only for GitHub Actions use
set -euo pipefail

SCRIPT_DIR="$(dirname -- "${BASH_SOURCE[0]}")"

source "$SCRIPT_DIR/functions.sh"

export PRESET DESTDIR TEST_DRIVER RUN_TESTS
PRESET="${1:-}"
PRESET_FILE="$WORKSPACE/.github/CMakePresets.json"
DESTDIR="$(mktemp -d)"
TEST_DRIVER=0
RUN_TESTS=1
ARTIFACT="$WORKSPACE/build"

case "$PRESET" in
lpac)
    BUNDLE="lpac-$KERNEL-$MACHINE.zip"
    TEST_DRIVER=1
    ;;
lpac-with-*)
    TARGET="${PRESET##*-}"
    BUNDLE="lpac-$KERNEL-$MACHINE-with-$TARGET.zip"
    ;;
lpac-without-*)
    TARGET="${PRESET##*-}"
    BUNDLE="lpac-$KERNEL-$MACHINE-without-$TARGET.zip"
    ;;
lpac-windows-*)
    BUNDLE="$PRESET.zip"
    if [[ "$PRESET" == *mingw* ]]; then
        RUN_TESTS=0 # FIXME: no criterion package available for MinGW in Debian
    fi
    ;;
*)
    printf 'Usage: %s [configure preset]\n' "$0"
    cmake --presets-file "$PRESET_FILE" --list-presets=configure
    exit 1
    ;;
esac

BUILD="$WORKSPACE/cmake-build-ci/$PRESET"
mkdir -p "$ARTIFACT" "$BUILD"

cd "$WORKSPACE" || exit 1
cmake --presets-file "$PRESET_FILE" --preset "$PRESET"
cmake --build "$BUILD" --clean-first --target install --parallel

if [[ "$RUN_TESTS" == 1 ]]; then
    ctest --test-dir "$BUILD" --output-on-failure --parallel
fi

if [[ "$TEST_DRIVER" == 1 ]]; then
    test-driver-available # test driver loader works
fi

case "$PRESET" in
lpac-windows-x86_64*)
    copy-curl-win "$DESTDIR/executables/lib"
    ;;
lpac-windows-arm64*)
    copy-curl-woa "$DESTDIR/executables/lib"
    ;;
esac

copy-license "$DESTDIR/executables"
copy-usage "$DESTDIR/executables"
create-bundle "$ARTIFACT/$BUNDLE" "$DESTDIR/executables"
