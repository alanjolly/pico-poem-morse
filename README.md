# Pico W poem in Morse, with a Bluetooth broadcast

The lab manual, the keyboard sketch, and the commands to flash either
program with a different poem are in [LAB_MANUAL.md](LAB_MANUAL.md).
The chip holds one sketch at a time. The keyboard sketch
`pico_poem_keyboard/pico_poem_keyboard.ino` is the one flashed last: the
board advertises as **Pico Poem** and types the poem into the focused
text field. This page is the Morse and BLE experiment. Both images are
in `build/`.

This is the project that was built and flashed onto a Raspberry Pi Pico W.
The onboard green LED blinks a poem in Morse code, and the same poem is
broadcast over Bluetooth Low Energy so a scanner can read it without pairing.

The board this was flashed to reports USB serial id `E6614864D38B2E36`.

## What the board does

- The green LED next to the USB connector blinks the poem in Morse.
- A dot is 200 ms. A dash is 600 ms. The gap inside a letter is 200 ms,
  between letters 600 ms, between words 1400 ms, and between lines 2800 ms.
- One full pass of the poem takes about 5 minutes 40 seconds, then it repeats.
- At startup the LED stays on for one second so you can see that it works.
- Bluetooth Low Energy advertisements carry the poem in the device name.
  A new slice is sent about every 1.2 seconds. Each slice is numbered,
  for example `01 Entangled Silent pairs`. A slash (`/`) is a line break.
- The full text is also available if you connect and read the open GATT
  characteristic. No PIN or pairing is required.

The poem, with `Entangled` and `Silent` as separate words:

```text
Entangled Silent pairs in quantum haze
Particles bound in mystic ways
One observes, the other reacts
Over distances, no contracts
Kinetic dance of wave and form
You feel the link, so pure and warm
```

Morse for the first line, with `/` between words and a comma encoded as `--..--`:

```text
. -. - .- -. --. .-.. . -.. / ... .. .-.. . -. - / .--. .- .. .-. ... / .. -. / --.- ..- .- -. - ..- -- / .... .- --.. .
```

This is text in the Bluetooth name, not sound in headphones. The Pico W
cannot transmit an open audio stream that earbuds can tune into.

## Hardware

- Raspberry Pi Pico W (RP2040 plus the CYW43439 wireless chip). The green
  LED is on that wireless chip, not on GPIO 25.
- A plain Pico uses GPIO 25 for the LED. This board is a Pico W, so a
  sketch built for the plain Pico leaves the LED dark even though the
  program is running. Build for the Pico W.
- USB cable that carries data, not charge-only.

## What you need on the computer

This was done on Ubuntu. The kernel already has the right USB driver.
No separate Pico driver download is required.

| Piece | Version used | Role |
|---|---|---|
| `cdc_acm` | in the Linux kernel | serial port `/dev/ttyACM0` when the sketch is running |
| Arduino CLI | 1.6.0 | compile and board-package install |
| Earle Philhower RP2040 core | 6.4.0 | Pico W compiler, libraries, and picotool |
| picotool | 2.3.0, shipped inside that core | write the UF2 while the chip is in BOOTSEL |

`picotool` from the core was at:

```text
~/.arduino15/packages/rp2040/tools/pqt-picotool/5.0.0-9576866/picotool
```

## 1. Allow your user to use the serial port

The Pico serial device is `/dev/ttyACM0`, group `dialout`. Add yourself
once, then log out and back in:

```bash
sudo usermod -aG dialout "$USER"
```

Until you log in again, a one-shot ACL also works. Replace the device
node if yours is not `ttyACM0`:

```bash
sudo setfacl -m "u:${USER}:rw" /dev/ttyACM0
```

`picotool` also needs write access to the raw USB node while the board
is in BOOTSEL, for example `/dev/bus/usb/003/032`. Find it with `lsusb`
and grant the same ACL:

```bash
lsusb -d 2e8a:
sudo setfacl -m "u:${USER}:rw" /dev/bus/usb/BUS/DEV
```

## 2. Install Arduino CLI

```bash
mkdir -p "$HOME/.local/bin"
curl -fL -o /tmp/arduino-cli.tar.gz \
  https://downloads.arduino.cc/arduino-cli/arduino-cli_1.6.0_Linux_64bit.tar.gz
tar -C "$HOME/.local/bin" -xf /tmp/arduino-cli.tar.gz arduino-cli
export PATH="$HOME/.local/bin:$PATH"
arduino-cli version
```

## 3. Install the Raspberry Pi Pico board package

```bash
arduino-cli config init
arduino-cli config add board_manager.additional_urls \
  https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
arduino-cli core update-index
arduino-cli core install rp2040:rp2040
```

That download is a few hundred megabytes. It includes the compiler and picotool.

## 4. Get this project

```bash
git clone https://github.com/alanjolly/pico-poem-morse.git
cd pico-poem-morse
```

The sketch must live in a folder of the same name:

```text
hello_morse/hello_morse.ino
```

`main.py` is an earlier MicroPython experiment. It is not what runs on
the board. See "What did not work" below.

## 5. Compile

Bluetooth has to be turned on in the board options, or the BLE library
refuses to compile. The menu name in the Arduino IDE is
**Tools → IP/Bluetooth Stack → IPv4 + Bluetooth**. On the command line
that option is part of the FQBN:

```bash
arduino-cli compile \
  --fqbn rp2040:rp2040:rpipicow:ipbtstack=ipv4btcble \
  --output-dir build \
  hello_morse
```

The file you flash is:

```text
build/hello_morse.ino.uf2
```

The build that was flashed uses about 460 KB of flash (21 percent).

In the Arduino IDE 2.x the same settings are:

- Board: **Raspberry Pi Pico W**
- IP/Bluetooth Stack: **IPv4 + Bluetooth**
- Sketch: `hello_morse.ino`
- Upload method can stay at the default UF2 / picotool method

## 6. Put the Pico in BOOTSEL and flash it

There are two ways into the ROM bootloader. Either one is enough.

**Button.** Unplug the board, hold BOOTSEL, plug it back in, release
BOOTSEL. A drive named `RPI-RP2` appears, and `lsusb` shows
`2e8a:0003 Raspberry Pi RP2 Boot`.

**1200 baud, only if an Arduino-pico sketch is already running.**
MicroPython does not reboot into BOOTSEL when you do this.

```bash
python3 - << 'PY'
import serial, time
ser = serial.Serial("/dev/ttyACM0", 9600, timeout=1, write_timeout=2, exclusive=True)
ser.dtr = True
time.sleep(0.1)
ser.dtr = False
ser.baudrate = 1200
time.sleep(0.1)
ser.close()
PY
```

Wait until `lsusb -d 2e8a:0003` shows the bootloader.

**Flash with picotool** (this is what was used after the first copy):

```bash
PICOTOOL="$HOME/.arduino15/packages/rp2040/tools/pqt-picotool/5.0.0-9576866/picotool"
# Grant USB access first if picotool says it cannot connect.
"$PICOTOOL" load -x build/hello_morse.ino.uf2
```

`-x` reboots into the new program after a verify. picotool prints
`The device was rebooted to start the application.`

**Or copy the UF2 onto the drive.** If the drive is mounted at
`/run/media/$USER/RPI-RP2`:

```bash
cp build/hello_morse.ino.uf2 /run/media/$USER/RPI-RP2/
sync
```

A valid UF2 makes the chip leave BOOTSEL by itself. If the file does
not appear on the drive, the copy did not land. Use picotool instead.
That happened once during this project: the copy command reported
success, the drive listing was still only `INDEX.HTM` and
`INFO_UF2.TXT`, and picotool was used to finish the write.

## 7. Check that it is running

The application USB id is `2e8a:f00a` and the product string is
`Raspberry Pi Pico W`. The serial port comes back as `/dev/ttyACM0`.

```bash
lsusb -d 2e8a:
python3 - << 'PY'
import serial, time
ser = serial.Serial("/dev/ttyACM0", 115200, timeout=0.4)
deadline = time.time() + 8
buf = b""
while time.time() < deadline:
    buf += ser.read(400)
ser.close()
print(buf.decode(errors="replace"))
PY
```

You should see lines like:

```text
led Pico W
morse poem
ble 01 Entangled Silent pairs
line ENTANGLED SILENT PAIRS IN QUANTUM HAZE
```

`led Pico W` means the wireless LED was selected. `led Pico` would mean
the program fell back to GPIO 25, which does not light this board.

The first line of Morse takes a while, so a late serial connection may
only show later `ble NN ...` lines and then `line PARTICLES BOUND IN MYSTIC WAYS`.

## 8. Read the Bluetooth broadcast

Turn Bluetooth on and scan. On this Ubuntu machine the radio was soft-blocked,
so it had to be unblocked first:

```bash
rfkill unblock bluetooth
bluetoothctl --timeout 20 scan le
```

The Pico shows up as a BLE device whose name changes. Slices seen on air
during the check included:

```text
07 Kinetic dance of wave a
08 nd form / You feel the
```

and the serial log at the same time was walking through:

```text
ble 01 Entangled Silent pairs
ble 02 in quantum haze / Parti
ble 03 cles bound in mystic wa
```

The address seen from this computer was `28:CD:C1:07:A2:3F`. A phone app
such as nRF Connect shows the same changing name. Connecting is optional.
If you do connect, read the characteristic:

- Service `8c1f0001-1b2a-4c3d-9e5f-6a7b8c9d0e01`
- Characteristic `8c1f0002-1b2a-4c3d-9e5f-6a7b8c9d0e01` (read, no security)

## Sketch map

`hello_morse/hello_morse.ino`

- `MESSAGE` is the uppercase text the LED blinks. Commas are included.
- `BROADCAST` is the mixed-case text sent over BLE. Line breaks are ` / `.
- `morseFor()` is the ITU alphabet plus comma `--..--`.
- `playMessage()` walks that text and drives `LED_BUILTIN`.
- On a Pico W build, `LED_BUILTIN` is the wireless-chip LED. The core
  detects a plain Pico and silently uses GPIO 25 instead.
- `publishName()` writes a 31-byte BLE advertising packet: flags, then
  the complete local name. Classic advertisements cannot hold the whole
  poem, so it is sliced into 23 characters plus a two-digit index.
- `poemText` holds the whole broadcast string for a connected reader.
- `waitMs()` slices long Morse gaps so the advertisement can advance
  about every 1.2 seconds while the LED is still blinking.

## What did not work, and why

These are the dead ends from the original session, so a retry does not
have to repeat them.

**MicroPython was already on the board.** It enumerated as
`2e8a:0005 MicroPython Board in FS mode` on `/dev/ttyACM0`. The first
program (`main.py` in this repo) blinks only the word HELLO. It was
never successfully copied. Opening the serial port stalled: USB control
requests such as setting DTR returned `ETIMEDOUT`, and writes to the
REPL hit a write timeout. A later USB port reset made the device drop
off the bus (`device descriptor read/64, error -71`) until it was
replugged. The in-kernel `cdc_acm` driver was already bound. Installing
another driver would not have fixed a device that does not complete
USB transfers.

**Arduino's normal upload from MicroPython also fails.** The uploader
opens the serial port at 1200 baud to ask the *current* sketch to reboot
into BOOTSEL. MicroPython ignores that. The button method is required
for the first Arduino flash.

**Copying a UF2 while the drive is mounted can miss.** Prefer picotool
`load -x` once the chip is in BOOTSEL and you can open the USB device.

**Building for "Raspberry Pi Pico" instead of "Pico W" runs but the LED
stays off.** Serial still prints Morse. GPIO 25 on a Pico W is part of
the wireless wiring, not the green LED. Rebuild with `rpipicow`.

**BLE code does not compile on the default Pico W profile.** The core
asserts `ENABLE_CLASSIC`. Select IPv4 + Bluetooth, or pass
`ipbtstack=ipv4btcble` in the FQBN.

## Files

| Path | What it is |
|---|---|
| `LAB_MANUAL.md` | Both experiments, every script, and how to load a new poem |
| `hello_morse/hello_morse.ino` | Morse and BLE program |
| `pico_poem_keyboard/pico_poem_keyboard.ino` | Bluetooth keyboard program |
| `build/hello_morse.ino.uf2` | Morse UF2 that was flashed |
| `build/pico_poem_keyboard.ino.uf2` | Keyboard UF2 that was flashed |
| `scripts/` | Check, build, flash, serial log, and pairing |
| `patches/hid-send-timeout.patch` | Core patch required by the keyboard |
| `main.py` | Unused MicroPython HELLO blink |
| `README.md` | This guide |
