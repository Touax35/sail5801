# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)
"""BASIC sessions on the emulator with the microSD interface: card images, one
run of the emulator, and the display as text. Needs mkfs.fat, fsck.fat
(dosfstools), mcopy, mdir (mtools), the built emulator and the ROMs."""
import os, shutil, subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EMU = Path(os.environ.get("EMU", ROOT / "build/strict/cpu_sail"))
PC1500_ROM = Path(os.environ.get("ROM_FILE", ROOT.parent / "lhconf/rom/pc1500/PC-1500.ROM"))
ROM_DIR = ROOT.parent / "lhconf/rom/microsd1500"
ENV = dict(os.environ, MTOOLS_SKIP_CHECK="1", PATH=os.environ["PATH"] + ":/opt/homebrew/sbin:/usr/sbin:/sbin")

COLD = r"\w\o\w\d\wNEW0\n\w\w\w"
W = r"\w\w\w"

_rom = PC1500_ROM.read_bytes() if PC1500_ROM.exists() else bytes(0x4000)
GLYPH = {}
for _c in range(0x20, 0x7F):
    GLYPH.setdefault(_rom[0x3C00 + _c * 5:0x3C00 + _c * 5 + 5], chr(_c))


def sh(*args, check=True):
    return subprocess.run([str(a) for a in args], check=check, env=ENV, capture_output=True, text=True,
                          errors="replace")


def mkcard(path, mb=40, files=(), label="PC1500", spc=1):
    """A FAT32 image without a partition table. files: (name, bytes)."""
    path.unlink(missing_ok=True)
    sh("mkfs.fat", "-F", 32, "-s", spc, "-n", label, "-C", path, mb * 1024)
    for name, data in files:
        src = path.with_suffix(".src")
        src.write_bytes(data)
        sh("mcopy", "-i", path, src, "::" + name)
    return path


def card_file(card, name):
    """The bytes of a file of the image, None if it is not there."""
    out = card.with_suffix(".out")
    out.unlink(missing_ok=True)
    sh("mcopy", "-i", card, "::" + name, out, check=False)
    return out.read_bytes() if out.exists() else None


def fsck(card):
    """None if the volume is sound, else the report."""
    r = sh("fsck.fat", "-n", card, check=False)
    return None if r.returncode == 0 else r.stdout


def screen(out):
    """The 26 character cells of the display from the output of --screen."""
    rows = [l for l in out.splitlines() if len(l) == 78 and set(l) <= set(".#")]
    if len(rows) < 14:
        return "(no display)"
    rows = [left + right for left, right in zip(rows[-14:-7], rows[-7:])]     # two blocks of 78 columns
    text = ""
    for k in range(26):
        cols = bytes(sum((rows[b][6 * k + i] == "#") << b for b in range(7)) for i in range(5))
        text += GLYPH.get(cols, "?")
    return text.rstrip()


def run(typed, cycles, card=None, extra=()):
    args = [EMU, "--headless", "--turbo", "--screen", "--microsd", "--microsd-rom-low", ROM_DIR / "microsd1500_low.bin",
            "--microsd-rom-high", ROM_DIR / "microsd1500_high.bin", *extra, "--type", typed, "--max-cycles", cycles,
            "-b", f"0xC000,{PC1500_ROM}"]
    if card:
        args += ["--microsd-card", card]
    return screen(sh(*args, check=False).stderr)
