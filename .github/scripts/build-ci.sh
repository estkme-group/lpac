#!/bin/bash
# This script is only for GitHub Actions use
set -euo pipefail

SCRIPT_DIR="$(dirname -- "${BASH_SOURCE[0]}")"

source "$SCRIPT_DIR/functions.sh"

PKGDIR="$(mktemp -d)"
ARTIFACT="$WORKSPACE/build"

mkdir -p "$ARTIFACT"

PRESET="${1:-}"
TEST_DRIVER=0
RUN_TESTS=1

IFS='-' read -ra PRESET_PARTS <<< "$PRESET"

case "$PRESET" in
lpac)
    BUNDLE="lpac-$KERNEL-$MACHINE.zip"
    TEST_DRIVER=1
    ;;
lpac-with-*|lpac-without-*)
    BUNDLE="lpac-$KERNEL-$MACHINE-${PRESET_PARTS[-2]}-${PRESET_PARTS[-1]}.zip"
    ;;
lpac-windows-*)
    BUNDLE="$PRESET.zip"
    COPY_CURL=win
    if [[ "${PRESET_PARTS[-2]}" == "arm64" ]]; then
        COPY_CURL=woa
    fi
    if [[ "${PRESET_PARTS[-1]}" == "mingw" ]]; then
        RUN_TESTS=0 # FIXME: no criterion package available for MinGW in Debian
    fi
    ;;
*)
    echo "Usage: $0 {lpac,lpac-without-lto,lpac-with-qmi,lpac-with-gbinder,lpac-windows-x86_64-mingw,lpac-windows-arm64-mingw,lpac-windows-arm64-zig}"
    exit 1
    ;;
esac

BUILD="$WORKSPACE/cmake-build-ci/$PRESET"

cd "$WORKSPACE" || exit 1
cmake --preset "$PRESET"
cmake --build --preset "$PRESET" --parallel

if [[ "$RUN_TESTS" == 1 ]]; then
    ctest --preset "$PRESET" --parallel
fi

DESTDIR="$PKGDIR" cmake --install "$BUILD"

if [[ "$TEST_DRIVER" == 1 ]]; then
    test-driver-available # test driver loader works
fi

if [[ "${COPY_CURL:-}" == win ]]; then
    copy-curl-win "$PKGDIR/executables/lib"
elif [[ "${COPY_CURL:-}" == woa ]]; then
    copy-curl-woa "$PKGDIR/executables/lib"
fi

copy-license "$PKGDIR/executables"
copy-usage "$PKGDIR/executables"
create-bundle "$ARTIFACT/$BUNDLE" "$PKGDIR/executables"
