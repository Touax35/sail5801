#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Tests of src/c/tram_iec.c, the VC 1541 drives of the emulator (V-1 to V-8 of
VC1541-SPECIFICATION.md). A controller in Python moves the lines, one microsecond at a time.
Needs ../pc1500/devices/vc1541 for the microprogram. usage: test/tram_iec_test.py"""
import ctypes, os, subprocess, sys, tempfile

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
VC = os.path.join(ROOT, "../pc1500/devices/vc1541")
ATN, CLK, DATA = 1, 2, 4

if not os.path.exists(os.path.join(VC, "ucode/dos.uc")):
    print("SKIP no ../pc1500/devices/vc1541")
    sys.exit(0)
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(VC, "tools"))
from d64 import D64, SIZE

tmp = tempfile.mkdtemp()
subprocess.run([sys.executable, os.path.join(ROOT, "tools/gen_vc_ucode.py"), VC, tmp + "/vc_ucode.h"], check=True)
subprocess.run(["cc", "-O2", "-shared", "-fPIC", "-I" + tmp, "-o", tmp + "/libiec.so",
                os.path.join(ROOT, "src/c/tram_iec.c")], check=True)
lib = ctypes.CDLL(tmp + "/libiec.so")
lib.tram_iec_open.argtypes = [ctypes.c_char_p, ctypes.c_char_p]
lib.tram_iec_us.restype = ctypes.c_uint
lib.tram_iec_violations.restype = ctypes.c_ulong


class Timeout(Exception):
    pass


class Host:
    """The controller. pull holds the lines that it pulls low."""

    def __init__(self):
        self.pull, self.lines = 0, 7

    def us(self, n=1):
        for _ in range(n):
            self.lines = lib.tram_iec_us(self.pull)

    def wait(self, line, level, limit=3000000):
        for i in range(limit):
            if bool(self.lines & line) == level:
                return i
            self.us()
        raise Timeout("line %d stays %s" % (line, "low" if level else "released"))

    def set(self, line, low):
        self.pull = self.pull | line if low else self.pull & ~line

    def send(self, byte, last=False):
        """The controller talks (VC-6, VC-11). It holds CLK low before and after."""
        self.set(CLK, False)
        self.wait(DATA, True)
        if last:
            self.wait(DATA, False, 1000)
            self.wait(DATA, True, 1000)
        self.us(40)
        self.set(CLK, True)
        for i in range(8):
            self.us(10)
            self.set(DATA, not byte >> i & 1)
            self.us(70)
            self.set(CLK, False)
            self.us(70)
            self.set(CLK, True)
            self.set(DATA, False)
        self.us(5)
        self.wait(DATA, False, 1000)
        self.us(110)

    def attention(self, *bytes_):
        """Command bytes under ATN. Returns False if no device pulls DATA low (VC-14)."""
        self.set(ATN, True)
        self.set(CLK, True)
        self.set(DATA, False)
        self.us(1000)
        if self.lines & DATA:
            return False
        for b in bytes_:
            self.send(b)
        return True

    def release(self):
        self.set(ATN, False)
        self.us(20)
        self.set(CLK, False)
        self.us(100)

    def write(self, dev, sec, data):
        self.attention(0x20 + dev, sec)
        self.set(ATN, False)
        self.us(30)
        for i, b in enumerate(data):
            self.send(b, i == len(data) - 1)
        self.us(30)
        self.attention(0x3F)
        self.release()

    def receive(self):
        """One byte as listener. Returns (byte, last)."""
        last = False
        self.wait(CLK, True)
        self.us(30)
        self.set(DATA, False)
        try:
            self.wait(CLK, False, 200)
        except Timeout:
            last = True
            self.set(DATA, True)
            self.us(60)
            self.set(DATA, False)
            self.wait(CLK, False, 1000)
        byte = 0
        for i in range(8):
            self.wait(CLK, True, 1000)
            byte |= bool(self.lines & DATA) << i
            self.wait(CLK, False, 1000)
        self.set(DATA, True)
        self.us(10)
        return byte, last

    def read(self, dev, chan):
        """TALK, the turnaround (VC-18) and the bytes. None: the drive sends nothing (VC-13)."""
        self.attention(0x40 + dev, 0x60 + chan)
        self.set(DATA, True)
        self.set(ATN, False)
        self.set(CLK, False)
        self.us(5)
        self.wait(CLK, False)
        out = bytearray()
        try:
            self.wait(CLK, True)               # the talker is ready, after any time (VC-19)
            while True:
                b, last = self.receive()
                out.append(b)
                if last:
                    break
        except Timeout:
            pass
        self.us(50)
        self.set(DATA, False)
        self.attention(0x5F)
        self.release()
        return bytes(out) if out else None

    def open(self, dev, chan, name):
        self.write(dev, 0xF0 + chan, name)

    def close(self, dev, chan):
        self.attention(0x20 + dev, 0xE0 + chan)
        self.attention(0x3F)
        self.release()

    def command(self, dev, text):
        self.write(dev, 0x6F, text)

    def status(self, dev):
        return self.read(dev, 15)


bad = 0


def check(name, got, want):
    global bad
    ok = got == want
    bad += not ok
    print(("PASS: " if ok else "FAIL: ") + name + ("" if ok else " got %r, want %r" % (got, want)))


def main():
    disks = []
    for i in range(2):
        disks.append("%s/d%d.d64" % (tmp, i))
        open(disks[i], "wb").write(bytes(SIZE))
    check("no disk files: open", lib.tram_iec_open(disks[0].encode(), disks[1].encode()), 0)
    h = Host()
    h.us(20000)
    h.set(ATN, True)
    check("V-1 DATA goes low within 1000 us", h.wait(DATA, False, 1000) < 1000, True)
    h.set(ATN, False)
    h.us(200)
    check("V-2 status after power-on", h.status(8), b"73,CBM DOS V2.6 1541,00,00\r")
    check("V-2 status again", h.status(8), b"00, OK,00,00\r")
    h.command(8, b"N:TESTDISK,TS")
    check("V-3 NEW", h.status(8), b"00, OK,00,00\r")
    d = open(disks[0], "rb").read()
    check("V-3 track 18 block 0", d[0x16500:0x16508], bytes([0x12, 1, 0x41, 0, 0x15, 0xFF, 0xFF, 0x1F]))
    check("V-3 name and ID", (d[0x16590:0x16598], d[0x165A2:0x165A4]), (b"TESTDISK", b"TS"))
    h.open(8, 0, b"$")
    listing = h.read(8, 0)
    h.close(8, 0)
    check("V-4 directory: start", listing[:2], b"\x01\x04")
    check("V-4 directory: 664 blocks free", listing[-32:-30], b"\x98\x02")
    check("V-4 directory: end", listing[-3:], b"\x00\x00\x00")

    for n in (3, 253, 254, 255, 508):
        data = bytes((i * 7 + n) & 255 for i in range(n))
        h.open(8, 1, b"F%d" % n)
        h.write(8, 0x61, data)
        h.close(8, 1)
        h.open(8, 0, b"F%d" % n)
        got = h.read(8, 0)
        h.close(8, 0)
        check("V-5 file of %d bytes" % n, got, data)
    D = D64(open(disks[0], "rb").read())
    check("V-5 the image checks", getattr(D, "check", lambda: [])() or [], [])

    h.open(8, 2, b"NOSUCH,S,R")
    check("V-6 no data", h.read(8, 2), None)
    check("V-6 status", h.status(8), b"62,FILE NOT FOUND,00,00\r")
    h.close(8, 2)

    h.open(8, 2, b"REL,L," + bytes([80]))
    h.command(8, b"P" + bytes([0x62, 20, 0, 1]))
    h.status(8)
    h.write(8, 0x62, b"TWENTY\r")
    h.command(8, b"P" + bytes([0x62, 19, 0, 1]))
    r = h.read(8, 2)
    check("V-7 record 19 starts with FFH", r[:1], b"\xff")
    h.command(8, b"P" + bytes([0x62, 20, 0, 1]))
    check("V-7 record 20", h.read(8, 2), b"TWENTY\r")
    h.close(8, 2)

    h.command(8, b"M-W" + bytes([0x77, 0, 2, 0x2A, 0x4A]))
    h.us(2000)
    check("V-8 answers on 10", h.status(10), b"00, OK,00,00\r")
    h.attention(0x28)
    check("V-8 not on 8 any more: DATA is released", bool(h.lines & DATA), True)
    h.release()
    check("drive 9 has its own status", h.status(9), b"73,CBM DOS V2.6 1541,00,00\r")

    lib.tram_iec_reset()
    h.pull = 0
    h.us(20000)
    check("V-8 back on 8 after a reset", h.status(8), b"73,CBM DOS V2.6 1541,00,00\r")
    check("no bus time violation", lib.tram_iec_violations(), 0)
    lib.tram_iec_close()
    sys.exit(1 if bad else 0)


main()
