#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""gen_vc_ucode.py VC1541DIR OUT.h: the microprogram of the VC 1541 drives as a C array.

VC1541DIR is pc1500/devices/vc1541. Without it the array is empty and --tram-d64 gives an error."""
import os, sys

src, out = sys.argv[1], sys.argv[2]
words = []
if os.path.exists(os.path.join(src, "ucode", "dos.uc")):
    sys.path.insert(0, os.path.join(src, "tools"))
    sys.dont_write_bytecode = True
    import vcasm
    words = vcasm.assemble(open(os.path.join(src, "ucode", "dos.uc")).read(), "dos.uc")[0]
with open(out, "w") as f:
    f.write("/* Made by tools/gen_vc_ucode.py. Do not change. */\n")
    f.write("#define VC_UCODE_WORDS %d\n" % len(words))
    f.write("static const unsigned short vc_ucode[%d] = {\n" % max(len(words), 1))
    for i in range(0, len(words), 12):
        f.write("    " + " ".join("0x%04X," % w for w in words[i:i + 12]) + "\n")
    f.write("    %s};\n" % ("" if words else "0 "))
