#!/bin/bash
# Write a UF2 to the Pico with picotool, then reboot into the new program.
# Usage: scripts/flash_uf2.sh build/pico_poem_keyboard.ino.uf2
#
# If an Arduino-pico sketch is already running, this asks it to reboot into
# BOOTSEL by opening the serial port at 1200 baud. MicroPython ignores that.
# In that case, unplug the board, hold BOOTSEL, plug it in, and run this again.

set -euo pipefail
cd "$(dirname "$0")/.."

UF2="${1:-}"
if [[ -z "$UF2" || ! -f "$UF2" ]]; then
  echo "Usage: $0 path/to/firmware.uf2" >&2
  exit 1
fi

PICOTOOL="$(find "$HOME/.arduino15/packages/rp2040/tools" -type f -name picotool | head -n 1)"
if [[ -z "$PICOTOOL" ]]; then
  echo "picotool not found. Install the rp2040:rp2040 core first." >&2
  exit 1
fi

if lsusb -d 2e8a:f00a >/dev/null 2>&1 && [[ -e /dev/ttyACM0 ]]; then
  echo "Asking the running sketch to reboot into BOOTSEL."
  python3 - << 'PY'
import serial, time
ser = serial.Serial("/dev/ttyACM0", 1200, timeout=1)
time.sleep(0.2)
ser.dtr = False
ser.close()
PY
fi

echo "Waiting for the RP2 bootloader (2e8a:0003)."
for _ in $(seq 1 40); do
  if lsusb -d 2e8a:0003 >/dev/null 2>&1; then
    break
  fi
  sleep 0.25
done
if ! lsusb -d 2e8a:0003 >/dev/null 2>&1; then
  echo "Bootloader did not appear. Hold BOOTSEL while plugging the board in." >&2
  exit 1
fi

BUSDEV="$(lsusb -d 2e8a:0003 | awk '{print $2 "/" $4}' | tr -d ':' | head -n 1)"
USBNODE="/dev/bus/usb/${BUSDEV}"
echo "Bootloader USB node: $USBNODE"
if [[ ! -w "$USBNODE" ]]; then
  echo "This user cannot write $USBNODE." >&2
  echo "Run: sudo setfacl -m u:${USER}:rw $USBNODE" >&2
  exit 1
fi

"$PICOTOOL" load -x "$UF2"
echo "Flashed $UF2"
