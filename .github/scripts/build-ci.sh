#!/bin/bash
# This script contains the build logic for building the project on GitHub Runner (Ubuntu 26.04)
set -euo pipefail

SCRIPT_DIR="$(dirname -- "${BASH_SOURCE[0]}")"

# shellcheck source=./functions.sh
source "$SCRIPT_DIR/functions.sh"

export PRESET BUNDLE DESTDIR TEST_DRIVER RUN_TESTS
PRESET="${1:-}"
DESTDIR="$(mktemp -d)"
TEST_DRIVER=0
RUN_TESTS=1
ARTIFACT="$WORKSPACE/build"

case "$PRESET" in
lpac | lpac-with-* | lpac-without-*)
    BUNDLE="${PRESET//lpac/lpac-$KERNEL-$MACHINE}.zip"
    if [[ "$PRESET" == lpac ]]; then
        TEST_DRIVER=1
    fi
    ;;
lpac-windows-*)
    BUNDLE="$PRESET.zip"
    if preset-inherits-from "$PRESET" mingw; then
        RUN_TESTS=0 # FIXME: no criterion package available for MinGW in Debian
    fi
    ;;
*)
    printf 'Usage: %s [configure preset]\n' "$0"
    cmake --list-presets=configure
    exit 1
    ;;
esac

BUILD="$WORKSPACE/cmake-build-ci/$PRESET"
rm -rf "${ARTIFACT:?}/$BUNDLE" "$BUILD"
mkdir -p "$ARTIFACT" "$BUILD"

cd "$WORKSPACE" || exit 1
cmake --preset "$PRESET"
cmake --build "$BUILD" --clean-first --target install --parallel

if [[ "$RUN_TESTS" == 1 ]]; then
    ctest --test-dir "$BUILD" --output-on-failure --parallel
fi

if [[ "$TEST_DRIVER" == 1 ]]; then
    test-driver-available # test driver loader works
fi

trap 'rm -rf '"$DESTDIR" EXIT
prepare-bundle "$PRESET" "$DESTDIR"
create-bundle "${ARTIFACT:?}/$BUNDLE" "$DESTDIR"
