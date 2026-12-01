# Lab manual: poem on a Raspberry Pi Pico W

This manual is the replication guide for the board programmed in this
project. It has two experiments and one exercise.

| Experiment | What the board does | Sketch |
|---|---|---|
| 1 | Blinks the poem in Morse on the green LED, and broadcasts the same text over Bluetooth Low Energy | `hello_morse/hello_morse.ino` |
| 2 | Becomes a wireless keyboard named **Pico Poem** and types the poem into the focused text field | `pico_poem_keyboard/pico_poem_keyboard.ino` |
| Exercise | Put a different poem in the keyboard sketch and flash it yourself | edit `POEM`, then run the scripts below |

Only one sketch is on the chip at a time. The keyboard sketch is the one
that was flashed last. Experiment 1 is still in this repository and can
be flashed again with the same tools.

The board used here is a Pico W, USB serial id `E6614864D38B2E36`,
Bluetooth address `28:CD:C1:07:A2:3F`.

## Aim

Program a Pico W from the command line, confirm the program over USB
serial, and deliver a poem either as Morse light plus a BLE advertisement
or as keystrokes from a Bluetooth keyboard.

## Equipment

- Raspberry Pi Pico W. The green LED is on the CYW43439 wireless chip.
  A sketch built for a plain Pico leaves that LED dark.
- USB cable that carries data.
- A computer with Bluetooth. These steps were run on Ubuntu.
- No extra Pico driver. Linux uses the in-kernel `cdc_acm` driver.

## Software used

| Piece | Version | Role |
|---|---|---|
| Arduino CLI | 1.6.0 | compile |
| Earle Philhower RP2040 core | 6.4.0 | Pico W compiler, KeyboardBT, picotool |
| picotool | 2.3.0, inside that core | write the UF2 |
| Python 3 with `pyserial` and `dbus` | distro packages | serial log and pairing |

Board option that must be set for both sketches: **Raspberry Pi Pico W**,
**IP/Bluetooth Stack → IPv4 + Bluetooth**. On the command line the FQBN is:

```text
rp2040:rp2040:rpipicow:ipbtstack=ipv4btcble
```

The default Pico W profile compiles with classic Bluetooth disabled, and
these sketches then fail to link.

## One-time computer setup

Install Arduino CLI if `arduino-cli version` fails:

```bash
mkdir -p "$HOME/.local/bin"
curl -fL -o /tmp/arduino-cli.tar.gz \
  https://downloads.arduino.cc/arduino-cli/arduino-cli_1.6.0_Linux_64bit.tar.gz
tar -C "$HOME/.local/bin" -xf /tmp/arduino-cli.tar.gz arduino-cli
export PATH="$HOME/.local/bin:$PATH"
```

Install the core once. The download is a few hundred megabytes.

```bash
arduino-cli config init
arduino-cli config add board_manager.additional_urls \
  https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
arduino-cli core update-index
arduino-cli core install rp2040:rp2040
```

The serial port is group `dialout`. Add yourself, then log out and back in:

```bash
sudo usermod -aG dialout "$USER"
```

Until that login takes effect:

```bash
sudo setfacl -m "u:${USER}:rw" /dev/ttyACM0
```

picotool also needs write access to the raw USB node while the chip is
in BOOTSEL. `scripts/flash_uf2.sh` prints the exact `setfacl` command
if it cannot write that node.

Python packages, if the scripts say a module is missing:

```bash
sudo apt-get install python3-serial python3-dbus python3-gi
```

Get this project:

```bash
git clone https://github.com/alanjolly/pico-poem-morse.git
cd pico-poem-morse
chmod +x scripts/*.sh scripts/*.py
```

## The poem

`Entangled` and `Silent` are two words. There is a space between them.

```text
Entangled Silent pairs in quantum haze
Particles bound in mystic ways
One observes, the other reacts
Over distances, no contracts
Kinetic dance of wave and form
You feel the link, so pure and warm
```

## Script reference

Run every script from the repository root, or call it as `scripts/...`.
The shell scripts `cd` to the repository themselves.

### `scripts/check_pico.sh`

Reads `lsusb` for vendor id `2e8a` and prints the mode.

| USB id | Meaning |
|---|---|
| `2e8a:0003` | ROM bootloader. A UF2 can be written. Drive name `RPI-RP2`. |
| `2e8a:f00a` | An Arduino-pico sketch is running. Serial name contains `Pico W`. |
| `2e8a:0005` | MicroPython. The 1200 baud reboot does nothing. Hold BOOTSEL. |

```bash
scripts/check_pico.sh
```

### `scripts/build_morse.sh`

Compiles Experiment 1. It calls:

```bash
arduino-cli compile \
  --fqbn rp2040:rp2040:rpipicow:ipbtstack=ipv4btcble \
  --output-dir build \
  hello_morse
```

The flashable file is `build/hello_morse.ino.uf2`. A successful build of
this sketch is about 460 KB (21 percent of flash).

### `scripts/build_keyboard.sh`

Compiles Experiment 2 the same way, from folder `pico_poem_keyboard`.
The flashable file is `build/pico_poem_keyboard.ino.uf2`. The build that
was flashed is 448912 bytes of program (21 percent) and 90320 bytes of
globals (34 percent).

### `scripts/flash_uf2.sh`

Writes one UF2 and reboots the chip into it.

```bash
scripts/flash_uf2.sh build/pico_poem_keyboard.ino.uf2
scripts/flash_uf2.sh build/hello_morse.ino.uf2
```

What it does, in order:

1. If a sketch is already running (`2e8a:f00a` and `/dev/ttyACM0`), it
   opens the port at 1200 baud and drops DTR. The Arduino-pico core treats
   that as "reboot to BOOTSEL".
2. It waits until `lsusb` shows `2e8a:0003`.
3. It finds picotool under `~/.arduino15/packages/rp2040/tools/`.
4. It runs `picotool load -x <uf2>`. `-x` verifies the write and starts
   the application. Success ends with
   `The device was rebooted to start the application.`

If the chip is running MicroPython, or the 1200 baud reboot does not
happen, unplug the board, hold the BOOTSEL button, plug it in, release
the button, and run the script again.

Copying the UF2 onto the `RPI-RP2` drive is not the method this project
uses. One copy reported success and left the drive unchanged. picotool
is the method that verified the write.

Do not reset the USB port with a port-power toggle if a flash looks
stuck. On this laptop that left the port unenumerated until the cable
was moved.

### `scripts/read_serial.py`

Opens `/dev/ttyACM0` at 115200 and prints lines for 20 seconds.

```bash
python3 scripts/read_serial.py
python3 scripts/read_serial.py /dev/ttyACM0 30
```

USB CDC drops bytes that were printed before the host opened the port.
A missing boot banner is not a failed boot. For the keyboard sketch,
wait and you should see `waiting for a Bluetooth connection` every
three seconds while it is advertising.

### `scripts/pair_keyboard.py`

Pairs the classic Bluetooth keyboard and connects the HID profile.
It is Experiment 2 only. Experiment 1 is an advertisement, not a keyboard,
and this script will not find it under the name `Pico Poem`.

```bash
rfkill unblock bluetooth
python3 scripts/pair_keyboard.py
python3 scripts/pair_keyboard.py --adapter hci0 --name "Pico Poem"
python3 scripts/pair_keyboard.py --repair
```

What it does:

1. Registers a BlueZ agent with capability `NoInputNoOutput` and makes
   it the default agent. The Pico has no display, so pairing is Just Works.
   The agent accepts a confirmation if BlueZ asks for one.
2. Turns the adapter on and sets it pairable. A laptop often leaves the
   adapter powered but not pairable, and pairing is then canceled.
3. With `--repair`, deletes any saved device of that name on that adapter.
4. Starts classic discovery and waits until a device name equals
   `Pico Poem`. This is a classic inquiry. `bluetoothctl scan le` is the
   Experiment 1 scan and will not show this keyboard the same way.
5. Marks the device trusted, calls `Pair` if it is not bonded, then
   `Connect` if it is not connected.

Click a text editor before the script pairs. The sketch waits two seconds
after the HID link opens, then types. If this chat box or a terminal has
the cursor, each line ends with Enter and is submitted as a command.

`--repair` is required after you flash the board again. The sketch does
not save the Bluetooth link key. The computer still has the old key, the
Pico has forgotten it, and the next connect fails with `Permission denied`.
Removing the bond and pairing again gives both sides a new key.

If `bluetoothctl list` shows more than one adapter, pass the built-in one.
On the laptop used here, `hci0` was the Intel AX201 (`B8:F7:75:AC:41:61`).
A second Realtek adapter appeared as `hci1` and is not the one that
paired the keyboard.

### `patches/hid-send-timeout.patch`

A one-function change to the core library
`libraries/HID_Bluetooth/src/PicoBluetoothHID.h`, applied on top of
core 6.4.0. Apply it once, from the core's `libraries` parent, before
compiling the keyboard:

```bash
CORE="$HOME/.arduino15/packages/rp2040/hardware/rp2040/6.4.0"
patch -p1 -d "$CORE" < patches/hid-send-timeout.patch
```

`KeyboardBT.print` calls `PicoBluetoothHID.send`. In 6.4.0 that function
takes the CYW43 lock and, while still holding it, asks the controller
whether it can send. It then spins with the lock released only after that
call returns. If the "can send" event never arrives, the spin never ends.
`loop()` stops, the serial heartbeat stops, and the LED freezes. The host
can show the HID device as connected and still receive no keys.

The patch copies the 8-byte keyboard report into a small buffer, drops
the lock, then requests the event. If the event has not arrived in
300 ms it returns failure. The sketch prints `key dropped` and continues
with the next character instead of hanging.

Recompiling after `arduino-cli core update` overwrites this file. Apply
the patch again if the keyboard connects and then goes silent.

### `main.py`

An earlier MicroPython program that would blink the word HELLO. It was
never uploaded. The board was running MicroPython when this project
started, and the REPL timed out on USB control transfers. Do not use
`main.py` for either experiment. The first Arduino flash has to be done
with the BOOTSEL button, because MicroPython ignores 1200 baud.

### `hello_morse/hello_morse.ino`

Experiment 1 firmware. The functions are:

| Piece | Role |
|---|---|
| `MESSAGE` | Uppercase poem the LED blinks, including the comma. |
| `BROADCAST` | Mixed-case poem for BLE. A line break is ` / `. |
| `morseFor()` | ITU Morse. A comma is `--..--`. |
| `playMessage()` | Walks `MESSAGE` and drives `LED_BUILTIN`. |
| `publishName()` | Puts a 23-character slice plus a two-digit index into the BLE name. |
| `poemText` | The full broadcast string on a GATT characteristic. |
| `waitMs()` | Sleeps in short steps so the advertisement can change about every 1.2 s while a long Morse gap is still running. |

Timing, in units of 200 ms: dot 1, dash 3, gap inside a letter 1, gap
between letters 3, gap between words 7, gap between lines 14. One pass
is about 5 minutes 40 seconds, then it repeats. Startup turns the LED on
for one second.

BLE service `8c1f0001-1b2a-4c3d-9e5f-6a7b8c9d0e01`, characteristic
`8c1f0002-1b2a-4c3d-9e5f-6a7b8c9d0e01`, read with no security. The
advertisement is text in the device name. It is not audio. The Pico W
cannot transmit an open headphone stream.

### `pico_poem_keyboard/pico_poem_keyboard.ino`

Experiment 2 firmware. The pieces are:

| Piece | Role |
|---|---|
| `POEM` | The characters that are typed. `\n` is Enter. A blank line in the source is an extra Enter. |
| `KeyboardBT.begin("Pico Poem")` | Bluetooth name and HID keyboard. |
| `typePoem()` | Waits 2 s, then sends each character with `KeyboardBT.write`. |
| `loop()` | On the rising edge of "a host is connected", calls `typePoem()` once. |
| `BOOTSEL` | While the host is still connected, the BOOTSEL button types the poem again. |
| LED | Blinks about every 400 ms while waiting. Solid while typing. Off after typing, until the host disconnects. |
| Serial | `waiting for a Bluetooth connection` every 3 s while advertising. `host connected`, `typing poem`, then `typed poem chars=N`. |

`KeyboardBT.write` presses a key, waits 10 ms, releases it, and waits
10 ms. A poem of this length takes a few seconds. The layout is US
English. A character the layout does not have is skipped and the serial
log says `key dropped`.

## Experiment 1 procedure — Morse and BLE

1. `scripts/check_pico.sh`
2. `scripts/build_morse.sh`
3. `scripts/flash_uf2.sh build/hello_morse.ino.uf2`
4. `python3 scripts/read_serial.py /dev/ttyACM0 15`

Expected serial text includes lines such as:

```text
led Pico W
morse poem
ble 01 Entangled Silent pairs
line ENTANGLED SILENT PAIRS IN QUANTUM HAZE
```

`led Pico W` means the wireless LED was selected. `led Pico` would mean
the build fell back to GPIO 25, which does not light this board.

5. Unblock Bluetooth and scan low energy:

```bash
rfkill unblock bluetooth
bluetoothctl --timeout 25 scan le
```

The device name changes. Slices observed from this computer included
`07 Kinetic dance of wave a` and `08 nd form / You feel the`. The address
was `28:CD:C1:07:A2:3F`. nRF Connect on a phone shows the same name.
Reading the GATT characteristic above returns the whole poem. No PIN.

The green LED blinks the poem for one full pass, then starts again.
Word gaps are long. The one-second solid LED at boot is the quick check
that the lamp works.

## Experiment 2 procedure — wireless keyboard

Apply `patches/hid-send-timeout.patch` once, as shown in the script
reference, then:

1. `scripts/check_pico.sh`
2. `scripts/build_keyboard.sh`
3. `scripts/flash_uf2.sh build/pico_poem_keyboard.ino.uf2`
4. In another terminal, `python3 scripts/read_serial.py /dev/ttyACM0 60`
5. Open a text editor and click in the document. Do this before pairing.
   Text Editor or a blank file is the right target. A chat box will send
   each line when the sketch presses Enter.
6. `rfkill unblock bluetooth`
7. `python3 scripts/pair_keyboard.py`

Expected serial text:

```text
keyboard Pico Poem
waiting for a Bluetooth connection
host connected
typing poem
typed poem chars=202
```

This poem is 202 bytes, including the newline after each line and the blank line between verses. The editor shows:

```text
Entangled Silent pairs in quantum haze

Particles bound in mystic ways

One observes, the other reacts

Over distances, no contracts

Kinetic dance of wave and form

You feel the link, so pure and warm
```

There is a blank line between verses because `POEM` contains `\n\n`.

`bluetoothctl info 28:CD:C1:07:A2:3F` on this computer showed
`Paired: yes`, `Trusted: yes`, `Connected: yes`, icon `input-keyboard`,
and the HID UUID `00001124-0000-1000-8000-00805f9b34fb`.

Press BOOTSEL while the host is still connected to type the poem again.
You do not have to pair a second time for that.

## Exercise — load a different poem

The keyboard sketch reads only the `POEM` array. Change that array, compile,
and flash. Nothing else in the sketch has to change. The Bluetooth name
stays `Pico Poem` unless you also change the string in `KeyboardBT.begin`.

1. Open `pico_poem_keyboard/pico_poem_keyboard.ino`.
2. Replace the text inside `POEM`. Keep the C string rules:
   - each line is a quoted piece
   - end a visible line with `\n`
   - a quote character inside the poem is written `\"`
   - a backslash is written `\\`
   - do not put a real line break inside one pair of quotes

Example, a two-line replacement:

```cpp
const char POEM[] =
  "Replace these words with your own line\n"
  "\n"
  "And this is the second line\n";
```

3. Save the file.
4. Build and flash:

```bash
scripts/build_keyboard.sh
scripts/flash_uf2.sh build/pico_poem_keyboard.ino.uf2
```

5. Open the serial log, click in a text editor, and pair again with a
   new bond because flashing rebooted the chip:

```bash
python3 scripts/read_serial.py /dev/ttyACM0 60
python3 scripts/pair_keyboard.py --repair
```

6. The editor should show your lines, and the serial log should end with
   `typed poem chars=` followed by the number of bytes in `POEM` that
   were accepted. `\r` is skipped on purpose and is not counted.

To put the same new words on the Morse LED instead, edit `MESSAGE` and
`BROADCAST` in `hello_morse/hello_morse.ino`, then:

```bash
scripts/build_morse.sh
scripts/flash_uf2.sh build/hello_morse.ino.uf2
```

`MESSAGE` is the uppercase Morse text. `BROADCAST` is the BLE text, with
` / ` where you want the scanner to see a line break. Keep both in step
or the LED and the radio will tell different poems.

## Observations from the session that produced this manual

- The host was Ubuntu on a Lenovo IdeaPad Slim 3 15IAH8. The user was not
  in group `dialout`. An ACL on the current device node was used instead.
  The ACL disappears when the node is recreated after a reboot of the chip.
- The Intel AX201 Bluetooth radio had been soft-blocked with `rfkill`.
  `rfkill unblock bluetooth` was required before any scan.
- The first keyboard link paired, then the stock `send()` spun forever.
  Serial went quiet and no keys arrived. The patch in
  `patches/hid-send-timeout.patch` is what made the following attempt type.
- After that patch, the six lines appeared in the focused window. Because
  that window was a chat box, each Enter submitted one line as a message.
  The last line received was `You feel the link, so pure and warm`.
- A reconnect that reused the old bond failed with
  `profiles/input/device.c: control_connect_cb() Permission denied`.
  `--repair` (remove device, discover, pair) succeeded.
- Classic discovery (`bluetoothctl scan on` or `hcitool scan`) sees
  `Pico Poem`. A BLE-only scan is for Experiment 1.
- `bluetoothctl` must be left running long enough to accept pairing.
  A one-shot command that exits immediately can cancel authentication
  (`org.bluez.Error.AuthenticationCanceled`). `pair_keyboard.py` stays
  up until `Pair` returns.
- Stopping discovery before `Pair` avoids
  `error updating services: Operation already in progress`.

## Faults and what to do

| What you see | What it means | What to do |
|---|---|---|
| `lsusb` has no `2e8a` | Cable or port has no data | Try another cable and port. Do not power-cycle the USB controller. |
| LED never lights, serial shows Morse | Built for a plain Pico | Rebuild with `rpipicow` in the FQBN. |
| Compile error about `ENABLE_CLASSIC` | Bluetooth stack not selected | Use the FQBN in this manual. |
| picotool: unable to connect | No write access, or not in BOOTSEL | `scripts/check_pico.sh`, then the `setfacl` command the flash script prints. |
| Serial stays empty | Port opened too late, or the sketch is hung | Wait 4 seconds. Heartbeat means it is advertising. Silence while `Connected: yes` after a stock library build means apply the HID patch and flash again. |
| `Device not available` or pair canceled | Adapter not pairable, or discovery cache was empty | `pair_keyboard.py` turns pairable on and scans first. |
| Connected, no characters | Cursor was not in a text field, or `send()` hung | Click the editor, press BOOTSEL. If serial is silent, apply the patch. |
| `Permission denied` on connect | Computer kept a link key the Pico forgot | `python3 scripts/pair_keyboard.py --repair` |
| Poem lands in the wrong window | HID keystrokes go to the focused window | Click the target, then press BOOTSEL. |
| `key dropped` in the serial log | Character is outside the US HID layout | Rephrase that character, or expect it to be skipped. |

## Files

| Path | What it is |
|---|---|
| `LAB_MANUAL.md` | This manual |
| `README.md` | Short project page for the Morse experiment |
| `hello_morse/hello_morse.ino` | Experiment 1 source |
| `pico_poem_keyboard/pico_poem_keyboard.ino` | Experiment 2 source |
| `build/hello_morse.ino.uf2` | Experiment 1 image that was flashed |
| `build/pico_poem_keyboard.ino.uf2` | Experiment 2 image that was flashed |
| `scripts/check_pico.sh` | Identify the USB mode |
| `scripts/build_morse.sh` | Compile Experiment 1 |
| `scripts/build_keyboard.sh` | Compile Experiment 2 |
| `scripts/flash_uf2.sh` | Write a UF2 with picotool |
| `scripts/read_serial.py` | Print the USB serial log |
| `scripts/pair_keyboard.py` | Pair and connect the keyboard |
| `patches/hid-send-timeout.patch` | Required core patch for Experiment 2 |
| `main.py` | Unused MicroPython HELLO blink |
