/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// Interface for the C hosts that step the model (src/ucsim/lh5801_model.c,
// used by uCsim and the test runner). The host calls these functions only,
// so it does not depend on the C names that Sail generates for the fields
// of cpu_state.
//
// Register numbers (src/ucsim/lh5801_model.c uses the same):
//   0 PC   1 S    2 X    3 Y    4 U    5 V    6 TM (9 bits)
//   7 A    8 T    9 IN   A IR (4 bits)   B PU   C PV   D DISP (1 bit each)
//   E HALT (1 bit, set by HLT)
// A value wider than the register is truncated. An unknown number reads 0
// and writes nothing.

val model_reg_get : bits(4) -> bits(16)
function model_reg_get(r) = {
    match r {
        0x0 => cpu.PC,
        0x1 => cpu.S,
        0x2 => cpu.X,
        0x3 => cpu.Y,
        0x4 => cpu.U,
        0x5 => cpu.V,
        0x6 => sail_zero_extend(cpu.TM, 16),
        0x7 => sail_zero_extend(cpu.A, 16),
        0x8 => sail_zero_extend(cpu.T.bits, 16),
        0x9 => sail_zero_extend(cpu.IN, 16),
        0xA => sail_zero_extend(cpu.IR, 16),
        0xB => sail_zero_extend(cpu.PU, 16),
        0xC => sail_zero_extend(cpu.PV, 16),
        0xD => sail_zero_extend(cpu.DISP, 16),
        0xE => sail_zero_extend(cpu.HALT, 16),
        _ => 0x0000,
    }
}

val model_reg_set : (bits(4), bits(16)) -> unit
function model_reg_set(r, v) = {
    match r {
        0x0 => cpu.PC = v,
        0x1 => cpu.S = v,
        0x2 => cpu.X = v,
        0x3 => cpu.Y = v,
        0x4 => cpu.U = v,
        0x5 => cpu.V = v,
        0x6 => cpu.TM = v[8 .. 0],
        0x7 => cpu.A = v[7 .. 0],
        0x8 => cpu.T = Mk_flags_b(v[7 .. 0]),
        0x9 => cpu.IN = v[7 .. 0],
        0xA => cpu.IR = v[3 .. 0],
        0xB => cpu.PU = v[0 .. 0],
        0xC => cpu.PV = v[0 .. 0],
        0xD => cpu.DISP = v[0 .. 0],
        0xE => cpu.HALT = v[0 .. 0],
        _ => (),
    }
}

// cpu_init, then the state that a host expects before its first step:
// P = pc, S = 0, T = 0, IN = FF (no key). Memory is not touched.
val model_reset : bits(16) -> unit
function model_reset(pc) = {
    cpu_init();
    cpu.PC = pc;
    cpu.S = 0x0000;
    cpu.T = Mk_flags_b(0x00);
    cpu.IN = 0xFF;
}
