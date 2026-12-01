#!/usr/bin/env python3
"""Print the Pico's USB serial log.

Lines the sketch prints before this program opens the port are discarded
by the USB stack. Open the port before you pair if you need the boot banner.
Usage: scripts/read_serial.py [/dev/ttyACM0]
"""

import sys
import time

import serial

port = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyACM0"
seconds = float(sys.argv[2]) if len(sys.argv) > 2 else 20.0

ser = serial.Serial(port, 115200, timeout=0.4)
deadline = time.time() + seconds
buffer = b""
print(f"Reading {port} at 115200 for {seconds:.0f}s. Ctrl-C stops.")
try:
    while time.time() < deadline:
        buffer += ser.read(400)
        while b"\n" in buffer:
            line, buffer = buffer.split(b"\n", 1)
            print(line.decode("utf-8", "replace"))
finally:
    ser.close()
