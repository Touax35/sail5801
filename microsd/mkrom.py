#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Lionel Tchernatinsky
"""Turn the Intel HEX file of the linker into the ROM image and check it.

Usage: mkrom.py microsd1500.hex microsd1500.rom
"""
import sys

ORG, SIZE = 0x8000, 0x1A00


def main(hexfile, romfile):
    rom = bytearray(b"\xff" * SIZE)
    used = [False] * SIZE
    for line in open(hexfile):
        rec = bytes.fromhex(line.strip()[1:])
        if rec[3] != 0:
            continue
        addr = rec[1] << 8 | rec[2]
        for i, byte in enumerate(rec[4:4 + rec[0]]):
            pos = addr + i - ORG
            if not 0 <= pos < SIZE:
                sys.exit(f"byte outside of the ROM at {addr + i:04X}H")
            if used[pos]:
                sys.exit(f"two bytes for the same address {addr + i:04X}H")
            rom[pos], used[pos] = byte, True
    for page in range(0, SIZE, 0x800):
        if (rom[page] == 0x55) != (page == 0x800):
            sys.exit(f"wrong first byte at {ORG + page:04X}H: {rom[page]:02X}H")
    open(romfile, "wb").write(rom)
    print(f"{romfile}: {sum(used)} bytes used of {SIZE}")


main(*sys.argv[1:])
