#!/bin/bash
# This script contains utility functions for building and bundling LPAC on GitHub Actions
set -euo pipefail

KERNEL="$(uname -s)"
MACHINE="$(uname -m)"

export KERNEL MACHINE

export WORKSPACE="${GITHUB_WORKSPACE:-$(pwd)}"
export CMAKE_PRESETS_FILE="$WORKSPACE/.github/CMakePresets.json"
export CMAKE_GENERATOR="Ninja"
export CMAKE_BUILD_PARALLEL_LEVEL="4"

case "$KERNEL" in
Linux)
    KERNEL="linux"
    CMAKE_BUILD_PARALLEL_LEVEL="$(nproc)"
    ;;
Darwin)
    KERNEL="darwin"
    MACHINE="universal"
    CMAKE_BUILD_PARALLEL_LEVEL="$(sysctl -n hw.ncpu)"
    ;;
esac

function copy-curl {
    local NAME="$1" OUTPUT="$2" SAVED_PATH
    SAVED_PATH="$(mktemp)"
    trap 'rm -rf '"$SAVED_PATH" RETURN
    wget -nv "https://curl.se/windows/latest.cgi?p=$NAME" -O "$SAVED_PATH"
    mkdir -p "$OUTPUT/LICENSES"
    unzip -p "$SAVED_PATH" "curl-*-mingw/bin/libcurl-*.dll" >"$OUTPUT/libcurl.dll"
    unzip -p "$SAVED_PATH" "curl-*-mingw/COPYING.txt" >"$OUTPUT/LICENSES/libcurl.txt"
}

function prepare-bundle {
    local PRESET="$1"
    local DESTDIR="$2"
    case "$PRESET" in
    *x86_64*)
        copy-curl "win64-mingw.zip" "$DESTDIR"
        ;;
    *arm64*)
        copy-curl "win64a-mingw.zip" "$DESTDIR"
        ;;
    esac
    # LICENSE files
    cp -R "$WORKSPACE/LICENSES" "$DESTDIR"
    cp "$WORKSPACE/REUSE.toml" "$DESTDIR/REUSE.toml"
    # README file
    cp "$WORKSPACE/docs/USAGE.md" "$DESTDIR/README.md"
}

function create-bundle {
    local BUNDLE_FILE="$1" INPUT_DIR="$2" SAVED_PATH
    SAVED_PATH="$(mktemp lpac.XXXXXX.zip)"
    pushd "$INPUT_DIR"
    find . -type f -print0 | sort -z | xargs -0 sha256sum >SHA256SUMS.txt
    zip -v -r9 "$SAVED_PATH" ./*
    popd
    mv "$SAVED_PATH" "$BUNDLE_FILE"
}
function test-driver-available {
    env LPAC_APDU=stdio LPAC_HTTP=stdio "$DESTDIR/lpac" driver list |
        jq --exit-status '.payload | [isempty(.LPAC_APDU), isempty(.LPAC_HTTP) | not] | all'
}

function cmake {
    if [[ "$*" =~ "--preset" || "$*" =~ "--list-presets" ]]; then
        env cmake "$@" --presets-file "$CMAKE_PRESETS_FILE"
    else
        env cmake "$@"
    fi
}

function preset-inherits-from {
    jq --arg name "$1" --arg inherit "$2" --exit-status \
        '.configurePresets[] | select(.name == $name and .inherits == $inherit)' \
        "$CMAKE_PRESETS_FILE" >/dev/null
}
