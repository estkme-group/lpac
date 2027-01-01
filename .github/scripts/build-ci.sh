#!/bin/bash
# This script is only for GitHub Actions use
set -euo pipefail

SCRIPT_DIR="$(dirname -- "${BASH_SOURCE[0]}")"

source "$SCRIPT_DIR/functions.sh"

PKGDIR="$(mktemp -d)"
ARTIFACT="$WORKSPACE/build"

mkdir -p "$ARTIFACT"

case "${1:-}" in
lpac)
    PRESET=lpac
    BUNDLE="lpac-$KERNEL-$MACHINE.zip"
    TEST_DRIVER=1
    RUN_TESTS=1
    ;;
lpac-with-*)
    PRESET="$1"
    TARGET="${PRESET##*-}"
    BUNDLE="lpac-$KERNEL-$MACHINE-with-$TARGET.zip"
    RUN_TESTS=1
    ;;
lpac-without-*)
    PRESET="$1"
    TARGET="${PRESET##*-}"
    BUNDLE="lpac-$KERNEL-$MACHINE-without-$TARGET.zip"
    TEST_DRIVER=1
    RUN_TESTS=1
    ;;
lpac-windows-*)
    PRESET="$1"
    BUNDLE="$PRESET.zip"
    COPY_CURL=win
    RUN_TESTS=1
    if [[ "$PRESET" == *arm64* ]]; then
        COPY_CURL=woa
    fi
    if [[ "$PRESET" == *mingw* ]]; then
      RUN_TESTS=0 # FIXME: no criterion package available for MinGW in Debian
    fi
    ;;
*)
    echo "Usage: $0 {lpac,lpac-without-lto,lpac-with-qmi,lpac-with-gbinder,lpac-windows-x86_64-mingw,lpac-windows-arm64-mingw,lpac-windows-arm64-zig}"
    exit 1
    ;;
esac

BUILD="$WORKSPACE/cmake-build-ci/$PRESET"

cd "$WORKSPACE"
cmake --preset "$PRESET"
cmake --build --preset "$PRESET" --parallel

if [[ "${RUN_TESTS:-}" == 1 ]]; then
    ctest --preset "$PRESET" --parallel
fi

DESTDIR="$PKGDIR" cmake --install "$BUILD"

if [[ "${TEST_DRIVER:-}" == 1 ]]; then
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
