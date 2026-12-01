#!/usr/bin/env python3
"""Pair the Pico Poem classic-Bluetooth keyboard and connect its HID profile.

The Pico types about two seconds after the HID link opens, into whatever
text field is focused. Click the editor before this script finishes pairing.

The sketch does not store the link key across a reboot. If a later connect
fails with "Permission denied", pair again so both sides make a new key:

    scripts/pair_keyboard.py --repair

Requires python3-dbus. Uses the first adapter unless you pass --adapter hci0.
"""

import argparse
import time

import dbus
import dbus.mainloop.glib
import dbus.service
from gi.repository import GLib

BLUEZ = "org.bluez"
AGENT_PATH = "/pico/poem/labagent"


def log(msg):
    print(msg, flush=True)


class Agent(dbus.service.Object):
    """Accept Just Works pairing. The Pico has no screen and no PIN pad."""

    @dbus.service.method("org.bluez.Agent1", in_signature="", out_signature="")
    def Release(self):
        log("agent released")

    @dbus.service.method("org.bluez.Agent1", in_signature="o", out_signature="s")
    def RequestPinCode(self, device):
        return "0000"

    @dbus.service.method("org.bluez.Agent1", in_signature="os", out_signature="")
    def DisplayPinCode(self, device, pincode):
        log(f"pin {pincode}")

    @dbus.service.method("org.bluez.Agent1", in_signature="o", out_signature="u")
    def RequestPasskey(self, device):
        return dbus.UInt32(0)

    @dbus.service.method("org.bluez.Agent1", in_signature="ouq", out_signature="")
    def DisplayPasskey(self, device, passkey, entered):
        log(f"passkey {passkey}")

    @dbus.service.method("org.bluez.Agent1", in_signature="ou", out_signature="")
    def RequestConfirmation(self, device, passkey):
        log(f"confirm {passkey}")

    @dbus.service.method("org.bluez.Agent1", in_signature="o", out_signature="")
    def RequestAuthorization(self, device):
        log("authorize")

    @dbus.service.method("org.bluez.Agent1", in_signature="os", out_signature="")
    def AuthorizeService(self, device, uuid):
        log(f"service {uuid}")

    @dbus.service.method("org.bluez.Agent1", in_signature="", out_signature="")
    def Cancel(self):
        log("agent cancel")


def prop(bus, path, iface, name):
    obj = bus.get_object(BLUEZ, path)
    props = dbus.Interface(obj, "org.freedesktop.DBus.Properties")
    return props.Get(iface, name)


def set_prop(bus, path, iface, name, value):
    obj = bus.get_object(BLUEZ, path)
    props = dbus.Interface(obj, "org.freedesktop.DBus.Properties")
    props.Set(iface, name, value)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--adapter", default="hci0", help="BlueZ adapter, usually hci0")
    parser.add_argument("--name", default="Pico Poem", help="Bluetooth name from KeyboardBT.begin")
    parser.add_argument("--repair", action="store_true", help="Delete the saved bond and pair again")
    args = parser.parse_args()

    dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)
    bus = dbus.SystemBus()
    adapter_path = f"/org/bluez/{args.adapter}"
    Agent(bus, AGENT_PATH)
    manager = dbus.Interface(bus.get_object(BLUEZ, "/org/bluez"), "org.bluez.AgentManager1")
    try:
        manager.UnregisterAgent(AGENT_PATH)
    except Exception:
        pass
    manager.RegisterAgent(AGENT_PATH, "NoInputNoOutput")
    manager.RequestDefaultAgent(AGENT_PATH)
    log("pairing agent is the default")

    set_prop(bus, adapter_path, "org.bluez.Adapter1", "Powered", dbus.Boolean(True))
    set_prop(bus, adapter_path, "org.bluez.Adapter1", "Pairable", dbus.Boolean(True))
    adapter = dbus.Interface(bus.get_object(BLUEZ, adapter_path), "org.bluez.Adapter1")

    managed = dbus.Interface(bus.get_object(BLUEZ, "/"), "org.freedesktop.DBus.ObjectManager")
    objects = managed.GetManagedObjects()
    for path, ifaces in objects.items():
        dev = ifaces.get("org.bluez.Device1")
        if not dev or not path.startswith(adapter_path + "/"):
            continue
        if str(dev.get("Name", "")) == args.name or str(dev.get("Alias", "")) == args.name:
            if args.repair or not bool(dev.get("Paired", False)):
                log(f"removing {path}")
                try:
                    adapter.RemoveDevice(path)
                except Exception as exc:
                    log(f"remove: {exc}")

    adapter.StartDiscovery()
    log(f"looking for {args.name}")
    found = None
    for _ in range(25):
        time.sleep(1)
        objects = managed.GetManagedObjects()
        for path, ifaces in objects.items():
            dev = ifaces.get("org.bluez.Device1")
            if not dev or not path.startswith(adapter_path + "/"):
                continue
            if str(dev.get("Name", "")) == args.name:
                found = path
                break
        if found:
            break
    try:
        adapter.StopDiscovery()
    except Exception as exc:
        log(f"stop discovery: {exc}")
    if not found:
        log("keyboard not found. The LED should be blinking, which means it is advertising.")
        return 1

    log(f"found {found}")
    set_prop(bus, found, "org.bluez.Device1", "Trusted", dbus.Boolean(True))
    device = dbus.Interface(bus.get_object(BLUEZ, found), "org.bluez.Device1")
    paired = bool(prop(bus, found, "org.bluez.Device1", "Paired"))
    if not paired:
        log("pairing")
        device.Pair()
        log("paired")
    connected = bool(prop(bus, found, "org.bluez.Device1", "Connected"))
    if not connected:
        log("connecting HID")
        device.Connect()
    log(f"connected={prop(bus, found, 'org.bluez.Device1', 'Connected')}")
    log("The poem is typed into the focused text field about two seconds after connect.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
