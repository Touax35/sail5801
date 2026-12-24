#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Lionel Tchernatinsky
"""BASIC sessions on the emulator with the microSD interface, without a window.

Each session types commands on a fresh copy of a FAT32 card image and compares
the display at the end. fsck.fat then checks the image, and some sessions
compare a file on it. Needs the PC-1500 ROM, mkfs.fat, fsck.fat and mtools.

Usage: test/microsd_sessions.py [EMULATOR [SESSION ...]]
  ROM_FILE  the PC-1500 ROM (default ../lhconf/rom/pc1500/PC-1500.ROM)
"""
import os, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

EMU = sys.argv[1] if len(sys.argv) > 1 else "build/strict/cpu_sail"
ROM = os.environ.get("ROM_FILE", "../lhconf/rom/pc1500/PC-1500.ROM")
SD_ROM = "microsd/microsd1500.rom"
COLD = r"\w\o\w\d\wNEW0\n\w\w\w"
W = r"\w\w"
PROG = r'10 PRINT "HI"\n20 END\n'
SAVE = PROG + r'DSAVE "TEST"\n' + W

# name, card, text, million cycles, display, other emulator options
SESSIONS = [
    ("dir", "card", r"DIR \n", 25, "HELLO.TXT           1234"),
    ("dir_end", "card", r"DIR \n\n" + W, 30, "     64509 KB FREE"),
    ("dir_label", "card", r"DIR$ 0\n", 25, "PC1500"),
    ("dfre", "card", r"DFRE 0\n", 25, "                     64509"),
    ("dstat", "card", r"DSTAT$ \n", 25, "00, OK,00,00"),
    ("save_load", "card", SAVE + r"NEW\nDLOAD " + r'"T*"\n' + W + r"LIST\n", 45, '10:PRINT "HI"'),
    ("save_exists", "card", SAVE + r'DSAVE "TEST"\n' + W + r"\cDSTAT$ \n", 45, "63,FILE EXISTS,22,00"),
    ("not_found", "card", r'DLOAD "NONE"\n' + W, 25, " ERROR 130"),
    ("wrong_type", "card", r'DLOAD "HELLO.TXT"\n' + W, 25, " ERROR 128"),
    ("bad_name", "card", r'DSAVE "A.B.C"\n' + W, 25, " ERROR 131"),
    ("verify", "card", SAVE + r'DVERIFY "TEST"\n' + W, 40, ">"),
    ("verify_differs", "card", SAVE + r'10 PRINT "HO"\nDVERIFY "TEST"\n' + W, 45, " ERROR 128"),
    ("scratch", "card", SAVE + r'DCMD "S:T*"\n' + W + r"DSTAT$ \n", 45, "01,FILES SCRATCHED,01,00"),
    ("rename", "card", SAVE + r'DCMD "R:NEW.BAS=TEST"\n' + W + r"DIR$ 2\n", 45, "NEW.BAS               43"),
    ("chain", "card", r'10 PRINT "ONE"\n20 END\n30 PRINT "THREE";A\n40 END\nDSAVE "B"\n' + W +
     r'NEW\n10 A=5\n20 DCHAIN "B",30\n\w\pRUN\n' + W, 50, "THREE 5"),
    ("machine", "card", r'POKE &4600,&B5,5,&AE,&47,0,&9A\nDSAVE M "R",&4600,&4605,&4600\n' + W +
     r'POKE &4600,0\nDLOAD M "R"\n' + W + r"\cPEEK &4700\n", 45, "                         5"),
    ("reserve", "card", r'\vNEW\n\1AB\n\wDSAVE "RES"\n' + W + r'NEW\nDLOAD "RES"\n' + W + r"\vPEEK &4058\n", 45,
     "                        66"),
    ("big_file", "card", r'DSAVE M "ROM",&C000,&FFFF\n' + W * 4 + r'\cDVERIFY M "ROM"\n' + W * 4, 55, ">"),
    ("in_program", "card", r'5 WAIT 0\n10 DSAVE "ME": DCMD "R:YOU=ME",1: DVERIFY "YOU"\n20 A$=DSTAT$ \n'
     r'30 WAIT : PRINT "END ";A$\n\pRUN\n' + W, 45, "END 00, OK,00,00"),
    ("full", "full", r'DSAVE M "ROM",&C000,&FFFF\n' + W * 2 + r"\cDSTAT$ \n", 45, "72,DISK FULL,23,00"),
    ("last_clusters", "full", r'DSAVE M "ROM",&C000,&C5E4\n' + W * 2 + r"DFRE 0\n", 45, "                         0"),
    ("folder_grows", "folder", SAVE + r"DIR$ 16\n", 45, "TEST                  43"),
    ("long_names", "long", r'DCMD "S:*"\n' + W * 2 + r"DSTAT$ \n", 40, "01,FILES SCRATCHED,03,00"),
    ("no_card", None, r"DIR \n" + W + r"\cDSTAT$ \n", 30, "74,DRIVE NOT READY,01,00"),
    ("read_only", "card", r'DSAVE M "A",0,99\n' + W + r"\cDSTAT$ \n", 30, "25,WRITE ERROR,09,00", "--microsd-read-only"),
]


def sh(*args):
    return subprocess.run(args, check=True, capture_output=True, text=True).stdout


def make_cards(tmp):
    def path(name):
        return os.path.join(tmp, name)

    def add(card, name, size):
        with open(path("file"), "wb") as f:
            f.write(b"x" * size)
        sh("mcopy", "-i", path(card), path("file"), "::" + name)

    with open(path("card"), "wb") as f:
        f.truncate(64 << 20)
    sh("mkfs.fat", "-F", "32", "-s", "1", "-n", "PC1500", path("card"))
    add("card", "HELLO.TXT", 1234)
    for name in ("full", "folder", "long"):
        shutil.copy(path("card"), path(name))
    # full: three clusters of 512 bytes are free
    free = [line for line in sh("mdir", "-i", path("full"), "::").splitlines() if "free" in line][0]
    add("full", "FILL", int("".join(c for c in free if c.isdigit())) - 3 * 512)
    # folder: its only cluster has 16 entries, all used
    for i in range(14):
        add("folder", f"F{i}", 1)
    add("long", "A long file name.txt", 3000)
    add("long", "A long file nama.txt", 3000)
    add("long", "RO.TXT", 1)
    sh("mattrib", "-i", path("long"), "+r", "::RO.TXT")
    sh("mmd", "-i", path("long"), "::SUB")


def read_font():
    rom = open(ROM, "rb").read()
    font = {}
    for c in range(0x20, 0x7F):
        font.setdefault(rom[0x3C00 + 5 * c:0x3C05 + 5 * c], chr(c))
    return font


def display(log, font):
    rows = [x for x in log.splitlines() if len(x) == 78 and set(x) <= set(".#")]
    if len(rows) != 14:
        return "no display: " + log[-200:]
    dots = [rows[r] + rows[r + 7] for r in range(7)]
    text = ""
    for x in range(0, 156, 6):
        text += font.get(bytes(sum((dots[r][x + i] == "#") << r for r in range(7)) for i in range(5)), "~")
    return text.rstrip(" _")


def session(args):
    (name, card, text, cycles, want, *options), tmp, font = args
    image = "none"
    if card:
        image = os.path.join(tmp, "session_" + name)
        shutil.copy(os.path.join(tmp, card), image)
    r = subprocess.run([EMU, "--headless", "--turbo", "--microsd", image, "--microsd-rom", SD_ROM, *options,
                        "--type", COLD + text, "--screen", "--max-cycles", str(cycles * 1000000), "-b", f"0xC000,{ROM}"],
                       capture_output=True, text=True)
    got = display(r.stderr, font)
    if got != want:
        return name, f"display {got!r}, want {want!r}"
    if card:
        r = subprocess.run(["fsck.fat", "-n", image], capture_output=True, text=True)
        if r.returncode:
            return name, "fsck.fat: " + " ".join(r.stdout.split()[3:])
        if name == "big_file":
            sh("mcopy", "-n", "-i", image, "::ROM", image + ".rom")
            if open(image + ".rom", "rb").read()[27:] != open(ROM, "rb").read(16384):
                return name, "the file on the card differs from the memory"
        os.remove(image)
    return name, ""


def main():
    for f in (EMU, ROM):
        if not os.path.exists(f):
            print("SKIP   missing", f)
            return 0
    for tool in ("mkfs.fat", "fsck.fat", "mcopy"):
        if not shutil.which(tool):
            print("SKIP   missing", tool)
            return 0
    os.environ["MTOOLS_SKIP_CHECK"] = "1"
    chosen = [s for s in SESSIONS if not sys.argv[2:] or s[0] in sys.argv[2:]]
    failed = 0
    with tempfile.TemporaryDirectory() as tmp, ThreadPoolExecutor(os.cpu_count()) as pool:
        make_cards(tmp)
        font = read_font()
        for name, problem in pool.map(session, [(s, tmp, font) for s in chosen]):
            print(f"FAIL   {name}: {problem}" if problem else f"PASS   {name}", flush=True)
            failed += bool(problem)
    print(f"{len(chosen) - failed} of {len(chosen)} passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
