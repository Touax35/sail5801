#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)
#
# BASIC sessions on the emulator with a CE-150, run without a window. Each
# session types a command and checks the paper (the SVG file): the colors and
# the box of the drawing. It needs the PC-1500 ROM and the CE-150 ROM in
# ../lhconf/rom, and the built emulator (make).
#
# Usage: test/ce150_sessions.sh [EMULATOR]   (default build/strict/cpu_sail)

EMU=${1:-build/strict/cpu_sail}
PC1500_ROM=${ROM_FILE:-../lhconf/rom/pc1500/PC-1500.ROM}
CE150_ROM=${CE150_ROM:-../lhconf/rom/ce150/CE-150.ROM}
for f in "$EMU" "$PC1500_ROM" "$CE150_ROM"; do
    [ -e "$f" ] || { echo "SKIP   missing $f"; exit 0; }
done
TMP=$(mktemp -d) || exit 1
trap 'rm -rf "$TMP"' EXIT
fail=0

# session NAME TEXT CYCLES EXPECTED
# EXPECTED is "COLORS BOX" from svgcheck: the stroke colors, then x0,y0,x1,y1.
session() {
    name=$1 text=$2 cycles=$3 want=$4
    "$EMU" --headless --turbo --ce150 --ce150-rom "$CE150_ROM" \
        --printer-svg "$TMP/$name.svg" --type "$text" --max-cycles "$cycles" \
        -b 0xC000,"$PC1500_ROM" >/dev/null 2>&1
    got=$(python3 -I - "$TMP/$name.svg" <<'PY'
import re, sys
try:
    s = open(sys.argv[1]).read()
except OSError:
    print("no-svg"); sys.exit()
colors = []
xs, ys = [], []
for m in re.finditer(r'stroke="(#[0-9a-f]{6})"[^>]* d="([^"]*)"', s):
    colors.append(m.group(1))
    n = list(map(int, re.findall(r'-?\d+', m.group(2))))
    xs += n[0::2]; ys += n[1::2]
if not xs:
    print("empty"); sys.exit()
print(",".join(colors), min(xs), min(ys), max(xs), max(ys))
PY
)
    if [ "$got" = "$want" ]; then
        echo "PASS   $name"
    else
        echo "FAIL   $name: got '$got', want '$want'"
        fail=1
    fi
}

COLD='\w\o\w\d\wNEW0\n\w\w\w'
WAIT='\w\w\w\w\w\w\w\w\w\w\w\w'
session lprint_a "${COLD}LPRINT \"A\"\\n$WAIT" 60000000 "#34343e 45 88 53 100"
session color2 "${COLD}COLOR 2\\nLPRINT \"HI\"\\n$WAIT" 120000000 "#2c7358 45 88 63 100"
session color3 "${COLD}COLOR 3\\nLPRINT \"HELLO\"\\n$WAIT" 120000000 "#ae4652 45 88 101 100"
session graph_line "${COLD}GRAPH\\nLINE (0,0)-(100,0)-(100,-60)-(0,-60)-(0,0)\\nLINE (0,0)-(100,-60)\\nTEXT\\n$WAIT$WAIT" 200000000 "#34343e 45 100 145 160"
# LF n feeds the paper by n lines, LF -n pulls it back (reverse feed): the second A is below or above the first.
session lf_forward "${COLD}LPRINT \"A\"\\nLF 2\\nLPRINT \"A\"\\n$WAIT$WAIT" 200000000 "#34343e 45 88 53 160"
session lf_back "${COLD}LPRINT \"A\"\\nLF -2\\nLPRINT \"A\"\\n$WAIT$WAIT" 200000000 "#34343e 45 68 53 100"
exit $fail
