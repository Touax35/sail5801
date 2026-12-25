/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* 8-bit addition with carry and flag setting */
/*
 * Computes: result = operand1 + operand2 + carry
 * Sets flags in environment term cpu.T:
 *   cpu.T[C] ← carry out from bit 7 (r[1]).
 *   cpu.T[Z] ← 1 if result == 0x00, else 0.
 *   cpu.T[H] ← 1 if carry from bit 3 to bit 4 (h[4]), else 0.
 *   cpu.T[V] ← 1 if signed overflow occurs (v[3] ≠ r[1]), else 0.
 */

/* 8-bit BCD (decimal) adjusted add */
/*
 * First performs 8‑bit add with carry, capturing cpu.T[C] and cpu.T[H].
 * Then applies DAA‑style correction by adding:
 *   0x9A if C=0 and H=0,
 *   0xA0 if C=0 and H=1,
 *   0xFA if C=1 and H=0.
 */

/* 8-bit subtraction with carry */
/*
 * Implements sub(operand1, operand2, carry) as:
 *   operand1 - operand2 - (1 - carry)
 * via two’s‑complement: add_and_flags(operand1, ~operand2, carry). C = 1 means no borrow.
 */

/* 8-bit decimal‑adjusted subtraction */
/*
 * Reuses decimaladd(operand1, ~operand2, carry) to perform BCD‑style subtraction.
 */

/* 16-bit signed arithmetic */
/*
 * add16(operand16, operand8):
 *   Performs signed(operand16) + signed(zero_extend(operand8,16)), then truncates to 16 bits.
 * sub16(operand16, operand8):
 *   Performs signed(operand16) - signed(zero_extend(operand8,16)), then truncates to 16 bits.
 */

/* 8-bit signed arithmetic */
/*
 * add8(operand1, operand2):
 *   signed(operand1) + signed(operand2), truncated to 8 bits.
 * sub8(operand1, operand2):
 *   signed(operand1) - signed(operand2), truncated to 8 bits.
 */

// 8   7  6  5   4  3  2  1  0
//               0  0  0  0  c0
//               0  a3 a2 a1 a0
//               0  b3 b2 b1 b0
//              ---------------
//              [h4]h3 h2 h1 h0
//     0  a6 a5 a4
//     0  b6 b5 b4
//    ------------
//    [v7]v6 v5 v4
// 0   a7
// 0   b7
// ------
// [r8]r7

function add_and_flags(operand1, operand2, carry) = {
    let c : bits(1) = carry;
    let h : bits(5) = (0b0 @ operand1[3..0]) + (0b0 @ operand2[3..0]) + (0b0000 @ c);
    let v : bits(4) = (0b0 @ operand1[6..4]) + (0b0 @ operand2[6..4]) + (0b000 @ h[4]);
    let r : bits(2) = (0b0 @ operand1[7]) + (0b0 @ operand2[7]) + (0b0 @ v[3]);

    // result
    let result : bits(8) = r[0] @ v[2..0] @ h[3..0];
    // flags
    check_C(r[1]);
    check_Z(result);
    // H flag (Half-carry: carry from bit 3 to bit 4)
    set_H(h[4]);
    // cpu.V Flag (Overflow: v7 carry from bit 6 to bit 7
    //                   r8 carry from bit 7 to bit 8
    //                   if v7 /= r8 => overflow
    if v[3] == r[1] then {
      reset_V();
    } else {
      set_V();
    };
    result;
}

function decimaladd_and_flags(operand1, operand2, carry) = {
    cpu.A = add_and_flags(operand1, operand2, carry);
    if (cpu.T[C] == 0b0) & (cpu.T[H] == 0b0) then {
      cpu.A = cpu.A + 0x9A;
    } else if (cpu.T[C] == 0b0) & (cpu.T[H] == 0b1) then {
      cpu.A = cpu.A + 0xA0;
    } else if (cpu.T[C] == 0b1) & (cpu.T[H] == 0b0) then {
      cpu.A = cpu.A + 0xFA;
    };
}

function sub_and_flags(operand1, operand2, carry) = {
    add_and_flags(operand1, not_vec(operand2), carry)
}

function decimalsub_and_flags(operand1, operand2, carry) = {
    decimaladd_and_flags(operand1, not_vec(operand2), carry)
}

function add16(operand16, operand8) = {
    get_slice_int(16, signed(operand16) + signed(sail_zero_extend(operand8, 16)), 0);
}

function sub16(operand16, operand8) = {
    get_slice_int(16, signed(operand16) - signed(sail_zero_extend(operand8, 16)), 0);
}

function add8(operand1, operand2) = {
    get_slice_int(8, signed(operand1) + signed(operand2), 0);
}

function sub8(operand1, operand2) = {
    get_slice_int(8, signed(operand1) - signed(operand2), 0);
}
