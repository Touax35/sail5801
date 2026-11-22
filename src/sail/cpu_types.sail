/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

function flags_to_bits (f) = {
    0b000 @ f[H] @ f[V] @ f[Z] @ f[IE] @ f[C]
}

register f : flags_b
function bits_to_flags (b) = {
    f[H]  = b[4];
    f[V]  = b[3];
    f[Z]  = b[2];
    f[IE] = b[1];
    f[C]  = b[0];
    f
}

function cpu_init() = {
    cpu.A = 0x00;
    cpu.X = 0x0000;
    cpu.Y = 0x0000;
    cpu.U = 0x0000;
    cpu.V = 0x0000;
    cpu.TM = 0b000000000;
    cpu.TMDIV = 0b000000;
    cpu.PU = 0b0;
    cpu.PV = 0b0;
    cpu.DISP = 0b0;
    // RESET also resets IE and the interrupt flipflops IR0 to IR2
    // (Chapter 2, RESET pin).
    cpu.IR = 0x0;
    cpu.HALT = 0b0;
    reset_IE();
}

// H
function check_H(d) = {
    if d == 0x00 then {
        cpu.T[H] = 0b0;
    } else {
        cpu.T[H] = 0b1;
    };
}
function _set_H_0b1() = {
    cpu.T[H] = 0b1;
}
function _set_H_d(d) = {
    cpu.T[H] = d;
}
function reset_H() = {
    cpu.T[H] = 0b0;
}

// V
function check_V(v) = {
    if v == 0b1 then {
      cpu.T[V] = 0b1;
    } else {
      cpu.T[V] = 0b0;
    };
}
function _set_V_0b1() = {
    cpu.T[V] = 0b1;
}
function _set_V_d(d) = {
    cpu.T[V] = d;
}
function reset_V() = {
    cpu.T[V] = 0b0;
}

// Z
function check_Z(d) = {
    if d == 0x00 then {
        cpu.T[Z] = 0b1;
    } else {
        cpu.T[Z] = 0b0;
    };
}
function _set_Z_0b1() = {
    cpu.T[Z] = 0b1;
}
function _set_Z_d(d) = {
    cpu.T[Z] = d;
}
function reset_Z() = {
    cpu.T[Z] = 0b0;
}

// IE
function _set_IE_0b1() = {
    cpu.T[IE] = 0b1;
}
function _set_IE_d(d) = {
    cpu.T[IE] = d;
}
function reset_IE() = {
    cpu.T[IE] = 0b0;
}

// C
function check_C(d) = {
    cpu.T[C] = d;
}
function _set_C_0b1() = {
    cpu.T[C] = 0b1;
}
function _set_C_d(d) = {
    cpu.T[C] = d;
}
function reset_C() = {
    cpu.T[C] = 0b0;
}
