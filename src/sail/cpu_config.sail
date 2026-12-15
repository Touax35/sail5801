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
//     Also adds SIN, SDE, LIN and LDE on ME1 (FD 41 to FD 77): the FD
//     prefix moves the memory access to ME1, as it does for the other
//     (X), (Y) and (U) instructions.
//     Also decodes F8, FA, FC and FE as VEJ. The manual stops VEJ at F6,
//     because FFF8 to FFFF contain the interrupt and reset vectors.
//
//   NEW_MNEMONICS
//     Changes the disassembly only. The immediate instructions on A get the
//     mnemonic of the instruction without immediate (ADI A,i becomes adc i).

$ifdef NEW_MNEMONICS
let log_use_new_mnemonic : bool = true
$else
let log_use_new_mnemonic : bool = false
$endif

// LOG_LEVEL_ALL (make LOG_LEVEL_ALL=1, emulator only)
//   Compares the model with a PockEmul trace, pockemul.json, which has one
//   JSON record of the registers for each instruction. The IN port and the
//   interrupt requests come from the trace, not from the keyboard. Each
//   instruction prints the state of the model as JSON, and the run stops
//   soon after the first difference.
//   Without the option, the trace code is not built (the C side in
//   src/c/cpu_rts.c neither), and nothing opens pockemul.json.
//
// log_level_all is the same choice for the code inside a function body,
// where Sail does not accept $ifdef. Its value is fixed at compile time.
$ifdef LOG_LEVEL_ALL
let log_level_all : bool = true
$else
let log_level_all : bool = false
$endif

// "asm_use_litteral" immediate 16bits values are replaced by "a" "b", immediate 8bits by "i"
let asm_use_litteral : bool = true
