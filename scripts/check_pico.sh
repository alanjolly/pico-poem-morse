#!/bin/bash
# Show whether a Raspberry Pi Pico is plugged in, and which mode it is in.
# 2e8a:0003  BOOTSEL bootloader (ready to flash a UF2)
# 2e8a:f00a  Arduino sketch running (Pico W serial port)
# 2e8a:0005  MicroPython, which ignores the 1200 baud reboot

set -u
echo "USB devices from Raspberry Pi (vendor 2e8a):"
if ! lsusb -d 2e8a:; then
  echo "No Pico found. Use a data USB cable and try another port."
  exit 1
fi
echo
echo "Serial nodes:"
ls -l /dev/serial/by-id 2>/dev/null || echo "No /dev/serial/by-id node. The chip may be in BOOTSEL."
echo
if lsusb -d 2e8a:0003 >/dev/null; then
  echo "Mode: BOOTSEL. Flash with scripts/flash_uf2.sh."
elif lsusb -d 2e8a:f00a >/dev/null; then
  echo "Mode: Arduino application. Serial is usually /dev/ttyACM0 at 115200."
elif lsusb -d 2e8a:0005 >/dev/null; then
  echo "Mode: MicroPython. Hold BOOTSEL while plugging in before the first Arduino flash."
fi
