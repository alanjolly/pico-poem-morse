#!/bin/bash
# Compile the Bluetooth keyboard sketch.
# The FQBN turns on classic Bluetooth. Without ipbtstack=ipv4btcble the
# KeyboardBT library does not link.

set -euo pipefail
cd "$(dirname "$0")/.."

FQBN="rp2040:rp2040:rpipicow:ipbtstack=ipv4btcble"
mkdir -p build
arduino-cli compile --fqbn "$FQBN" --output-dir build pico_poem_keyboard
echo
echo "Flash this file:"
echo "  $(pwd)/build/pico_poem_keyboard.ino.uf2"
