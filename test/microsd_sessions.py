#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)
"""BASIC sessions with the microSD interface on the emulator, run without a
window. Each session types commands, compares the display and checks the card
image. Needs the built emulator, the ROMs in ../lhconf/rom, dosfstools and mtools.

usage: test/microsd_sessions.py [session ...]
"""
import os, re, shutil, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from microsd_lib import COLD, W, PC1500_ROM, EMU, card_file, fsck, mkcard, run, sh

ROM = PC1500_ROM.read_bytes()
HELLO = b"hello"
FILES = (("HELLO.TXT", HELLO), ("B.DAT", bytes(range(200)) * 3))
CASES = {}
JOBS = int(os.environ.get("JOBS", 8))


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


@session(50_000_000)
def command_empty(s):
    """An empty command gives a status, and the program goes on."""
    s.expect(s.type(program('DCMD ""', "WAIT :PRINT DSTAT$ ")), "33,SYNTAX ERROR,00,00")


# ---- data files ----
LINES = (("LINES.TXT", b"one\r2.5\rthree\r"),)


def program(*lines):
    """Type a program and run it."""
    return "".join(cmd(f"{10 * n + 10} {l}", r"\w") for n, l in enumerate(lines)) + r"\p" + cmd("RUN")


@session(50_000_000)
def data_write(s):
    got = s.type(cmd('OPEN 2,5,"T.DAT,S,W"') + cmd('PRINT #-15,2,"ONE",12345;"X",1/7') + cmd("DSHOW$ 2")
                 + cmd("CLOSE 2"))
    s.check(s.file("T.DAT") == b"ONE\r12345X\r1.428571429E-01\r", f"data {s.file('T.DAT')}")


@session(60_000_000, card=LINES)
def data_read(s):
    got = s.type(cmd('OPEN 1,5,"LINES.TXT,S,R"') + cmd("INPUT #-15,1,A$,B,C") + cmd("WAIT") + cmd("PRINT A$;B;C"))
    s.expect(got, "one 2.5 0")


@session(60_000_000, card=LINES)
def data_end(s):
    got = s.type(cmd('OPEN 1,5,"LINES.TXT,S,R"') + cmd("INPUT #-15,1,A$,A$,A$") + cmd("INPUT #-15,1,A$"))
    s.expect(got, " ERROR 130")


@session(60_000_000, card=LINES)
def data_append(s):
    s.type(cmd('OPEN 4,3,"LINES.TXT,S,A"') + cmd('PRINT #-15,4,"AB";"CD","X";') + cmd('PRINT #-15,4,"Y"')
           + cmd("CLOSE 4"))
    s.check(s.file("LINES.TXT") == LINES[0][1] + b"ABCD\rXY\r", f"data {s.file('LINES.TXT')}")


@session(50_000_000)
def data_show(s):
    s.expect(s.type(cmd('OPEN 2,5,"T.DAT,S,W"') + cmd("DSHOW$ 2")), "  5,T.DAT       ,S,W,  0")


@session(40_000_000)
def data_show_closed(s):
    s.expect(s.type(cmd("WAIT") + cmd('PRINT "<";DSHOW$ 2;">"')), "<>")


@session(50_000_000)
def data_short_forms(s):
    s.type(cmd('OPE.2,5,"T.DAT,S,W"') + cmd('P.#-15,2,"A"') + cmd("CLO.2"))
    s.check(s.file("T.DAT") == b"A\r", f"data {s.file('T.DAT')}")


@session(40_000_000)
def open_exists(s):
    s.expect(s.type(cmd('OPEN 2,5,"HELLO.TXT,S,W"') + cmd("DSTAT$")), "63,FILE EXISTS,00,00")
    s.check(s.file("HELLO.TXT") == HELLO, "file changed")


@session(50_000_000)
def open_not_found(s):
    s.expect(s.type(cmd('OPEN 2,5,"NONE,S,R"') + cmd("DSTAT$") + cmd("INPUT #-15,2,A$")), " ERROR 130")
    s.expect(s.type(cmd('OPEN 2,5,"NONE,S,A"') + cmd("DSTAT$")), "62,FILE NOT FOUND,00,00")


@session(50_000_000)
def open_twice(s):
    s.expect(s.type(cmd('OPEN 2,5,"A,S,W"') + cmd('OPEN 2,5,"B,S,W"')), " ERROR 5")


@session(50_000_000)
def open_two_writers(s):
    s.expect(s.type(cmd('OPEN 2,5,"A,S,W"') + cmd('OPEN 3,5,"A,S,R"') + cmd("DSTAT$")), "60,WRITE FILE OPEN,00,00")


@session(40_000_000)
def open_bad_descriptor(s):
    s.expect(s.type(cmd('OPEN 2,5,"A,X,W"') + cmd("DSTAT$")), "33,SYNTAX ERROR,00,00")
    s.expect(s.type(cmd('OPEN 2,5,"A,L,255"') + cmd("DSTAT$")), "33,SYNTAX ERROR,00,00")


@session(40_000_000)
def open_limits(s):
    s.expect(s.type(cmd('OPEN 10,5,"A,S,W"')), " ERROR 19")
    s.expect(s.type(cmd('OPEN 1,16,"A,S,W"')), " ERROR 19")
    s.expect(s.type(cmd('OPEN 1,5')), " ERROR 1")
    s.check(s.file("A") is None, "file made")


@session(30_000_000)
def close_not_open(s):
    s.expect(s.type(cmd("CLOSE 2")), " ERROR 6")


@session(40_000_000, card=None)
def open_no_card(s):
    s.expect(s.type(cmd('OPEN 1,5,"A,S,R"')), " ERROR 132")


@session(60_000_000)
def print_to_reader(s):
    s.expect(s.type(cmd('OPEN 1,5,"HELLO.TXT,S,R"') + cmd('PRINT #-15,1,"X"') + r"\c" + cmd("DSTAT$")),
             "61,FILE NOT OPEN,00,00")


@session(50_000_000)
def item_error(s):
    got = s.type(cmd('OPEN 2,5,"T.DAT,S,W"') + cmd('PRINT #-15,2,"ONE",1/0') + r"\c" + cmd("CLOSE 2"))
    s.check(s.file("T.DAT") == b"ONE\r", f"data {s.file('T.DAT')}")


@session(150_000_000, card=(("LINES.TXT", b"%0200d\rend\r" % 7),))
def data_ten_files(s):
    """Ten files at once, written in turn, with other commands between."""
    got = s.type(program('FOR I=0 TO 9:OPEN I,5,"F"+STR$ I+",S,W":NEXT I',
                         'FOR J=1 TO 3:FOR I=0 TO 9:PRINT #-15,I,I*100+J:NEXT I',
                         'IF J=2 DSAVE "PROG":A$=DIR$ 2', "NEXT J:FOR I=0 TO 9:CLOSE I:NEXT I", 'WAIT :PRINT "DONE"'))
    s.expect(got, "DONE")
    for i in range(10):
        want = b"".join(b"%d\r" % (i * 100 + j) for j in (1, 2, 3))
        s.check(s.file(f"F{i}") == want, f"F{i}: {s.file(f'F{i}')}")
    s.check(s.file("PROG") is not None, "no program")


@session(60_000_000, card=(("LINES.TXT", b"%0200d\rend\r" % 7),))
def data_long_line(s):
    """80 characters of a line, the rest is skipped."""
    got = s.type(cmd("DIM A$(0)*80") + cmd('OPEN 1,5,"LINES.TXT,S,R"') + cmd("INPUT #-15,1,A$(0),B$") + cmd("WAIT")
                 + cmd("PRINT LEN A$(0);B$"))
    s.expect(got, " 80end")


@session(300_000_000)
def data_large(s):
    """Two growing files: their clusters alternate. Then one is read back."""
    got = s.type(program(
        'DIM A$(0)*80:FOR I=1 TO 16:A$(0)=A$(0)+"ABCDE":NEXT I', 'OPEN 1,5,"A,S,W":OPEN 2,6,"B,S,W"',
        "FOR I=1 TO 40:PRINT #-15,1,STR$ I;A$(0):PRINT #-15,2,A$(0),I:NEXT I", "CLOSE 1:CLOSE 2",
        'OPEN 1,5,"A,S,R":N=0:FOR I=1 TO 40:INPUT #-15,1,A:N=N+A:NEXT I:CLOSE 1', "WAIT :PRINT N"))
    text = b"ABCDE" * 16
    s.expect(got, f"{820:>26}")
    s.check(s.file("A") == b"".join(b"%d" % i + text + b"\r" for i in range(1, 41)), "A differs")
    s.check(s.file("B") == b"".join(text + b"\r%d\r" % i for i in range(1, 41)), "B differs")


@session(80_000_000, card=())
def data_full(s):
    """The card fills up in an item: the items before it stay."""
    fill = s.tmp / "data_full.bin"
    fill.write_bytes(bytes(s.free_blocks() * 256 - 512))
    sh("mcopy", "-i", s.card, fill, "::FILL")
    got = s.type(cmd('OPEN 1,5,"A,S,W"')
                 + program('DIM A$(0)*80:A$(0)="0123456789ABCDEFGHIJ0123456789ABCDEFGHIJ"', "PRINT #-15,1,A$(0):GOTO 20")
                 + W + W + r"\c" + cmd("B$=DSTAT$ ") + cmd("CLOSE 1") + cmd("PRINT B$"))
    s.expect(got, "72,DISK FULL,00,")
    want = b"0123456789ABCDEFGHIJ0123456789ABCDEFGHIJ\r" * 12
    s.check(s.file("A") == want, f"data {s.file('A')}")


@session(80_000_000)
def power_off(s):
    """The start routine closes the open files."""
    got = s.type(cmd('OPEN 1,5,"A,S,W"') + cmd('PRINT #-15,1,"X"') + cmd("CALL &E107") + cmd("WAIT")
                 + cmd('PRINT "<";DSHOW$ 1;">"'))
    s.expect(got, "<>")
    s.check(s.file("A") == b"X\r", f"data {s.file('A')}")


@session(70_000_000)
def scratch_open(s):
    s.type(cmd('OPEN 1,5,"A,S,W"') + cmd('PRINT #-15,1,"X"') + cmd('DCMD "S:*.*"') + cmd("CLOSE 1"))
    s.check(s.file("A") == b"X\r" and s.file("B.DAT") is None, "wrong files")


@session(80_000_000)
def command_channel(s):
    got = s.type(cmd('OPEN 1,15,"I"') + cmd('PRINT #-15,1,"S:HEL";"LO.TXT"') + cmd("DIM A$(0)*40")
                 + cmd("INPUT #-15,1,A$(0)") + cmd("WAIT") + cmd("PRINT A$(0)"))
    s.expect(got, "01,FILES SCRATCHED,01,00")
    s.check(s.file("HELLO.TXT") is None, "file there")


# ---- relative files ----
def relative(name, records, length):
    head = b"\x01\x45COM" + name.encode().ljust(16, b"\0") + bytes((0, 0, 0, length, 255, 255))
    return head + b"".join(r.ljust(length, b"\0") for r in records)


@session(150_000_000)
def relative_manual(s):
    """The address list of page FE-16."""
    fields = ("Peter", 1), ("Muster", 16), ("Langstrasse 15", 30), ("8899", 50), ("Aster", 55), ("123.45.67", 70)
    got = s.type(program('OPEN 9,10,"T2.DAT,L,80"',
                         *(f'DRECPOS 9,20,{p}:PRINT #-15,9,"{t.upper()}"' for t, p in fields),
                         "DRECPOS 9,20,16:INPUT #-15,9,A$:DRECPOS 9,20,70:INPUT #-15,9,C$", "CLOSE 9",
                         'WAIT :PRINT A$;"/";C$'))
    record = bytearray(80)
    for t, p in fields:
        record[p - 1:p + len(t)] = t.upper().encode() + b"\r"
    s.check(s.file("T2.DAT") == relative("T2.DAT", [b""] * 19 + [bytes(record)], 80), "file differs")
    s.expect(got, "MUSTER/123.45.67")


@session(120_000_000, card=(("R.DAT", relative("R.DAT", [b"ONE\r", b"TWO\r", b"", b"FOUR\r"], 10)),))
def relative_next(s):
    """The position goes to the next record. Type and length can be missing."""
    got = s.type(program('OPEN 1,5,"R.DAT"', "INPUT #-15,1,A$,B$,C$,D$", 'DRECPOS 1,2,1:PRINT #-15,1,"2"',
                         'PRINT #-15,1,"THREE IS LONG"', "E$=DSTAT$ ", "CLOSE 1",
                         'WAIT :PRINT A$;B$;C$;D$;" ";E$'))
    s.expect(got, "ONETWOFOUR 51,OVERFLOW IN")
    s.check(s.file("R.DAT") == relative("R.DAT", [b"ONE\r", b"2\r", b"THREE IS L", b"FOUR\r"], 10), "file differs")


@session(70_000_000, card=(("R.DAT", relative("R.DAT", [b"ONE\r"], 10)),))
def relative_not_present(s):
    s.expect(s.type(cmd('OPEN 1,5,"R.DAT"') + cmd("DRECPOS 1,5,1") + cmd("DSTAT$")), "50,RECORD NOT PRESENT,00,0")
    s.expect(s.type(cmd('OPEN 1,5,"R.DAT"') + cmd("DRECPOS 1,2,1") + cmd("INPUT #-15,1,A$")), " ERROR 130")
    s.expect(s.type(cmd('OPEN 1,5,"R.DAT"') + cmd("DRECPOS 1,1,11") + cmd("DSTAT$")), "51,OVERFLOW IN RECORD,00,0")


@session(50_000_000, card=(("R.DAT", relative("R.DAT", [b"ONE\r"], 10)), ("HELLO.TXT", HELLO)))
def relative_wrong(s):
    s.expect(s.type(cmd('OPEN 1,5,"R.DAT,L,20"') + cmd("DSTAT$")), "64,FILE TYPE MISMATCH,00,0")
    s.expect(s.type(cmd('OPEN 1,5,"HELLO.TXT"') + cmd("DSTAT$")), "64,FILE TYPE MISMATCH,00,0")
    s.expect(s.type(cmd('OPEN 1,5,"HELLO.TXT,S,R"') + cmd("DRECPOS 1,1,1")), " ERROR 128")


@session(250_000_000, card=(("R.DAT", relative("R.DAT", [b"%d\r" % n for n in range(1, 601)], 100)),), spc=2)
def relative_far(s):
    """Records in many clusters, forward and back."""
    got = s.type(program('OPEN 1,5,"R.DAT":N=0', "FOR I=600 TO 20 STEP -116", "DRECPOS 1,I,1:INPUT #-15,1,A",
                         "IF A=I LET N=N+1", 'DRECPOS 1,I,1:PRINT #-15,1,A+1000', "NEXT I", "CLOSE 1",
                         "WAIT :PRINT N"))
    s.expect(got, f"{6:>26}")
    want = [b"%d\r" % (n + 1000 if (600 - n) % 116 == 0 and n >= 20 else n) for n in range(1, 601)]
    s.check(s.file("R.DAT") == relative("R.DAT", want, 100), "file differs")


# ---- variables and modules ----
@session(100_000_000)
def variables(s):
    got = s.type(cmd('A$="AB",B=7,XY$="CD",ZZ=2.5') + cmd('DSAVE V "V";A$,B,XY$,ZZ') + cmd("CLEAR")
                 + cmd('DLOAD V "V";C$,BB,XY$,ZZ') + cmd("WAIT") + cmd("PRINT C$;BB;XY$;ZZ"))
    s.expect(got, "AB 7CD 2.5")
    b = s.file("V")
    s.check(b is not None and b[1] == 0x44 and len(b) == 27 + (b[23] << 8 | b[24]) + 1, "wrong header")


@session(80_000_000)
def variables_fixed(s):
    """Text of A$ to Z$ does not go to a two-character variable."""
    s.expect(s.type(cmd('A$="AB"') + cmd('DSAVE V "V";A$') + cmd('DLOAD V "V";AA$')), " ERROR 128")


@session(120_000_000)
def variables_arrays(s):
    got = s.type(cmd("DIM N(3),T$(1,2)*5") + cmd('N(2)=9,T$(1,1)="QWE",@(3)=4,@$(20)="LAST"')
                 + cmd('DSAVE V "V";N(*),T$(*),@(*),@$(*)') + cmd('N(2)=0,T$(1,1)="",@(3)=0,@$(20)=""')
                 + cmd('DLOAD V "V";N(*),T$(*),@(*),@$(*)') + cmd("WAIT")
                 + cmd('PRINT N(2);T$(1,1);C;T$'))
    s.expect(got, " 9QWE 4LAST")


@session(80_000_000)
def variables_verify(s):
    save = cmd('A=5,BB=6') + cmd('DSAVE V "V";A,BB')
    s.expect(s.type(save + cmd('DVERIFY V "V";A,BB') + cmd("DSTAT$")), "00, OK,00,00")
    sh("mdel", "-i", s.card, "::V")
    s.expect(s.type(save + cmd("BB=7") + cmd('DVERIFY V "V";A,BB')), " ERROR 128")


@session(120_000_000)
def module(s):
    """DLOAD P adds a module, DSAVE P saves only that one."""
    got = s.type(cmd("10 PRINT 1") + cmd('DSAVE "A"') + cmd("NEW") + cmd("20 PRINT 2") + cmd('DLOAD P "A"')
                 + cmd('DVERIFY P "A"') + cmd('DSAVE P "B"') + cmd('DSAVE "C"') + cmd("DSTAT$"))
    s.expect(got, "00, OK,00,00")
    a, b, c = (s.data(n) for n in "ABC")
    s.check(a is not None and a == b, f"module {b}, want {a}")
    s.check(c is not None and c.endswith(b"\xff" + a) and len(c) == 2 * len(a) + 1, f"both {c}")


@session(130_000_000)
def module_in_program(s):
    got = s.type(cmd('10 "S":PRINT 1:END') + cmd('DSAVE "A"') + cmd("NEW")
                 + program("WAIT 0:A=3", 'DLOAD P "A"', "WAIT :PRINT A+5"))
    s.expect(got, f"{8:>26}")


@session(90_000_000)
def module_not_found(s):
    """A failed DLOAD P leaves the program."""
    got = s.type(cmd("10 PRINT 1") + cmd('DLOAD P "B.DAT"') + r"\c" + cmd('DSAVE "A"'))
    s.check(s.data("A") is not None and s.data("A")[-2:] == b"1\r", f"program {s.data('A')}")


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
    with tempfile.TemporaryDirectory() as t, ThreadPoolExecutor(JOBS) as ex:
        for name, errors in ex.map(lambda n: one(n, Path(t)), names or list(CASES)):
            print(f"{'FAIL' if errors else 'PASS'}   {name}" + "".join(f"\n         {e}" for e in errors), flush=True)
            failed += bool(errors)
    print(f"{len(names or CASES) - failed} of {len(names or CASES)} passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
