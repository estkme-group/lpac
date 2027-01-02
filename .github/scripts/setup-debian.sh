#!/bin/bash
# This script sets up the necessary dependencies for building on GitHub Runner (Ubuntu 26.04)
set -euo pipefail

SCRIPT_DIR="$(dirname "${BASH_SOURCE[0]}")"

function apt() {
    sudo DEBIAN_PRIORITY=critical DEBIAN_FRONTEND=noninteractive \
        apt-get -qq -o=Dpkg::Use-Pty=0 "$@"
}

apt update
apt install -y build-essential libpcsclite-dev libcurl4-openssl-dev zip libcriterion-dev

case "${1:-}" in
lpac-with-qmi)
    # Requires Ubuntu 26.04 or newer
    apt install -y libqmi-glib-dev
    ;;
lpac-with-gbinder)
    # Requires Ubuntu 26.04 or newer
    curl -s https://repo.waydro.id | sudo bash -s resolute
    apt install -y libgbinder-dev libglib2.0-dev
    ;;
lpac-windows-x86_64-mingw)
    apt install -y gcc-mingw-w64 g++-mingw-w64
    ;;
lpac-windows-arm64-mingw)
    exec "$SCRIPT_DIR/setup-mingw-woarm64.sh"
    ;;
esac
