#!/bin/bash
# Compile the Morse LED and BLE advertisement sketch.
# Same board profile as the keyboard: Pico W with IPv4 + Bluetooth.

set -euo pipefail
cd "$(dirname "$0")/.."

FQBN="rp2040:rp2040:rpipicow:ipbtstack=ipv4btcble"
mkdir -p build
arduino-cli compile --fqbn "$FQBN" --output-dir build hello_morse
echo
echo "Flash this file:"
echo "  $(pwd)/build/hello_morse.ino.uf2"
