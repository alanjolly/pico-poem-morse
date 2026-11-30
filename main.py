"""Blink HELLO in Morse code on the Raspberry Pi Pico onboard LED.

Timing follows international Morse:
a dot is one unit, a dash is three, symbols in a letter are
separated by one unit, letters by three, and the word repeats
after a seven-unit gap.
"""

import time

try:
    from machine import Pin
except ImportError:  # host-side checks import this file
    Pin = None

# Long enough to read by eye. One HELLO takes about 11 seconds.
UNIT_MS = 200

MORSE = {
    "H": "....",
    "E": ".",
    "L": ".-..",
    "O": "---",
}


def symbol_units(symbol):
    if symbol == ".":
        return 1
    if symbol == "-":
        return 3
    raise ValueError("not a dot or dash: " + repr(symbol))


def morse_events(message):
    """Return on/off durations, in units, for one pass of message.

    The pass ends with a 7-unit word gap so a loop stays readable.
    """
    events = []
    letters = list(message)
    for index, letter in enumerate(letters):
        try:
            code = MORSE[letter]
        except KeyError:
            raise ValueError("unsupported character: " + repr(letter))
        last_letter = index == len(letters) - 1
        for sym_index, symbol in enumerate(code):
            events.append(("on", symbol_units(symbol)))
            last_symbol = sym_index == len(code) - 1
            if last_symbol and last_letter:
                gap = 7
            elif last_symbol:
                gap = 3
            else:
                gap = 1
            events.append(("off", gap))
    return events


def open_led():
    """Onboard LED. The name "LED" works on Pico and Pico W."""
    try:
        return Pin("LED", Pin.OUT)
    except Exception as exc:
        board = ""
        try:
            import os

            board = os.uname().machine
        except Exception:
            pass
        # GPIO 25 is the LED on the original Pico only.
        if "W" in board:
            raise exc
        return Pin(25, Pin.OUT)


def play(led, message):
    for state, units in morse_events(message):
        led.value(1 if state == "on" else 0)
        time.sleep_ms(units * UNIT_MS)


def main():
    led = open_led()
    led.off()
    message = "HELLO"
    print("morse", message)
    while True:
        for letter in message:
            print(letter, MORSE[letter])
        play(led, message)


if __name__ == "__main__":
    main()
