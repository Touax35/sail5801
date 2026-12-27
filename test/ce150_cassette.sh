#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)
#
# Cassette sessions of the CE-150 on the emulator, without a window. A BASIC
# program is typed, saved with CSAVE to a tape file (.cmt) or to a sound file
# (.wav), and loaded with CLOAD in a new session. The program memory must be
# the same as when the program is typed in. If ../www.pc1500.com/hanoi.zip and
# unzip are there, the sound file of a real program is loaded too.
#
# It needs the PC-1500 ROM and the CE-150 ROM in ../lhconf/rom, and the built
# emulator (make). It takes about 8 minutes.
#
# Usage: test/ce150_cassette.sh [EMULATOR]   (default build/strict/cpu_sail)

EMU=${1:-build/strict/cpu_sail}
PC1500_ROM=${ROM_FILE:-../lhconf/rom/pc1500/PC-1500.ROM}
CE150_ROM=${CE150_ROM:-../lhconf/rom/ce150/CE-150.ROM}
for f in "$EMU" "$PC1500_ROM" "$CE150_ROM"; do
    [ -e "$f" ] || { echo "SKIP   missing $f"; exit 0; }
done
TMP=$(mktemp -d) || exit 1
trap 'rm -rf "$TMP"' EXIT
fail=0

COLD='\w\o\w\d\wNEW0\n\w\w\w'
w() { n=$1; s=''; while [ "$n" -gt 0 ]; do s="$s\\w"; n=$((n - 1)); done; printf '%s' "$s"; }
# The BASIC program is stored from 40C5H. Print its first bytes.
dump() { grep '^40C0H:' "$1"; }

run() {    # run OUTFILE CYCLES TEXT [EMULATOR OPTIONS]
    out=$1 cycles=$2 text=$3
    shift 3
    "$EMU" --headless --turbo --ce150 --ce150-rom "$CE150_ROM" "$@" --type "$text" \
        --max-cycles "$cycles" --dump 0x40C0,0x40 -b 0xC000,"$PC1500_ROM" > "$out" 2>&1
}

check() {  # check NAME WANT GOT
    if [ "$2" = "$3" ] && [ -n "$3" ]; then
        echo "PASS   $1"
    else
        echo "FAIL   $1: got '$3', want '$2'"
        fail=1
    fi
}

PROG='10 PRINT "HI"'
run "$TMP/typed.txt" 60000000 "${COLD}$PROG\\n$(w 16)"
want=$(dump "$TMP/typed.txt")

for ext in cmt wav; do
    run "$TMP/save.$ext.txt" 100000000 "${COLD}$PROG\\n\\w\\wCSAVE \"X\"\\n$(w 16)" --tape-out "$TMP/tape.$ext"
    run "$TMP/load.$ext.txt" 120000000 "${COLD}CLOAD \"X\"\\n$(w 40)" --tape-in "$TMP/tape.$ext"
    check "cassette_$ext" "$want" "$(dump "$TMP/load.$ext.txt")"
done

# A real program from www.pc1500.com, as a sound file (5000 Hz, 8 bit).
if [ -e ../www.pc1500.com/hanoi.zip ] && command -v unzip >/dev/null; then
    mkdir "$TMP/hanoi" && unzip -q -o ../www.pc1500.com/hanoi.zip -d "$TMP/hanoi"
    wav=$(find "$TMP/hanoi" -iname 'hanoi.wav' | head -1)
    run "$TMP/hanoi.txt" 300000000 "${COLD}CLOAD\\n$(w 100)" --tape-in "$wav"
    # line 7 of the program is "HANOI TOWERS: the bytes 48 41 4E 4F 49 are in program memory
    got=$(dump "$TMP/hanoi.txt" | grep -c '48 41 4E 4F 49')
    check "cassette_real_wav" 1 "$got"
else
    echo "SKIP   cassette_real_wav (no ../www.pc1500.com/hanoi.zip)"
fi
exit $fail
