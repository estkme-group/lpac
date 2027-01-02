#!/usr/bin/env bash
# This script sets up the necessary dependencies for building with mingw-woarm64 on GitHub Runner
set -euo pipefail
BASE_URL="https://github.com/Windows-on-ARM-Experiments/mingw-woarm64-build"
FILENAME="aarch64-w64-mingw32-msvcrt-toolchain.tar.gz"
# FIXME: cannot upgrade to 2024-06-02 or newer due to compatibility issues
VERSION="2024-02-08"

SAVED_PATH="$(mktemp)"
SAVED_DIR="$(mktemp -d)"

trap 'rm -rf '"$SAVED_PATH" EXIT

wget -nv "$BASE_URL/releases/download/$VERSION/$FILENAME" -O "$SAVED_PATH"
tar -C "$SAVED_DIR" -xaf "$SAVED_PATH"

echo "$SAVED_DIR/bin" >>"$GITHUB_PATH"
