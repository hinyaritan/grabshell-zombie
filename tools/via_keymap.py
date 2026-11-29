#!/usr/bin/env python3
# Copyright (c) 2026 hinyaritan
# SPDX-License-Identifier: GPL-3.0-or-later OR 0BSD
"""via_keymap.py — Read and write a VIA dynamic keymap over Raw HID.

Written from scratch for the GRAB-01 (VID 0x4567 / PID 0x8888), but the
VIA protocol parts are generic: any QMK keyboard with VIA enabled and a
Raw HID interface (Usage Page 0xFF60) should work with --vid/--pid.

Uses only the Python standard library and the Linux hidraw interface
(/dev/hidraw*), so there is nothing to install. Reading or writing the
keymap may require permission for the hidraw device node (udev rule or
sudo).

VIA protocol (version 12) commands used here:
    0x01  get protocol version
    0x11  get layer count
    0x12  get keymap buffer   (offset: u16 BE, size: u8, max 28 bytes)
    0x13  set keymap buffer   (same framing)

The keymap buffer is layers * rows * cols big-endian uint16 keycodes,
row-major within each layer. For the GRAB-01: 4 layers x 6 rows x 22
cols = 1056 bytes.

JSON format (compatible with the files in ../keymaps/):
    [[kc, kc, ... (rows*cols per layer)], ... (one list per layer)]

Usage:
    via_keymap.py info
    via_keymap.py dump [--out keymap.json]
    via_keymap.py restore keymap.json     (writes, then reads back and
                                           verifies byte-for-byte)
    via_keymap.py selftest keymap.json    (no device: protocol round-trip
                                           against an in-memory fake)
"""

import argparse
import json
import os
import select
import struct
import sys

REPORT_LEN = 32
# get/set buffer framing: [cmd, offset_hi, offset_lo, size, data...]
# so one report carries at most 32 - 4 = 28 data bytes.
MAX_PAYLOAD = REPORT_LEN - 4

CMD_GET_PROTOCOL_VERSION = 0x01
CMD_GET_LAYER_COUNT = 0x11
CMD_GET_BUFFER = 0x12
CMD_SET_BUFFER = 0x13

DEFAULT_VID = 0x4567
DEFAULT_PID = 0x8888
DEFAULT_ROWS = 6
DEFAULT_COLS = 22


class ViaError(Exception):
    pass


# ---------------------------------------------------------------- device --

class HidrawDevice:
    """Minimal hidraw transport: 32-byte reports, no report IDs."""

    def __init__(self, path):
        self.fd = os.open(path, os.O_RDWR | os.O_NONBLOCK)

    def close(self):
        os.close(self.fd)

    def exchange(self, payload, timeout=2.0):
        """Send one report, return the 32-byte response."""
        report = bytes(payload).ljust(REPORT_LEN, b"\x00")
        if len(report) > REPORT_LEN:
            raise ViaError("payload too large")
        os.write(self.fd, report)
        r, _, _ = select.select([self.fd], [], [], timeout)
        if not r:
            raise ViaError("device did not respond (timeout)")
        data = os.read(self.fd, REPORT_LEN)
        if len(data) < REPORT_LEN:
            raise ViaError(f"short response: {len(data)} bytes")
        return data[:REPORT_LEN]

    def send_only(self, payload):
        report = bytes(payload).ljust(REPORT_LEN, b"\x00")
        os.write(self.fd, report)
        # The firmware answers set-buffer with an echo report; drain it so
        # it cannot be mistaken for the next response. No answer is fine.
        r, _, _ = select.select([self.fd], [], [], 0.5)
        if r:
            os.read(self.fd, REPORT_LEN)


def find_hidraw(vid, pid):
    """Find the Raw HID (Usage Page 0xFF60) hidraw node for vid:pid."""
    base = "/sys/class/hidraw"
    candidates = []
    for name in sorted(os.listdir(base)):
        devdir = os.path.join(base, name, "device")
        try:
            with open(os.path.join(devdir, "uevent")) as f:
                uevent = f.read()
        except OSError:
            continue
        hid_id = ""
        for line in uevent.splitlines():
            if line.startswith("HID_ID="):
                hid_id = line[len("HID_ID="):]
        parts = hid_id.split(":")
        if len(parts) != 3:
            continue
        try:
            dev_vid = int(parts[1], 16)
            dev_pid = int(parts[2], 16)
        except ValueError:
            continue
        if dev_vid != vid or dev_pid != pid:
            continue
        # Distinguish the Raw HID interface from the keyboard/mouse/console
        # interfaces of the same device by its report descriptor: the VIA
        # interface declares Usage Page 0xFF60, Usage 0x61.
        try:
            with open(os.path.join(devdir, "report_descriptor"), "rb") as f:
                desc = f.read()
        except OSError:
            desc = b""
        if b"\x06\x60\xff" in desc and b"\x09\x61" in desc:
            return "/dev/" + name
        candidates.append("/dev/" + name)
    if len(candidates) == 1:
        return candidates[0]
    if not candidates:
        raise ViaError(
            f"no hidraw device found for {vid:04x}:{pid:04x} "
            "(is the keyboard connected by USB?)"
        )
    raise ViaError(
        "multiple interfaces matched but none declared Usage Page 0xFF60; "
        "pick one with --device: " + ", ".join(candidates)
    )


# --------------------------------------------------------------- protocol --

class ViaKeymap:
    def __init__(self, transport):
        self.t = transport

    def protocol_version(self):
        resp = self.t.exchange([CMD_GET_PROTOCOL_VERSION])
        if resp[0] != CMD_GET_PROTOCOL_VERSION:
            raise ViaError(f"unexpected response id {resp[0]:#x}")
        return (resp[1] << 8) | resp[2]

    def layer_count(self):
        resp = self.t.exchange([CMD_GET_LAYER_COUNT])
        if resp[0] != CMD_GET_LAYER_COUNT:
            raise ViaError(f"unexpected response id {resp[0]:#x}")
        return resp[1]

    def get_buffer(self, total):
        out = bytearray()
        offset = 0
        while offset < total:
            size = min(MAX_PAYLOAD, total - offset)
            resp = self.t.exchange(
                [CMD_GET_BUFFER, (offset >> 8) & 0xFF, offset & 0xFF, size]
            )
            if resp[0] != CMD_GET_BUFFER:
                raise ViaError(f"unexpected response id {resp[0]:#x}")
            out += resp[4:4 + size]
            offset += size
        return bytes(out)

    def set_buffer(self, data):
        offset = 0
        while offset < len(data):
            chunk = data[offset:offset + MAX_PAYLOAD]
            self.t.send_only(
                [CMD_SET_BUFFER, (offset >> 8) & 0xFF, offset & 0xFF,
                 len(chunk), *chunk]
            )
            offset += len(chunk)


# ------------------------------------------------------------ data format --

def buffer_to_layers(buf, layers, rows, cols):
    per_layer = rows * cols
    if len(buf) != layers * per_layer * 2:
        raise ViaError(
            f"buffer size {len(buf)} does not match "
            f"{layers} layers x {rows} rows x {cols} cols"
        )
    values = struct.unpack(f">{layers * per_layer}H", buf)
    return [
        list(values[i * per_layer:(i + 1) * per_layer])
        for i in range(layers)
    ]


def layers_to_buffer(layers, rows, cols):
    flat = []
    for layer in layers:
        if len(layer) != rows * cols:
            raise ViaError(
                f"layer has {len(layer)} entries, expected {rows * cols}"
            )
        flat.extend(layer)
    return struct.pack(f">{len(flat)}H", *flat)


# ------------------------------------------------------------------- fake --

class FakeTransport:
    """In-memory VIA device for selftest: emulates the buffer commands."""

    def __init__(self, buffer, layers):
        self.buffer = bytearray(buffer)
        self.layers = layers

    def exchange(self, payload):
        cmd = payload[0]
        resp = bytearray(REPORT_LEN)
        resp[0] = cmd
        if cmd == CMD_GET_PROTOCOL_VERSION:
            resp[1], resp[2] = 0x00, 0x0C
        elif cmd == CMD_GET_LAYER_COUNT:
            resp[1] = self.layers
        elif cmd == CMD_GET_BUFFER:
            offset = (payload[1] << 8) | payload[2]
            size = payload[3]
            resp[1], resp[2], resp[3] = payload[1], payload[2], size
            resp[4:4 + size] = self.buffer[offset:offset + size]
        else:
            raise ViaError(f"fake: unsupported command {cmd:#x}")
        return bytes(resp)

    def send_only(self, payload):
        if payload[0] != CMD_SET_BUFFER:
            raise ViaError(f"fake: unsupported command {payload[0]:#x}")
        offset = (payload[1] << 8) | payload[2]
        size = payload[3]
        self.buffer[offset:offset + size] = payload[4:4 + size]


# -------------------------------------------------------------------- cli --

def open_via(args):
    path = args.device or find_hidraw(args.vid, args.pid)
    dev = HidrawDevice(path)
    return ViaKeymap(dev), dev


def cmd_info(args):
    via, dev = open_via(args)
    try:
        print(f"protocol version: {via.protocol_version()} "
              f"({via.protocol_version():#06x})")
        print(f"layers: {via.layer_count()}")
    finally:
        dev.close()
    return 0


def cmd_dump(args):
    via, dev = open_via(args)
    try:
        layers = via.layer_count()
        total = layers * args.rows * args.cols * 2
        buf = via.get_buffer(total)
    finally:
        dev.close()
    data = buffer_to_layers(buf, layers, args.rows, args.cols)
    text = json.dumps(data)
    if args.out:
        with open(args.out, "w") as f:
            f.write(text + "\n")
        print(f"wrote {args.out}: {layers} layers, {len(buf)} bytes")
    else:
        print(text)
    return 0


def cmd_restore(args):
    with open(args.file) as f:
        layers = json.load(f)
    buf = layers_to_buffer(layers, args.rows, args.cols)
    via, dev = open_via(args)
    try:
        dev_layers = via.layer_count()
        if dev_layers != len(layers):
            raise ViaError(
                f"file has {len(layers)} layers, device reports {dev_layers}"
            )
        via.set_buffer(buf)
        back = via.get_buffer(len(buf))
    finally:
        dev.close()
    if back != buf:
        raise ViaError("verify failed: read-back differs from written data")
    print(f"restored {args.file} and verified ({len(buf)} bytes)")
    return 0


def cmd_selftest(args):
    with open(args.file) as f:
        layers = json.load(f)
    buf = layers_to_buffer(layers, args.rows, args.cols)
    fake = FakeTransport(buf, len(layers))
    via = ViaKeymap(fake)
    assert via.protocol_version() == 12
    assert via.layer_count() == len(layers)
    got = via.get_buffer(len(buf))
    assert got == buf, "get_buffer round-trip mismatch"
    # Write a modified copy through the fake and read it back.
    modified = bytearray(buf)
    modified[0] ^= 0xFF
    via.set_buffer(bytes(modified))
    assert via.get_buffer(len(buf)) == bytes(modified), "set_buffer mismatch"
    assert buffer_to_layers(got, len(layers), args.rows, args.cols) == layers
    print(f"selftest OK: {len(layers)} layers, {len(buf)} bytes, "
          "get/set round-trips match")
    return 0


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument("--vid", type=lambda x: int(x, 0), default=DEFAULT_VID)
    p.add_argument("--pid", type=lambda x: int(x, 0), default=DEFAULT_PID)
    p.add_argument("--device", help="hidraw path, e.g. /dev/hidraw3 "
                                    "(default: auto-detect)")
    p.add_argument("--rows", type=int, default=DEFAULT_ROWS)
    p.add_argument("--cols", type=int, default=DEFAULT_COLS)
    sub = p.add_subparsers(dest="command", required=True)

    i = sub.add_parser("info", help="show protocol version and layer count")
    i.set_defaults(func=cmd_info)

    d = sub.add_parser("dump", help="read the keymap and print/write JSON")
    d.add_argument("--out", help="output file (default: stdout)")
    d.set_defaults(func=cmd_dump)

    r = sub.add_parser("restore", help="write a keymap JSON and verify")
    r.add_argument("file")
    r.set_defaults(func=cmd_restore)

    s = sub.add_parser("selftest", help="protocol round-trip without a device")
    s.add_argument("file")
    s.set_defaults(func=cmd_selftest)

    args = p.parse_args(argv)
    try:
        return args.func(args)
    except ViaError as e:
        print(f"error: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
