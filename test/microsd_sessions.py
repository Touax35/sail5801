#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)
"""BASIC sessions with the microSD interface on the emulator, run without a
window. Each session types commands, compares the display and checks the card
image. Needs the built emulator, the ROMs in ../lhconf/rom, dosfstools and mtools.

usage: test/microsd_sessions.py [session ...]
"""
import re, shutil, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from microsd_lib import COLD, W, PC1500_ROM, EMU, card_file, fsck, mkcard, run, sh

ROM = PC1500_ROM.read_bytes()
HELLO = b"hello"
FILES = (("HELLO.TXT", HELLO), ("B.DAT", bytes(range(200)) * 3))
CASES = {}


def session(cycles, card=FILES, **options):
    def add(f):
        CASES[f.__name__] = (f, cycles, card, options)
        return f
    return add


class Session:
    def __init__(self, tmp, name, cycles, card, options):
        self.tmp, self.name, self.cycles = tmp, name, cycles
        self.card = None
        if card is not None:
            self.card = mkcard(tmp / f"{name}.img", files=card, **options)
        self.errors = []

    def type(self, text, cycles=None, extra=()):
        return run(COLD + text, cycles or self.cycles, self.card, extra)

    def expect(self, got, want):
        if not (re.fullmatch(want, got) if isinstance(want, re.Pattern) else got == want):
            self.errors.append(f"display '{got}', want '{getattr(want, 'pattern', want)}'")

    def check(self, ok, text):
        if not ok:
            self.errors.append(text)

    def file(self, name):
        return card_file(self.card, name)

    def data(self, name):
        """The bytes of a saved file after its header."""
        b = self.file(name)
        return None if b is None else b[27:]

    def free_blocks(self):
        out = sh("mdir", "-i", self.card, "::").stdout
        return int(re.search(r"([\d ]+) bytes free", out)[1].replace(" ", "")) // 256


def cmd(text, waits=W):
    return text + r"\n" + waits


# ---- directory ----
PROG = cmd("10 END") + r"\p"                    # with a program, DIR shows the lines


@session(80_000_000)
def dir(s):
    s.expect(s.type(PROG + cmd("DIR")), "PC1500")


@session(80_000_000)
def dir_file(s):
    s.expect(s.type(PROG + cmd("DIR", r"\w\w") + r"\n\w\w\n" + W), "    3 B.DAT")


@session(100_000_000)
def dir_end(s):
    s.expect(s.type(PROG + cmd("DIR", r"\w\w") + r"\n\w\w\n\w\w\n" + W), f"{s.free_blocks():9} BLOCKS FREE")


@session(90_000_000)
def dir_label(s):
    sh("mlabel", "-c", "-i", s.card, "::", check=False)          # no volume label
    s.expect(s.type(cmd('WAIT') + cmd('PRINT DIR$ 0')), "NO NAME")


@session(80_000_000)
def dir_string(s):
    s.expect(s.type(cmd('WAIT') + cmd('PRINT DIR$ 1')), "    1 HELLO.TXT")


@session(80_000_000)
def dir_beyond(s):
    s.expect(s.type(cmd('WAIT') + cmd('PRINT "<";DIR$ 9;">"')), "<>")


@session(100_000_000)
def dir_string_items(s):
    s.expect(s.type(cmd('WAIT') + cmd('PRINT "<";DIR$ 1;">"')), "<    1 HELLO.TXT>")


@session(80_000_000, card=(("A Long Name.text", b"x"),))
def long_names(s):
    s.expect(s.type(cmd('WAIT') + cmd('PRINT DIR$ 1')), re.compile(r"    1 ALONGN~1\.TEX"))



# With no program, DIR stores the lines as a program
def listing(extra=""):
    return cmd("DIR", W + W) + cmd("WAIT") + extra


@session(100_000_000)
def dir_program(s):
    got = s.type(cmd("DIR", W + W) + r"\p" + cmd("DSAVE \"LIST\""))
    want = [(0, '"PC1500"'), (1, '    3 "B.DAT"'), (2, '    1 "HELLO.TXT"'),
            (3, f'{s.free_blocks():9} "BLOCKS FREE"')]
    body = s.data("LIST")
    s.check(body is not None, f"no listing saved: {got}")
    if body is None:
        return
    lines, at = [], 0
    while at + 2 < len(body) and body[at] != 0xFF:
        n = body[at + 2]
        lines.append((body[at] << 8 | body[at + 1], body[at + 3:at + 2 + n].decode("latin-1")))
        at += 3 + n
    s.check([n for n, _ in lines] == [0, 1, 2, 3] and lines[0] == want[0]
            and sorted(t for _, t in lines[1:3]) == sorted(t for _, t in want[1:3]), f"lines {lines}")


@session(30_000_000)
def dfre(s):
    free = str(s.free_blocks())
    s.expect(s.type(cmd("DFRE")), f"{free:>26}")


@session(30_000_000)
def dstat(s):
    s.expect(s.type(cmd("DSTAT$")), "00, OK,00,00")


# ---- save and load ----
@session(80_000_000)
def save_load(s):
    got = s.type(cmd("10 PRINT 7") + cmd('DSAVE "P"') + cmd("NEW") + cmd('DLOAD "P"') + r"\p" + cmd("RUN"))
    s.expect(got, "                         7")
    head = s.file("P")
    s.check(head is not None and head[:6] == b"\x01\x40COM" + b"P", f"header {head}")


@session(60_000_000)
def save_exists(s):
    s.expect(s.type(cmd("10 PRINT 7") + cmd('DSAVE "HELLO.TXT"')), " ERROR 131")
    s.check(s.file("HELLO.TXT") == HELLO, "file changed")


@session(70_000_000)
def save_exists_status(s):
    s.expect(s.type(cmd("10 PRINT 7") + cmd('DSAVE "HELLO.TXT"') + r"\c" + cmd("DSTAT$")),
             "63,FILE EXISTS,00,00")


@session(40_000_000)
def not_found(s):
    s.expect(s.type(cmd('DLOAD "NONE"')), " ERROR 130")


@session(40_000_000)
def wrong_type(s):
    s.expect(s.type(cmd('DLOAD M "HELLO.TXT"')), " ERROR 128")


@session(60_000_000)
def bad_name(s):
    s.expect(s.type(cmd("10 PRINT 7") + cmd('DSAVE "A+B"') + r"\c" + cmd("DSTAT$")), "33,SYNTAX ERROR,00,00")


@session(80_000_000)
def verify(s):
    s.expect(s.type(cmd("10 PRINT 7") + cmd('DSAVE "P"') + cmd('DVERIFY "P"') + cmd("DSTAT$")), "00, OK,00,00")


@session(80_000_000)
def verify_differs(s):
    got = s.type(cmd("POKE &4600,1,2,3") + cmd('DSAVE M "M";&4600,&4602') + cmd("POKE &4601,9")
                 + cmd('DVERIFY M "M"'))
    s.expect(got, " ERROR 128")


@session(80_000_000)
def machine(s):
    got = s.type(cmd("POKE &4600,11,22,33") + cmd('DSAVE M "M";&4600,&4602') + cmd("POKE &4600,0,0,0")
                 + cmd('DLOAD M "M"') + cmd("PRINT PEEK &4601"))
    s.expect(got, "                        22")
    s.check(s.data("M") == bytes((11, 22, 33)), f"data {s.data('M')}")


@session(80_000_000)
def machine_moved(s):
    got = s.type(cmd("POKE &4600,11,22,33") + cmd('DSAVE M "M";&4600,&4602') + cmd('DLOAD M "M";&4680')
                 + cmd("PRINT PEEK &4682"))
    s.expect(got, "                        33")


@session(100_000_000)
def reserve(s):
    # POKE sets the RESERVE bit of the status byte: --type has no SHIFT+MODE
    got = s.type(cmd("POKE &764F,51") + cmd('DSAVE "R"') + cmd('DVERIFY "R"') + cmd("DSTAT$"))
    s.expect(got, "00, OK,00,00")
    b = s.file("R")
    s.check(b is not None and b[1] == 0x41 and len(b) == 27 + 188, f"file {b and (b[1], len(b))}")


@session(400_000_000)
def big_file(s):
    got = s.type(cmd('DSAVE M "ROM";&C000,&FFFF', r"\w" * 40) + cmd('DVERIFY M "ROM"', r"\w" * 20) + cmd("DSTAT$"))
    s.expect(got, "00, OK,00,00")
    s.check(s.data("ROM") == ROM, "data differ from the ROM")


@session(120_000_000)
def chain(s):
    got = s.type(cmd('10 PRINT 5') + cmd('DSAVE "Q"') + cmd("NEW") + cmd('10 DCHAIN "Q"') + r"\p" + cmd("RUN", W + W))
    s.expect(got, "                         5")


@session(100_000_000)
def in_program(s):
    got = s.type(cmd('10 DSAVE "Q"') + cmd("20 WAIT") + cmd("30 PRINT DSTAT$") + r"\p" + cmd("RUN", W + W))
    s.expect(got, "00, OK,00,00")
    s.check(s.file("Q") is not None, "no file")


# ---- card commands ----
@session(70_000_000, card=FILES + (("C.TXT", b"c"),))
def scratch(s):
    s.expect(s.type(cmd('DCMD "S:*.TXT"') + cmd("DSTAT$")), "01,FILES SCRATCHED,02,00")
    s.check(s.file("HELLO.TXT") is None and s.file("C.TXT") is None and s.file("B.DAT") is not None, "wrong files")


@session(70_000_000)
def scratch_read_only(s):
    sh("mattrib", "-i", s.card, "+r", "::HELLO.TXT")
    s.expect(s.type(cmd('DCMD "S:*.*"') + cmd("DSTAT$")), "01,FILES SCRATCHED,01,00")
    s.check(s.file("HELLO.TXT") == HELLO and s.file("B.DAT") is None, "wrong files")


@session(60_000_000)
def rename(s):
    s.expect(s.type(cmd('DCMD "R:NEW.TXT=HELLO.TXT"') + cmd("DSTAT$")), "00, OK,00,00")
    s.check(s.file("NEW.TXT") == HELLO and s.file("HELLO.TXT") is None, "not renamed")


@session(60_000_000)
def command_unknown(s):
    s.expect(s.type(cmd('DCMD "N:DISK"') + r"\c" + cmd("DSTAT$")), "33,SYNTAX ERROR,00,00")


@session(50_000_000)
def command_init(s):
    s.expect(s.type(cmd('DCMD "I"') + cmd("DSTAT$")), "00, OK,00,00")


# ---- copy ----
COPIES = (("BIG.BIN", bytes(i * 7 % 251 for i in range(5000))), ("EMPTY.B", b""),
          ("ONE.K", bytes(1024)), ("SMALL.T", b"x"))


@session(250_000_000, card=COPIES)
def copy(s):
    got = s.type("".join(cmd(f'DCMD "C:{n[0]}2.C={n}"') for n, _ in COPIES) + cmd("DSTAT$"))
    s.expect(got, "00, OK,00,00")
    for name, content in COPIES:
        s.check(s.file(name) == content, f"{name} changed")
        s.check(s.file(name[0] + "2.C") == content, f"copy of {name} differs")


@session(80_000_000)
def copy_not_found(s):
    s.expect(s.type(cmd('DCMD "C:A=NOTHERE"') + cmd("DSTAT$")), "62,FILE NOT FOUND,00,00")


@session(80_000_000)
def copy_exists(s):
    s.expect(s.type(cmd('DCMD "C:B.DAT=HELLO.TXT"') + cmd("DSTAT$")), "63,FILE EXISTS,00,00")
    s.check(s.file("HELLO.TXT") == HELLO, "source changed")


# ---- memory in ME1 ----
@session(100_000_000)
def me1(s):
    got = s.type(cmd("POKE# &9E80,44,55,66") + cmd('DSAVE I "R";&9E80,&9E82') + cmd("POKE# &9E80,0,0,0")
                 + cmd('DVERIFY M "R"') + r"\c" + cmd('DLOAD I "R";&9F00') + cmd("PRINT PEEK# &9F01"))
    s.expect(got, "                        55")
    s.check(s.data("R") == bytes((44, 55, 66)) and s.file("R")[1] == 0x43, "wrong file")


# ---- limits of the card ----
@session(80_000_000, card=())
def full(s):
    free = s.free_blocks() * 256
    fill = s.tmp / "fill"
    fill.write_bytes(bytes(free))
    sh("mcopy", "-i", s.card, fill, "::FILL")
    s.expect(s.type(cmd("10 PRINT 7") + cmd('DSAVE "P"') + r"\c" + cmd("DSTAT$")), "72,DISK FULL,00,00")
    s.check(s.file("P") is None, "file made")


@session(100_000_000, card=())
def last_clusters(s):
    free = s.free_blocks() * 256
    fill = s.tmp / "last"
    fill.write_bytes(bytes(free - 4 * 512))
    sh("mcopy", "-i", s.card, fill, "::FILL")
    s.expect(s.type(cmd('DSAVE M "M";&C000,&C7E4', W + W) + cmd("DSTAT$")), "00, OK,00,00")
    s.check(s.data("M") == ROM[:0x7E5], "data differ")


@session(80_000_000, card=tuple((f"F{n}", b"x") for n in range(15)))
def folder_grows(s):
    s.expect(s.type(cmd("10 PRINT 7") + cmd('DSAVE "P"') + cmd("DSTAT$")), "00, OK,00,00")
    s.check(s.file("P") is not None, "no file")


@session(40_000_000, card=None)
def no_card(s):
    s.expect(s.type(cmd("DIR")), " ERROR 132")


@session(80_000_000)
def read_only(s):
    s.card.chmod(0o444)
    s.expect(s.type(cmd("10 PRINT 7") + cmd('DSAVE "P"') + r"\c" + cmd("DSTAT$")), "25,WRITE ERROR,00,00")


def one(name, tmp):
    f, cycles, card, options = CASES[name]
    try:
        s = Session(tmp, name, cycles, card, options)
        f(s)
        if s.card:
            report = fsck(s.card)
            s.check(report is None, f"fsck.fat: {report}")
        return name, s.errors
    except Exception as e:                  # a broken session must not stop the others
        return name, [f"{type(e).__name__}: {e}"]


def main(names):
    for f in (EMU, PC1500_ROM):
        if not Path(f).exists():
            print(f"SKIP   missing {f}")
            return 0
    if not shutil.which("mkfs.fat") and not Path("/opt/homebrew/sbin/mkfs.fat").exists():
        print("SKIP   missing mkfs.fat")
        return 0
    failed = 0
    with tempfile.TemporaryDirectory() as t, ThreadPoolExecutor(8) as ex:
        for name, errors in ex.map(lambda n: one(n, Path(t)), names or list(CASES)):
            print(f"{'FAIL' if errors else 'PASS'}   {name}" + "".join(f"\n         {e}" for e in errors), flush=True)
            failed += bool(errors)
    print(f"{len(names or CASES) - failed} of {len(names or CASES)} passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
