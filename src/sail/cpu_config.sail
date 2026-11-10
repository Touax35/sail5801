/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// Build options.
//
// With no option, the model is strictly the LH5801 of the "Sharp pocket
// computer PC-1500 Technical Reference Manual": an opcode that the manual
// does not give is decoded as INVALID.
//
// Each extension is off by default. Turn it on from the command line
// (sail -D NAME, or make NAME=1). Do not $define an option in a source file.
//
//   V_REGISTER
//     Adds the instructions of a fourth 16-bit register, V. In the opcodes,
//     V takes the register number 3, which the manual does not use.
//
//   VEJ_ON_INTERRUPT_VECTORS
//     Decodes F8, FA, FC and FE as VEJ. The manual stops VEJ at F6, because
//     FFF8 to FFFF contain the interrupt and reset vectors.
//
//   NEW_MNEMONICS
//     Changes the disassembly only. The immediate instructions on A get the
//     mnemonic of the instruction without immediate (ADI A,i becomes adc i).

$ifdef NEW_MNEMONICS
let log_use_new_mnemonic : bool = true
$else
let log_use_new_mnemonic : bool = false
$endif
