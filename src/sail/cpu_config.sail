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
//   shows how to use an external file as reference and outputs a record for each instruction
//   the key pressed are taken from the reference

// "log_*" are use to output (on stdout) the json of the corresponding json object
// "force_IN_from_reference" when true, read the IN port of the cpu from the content of the reference file
//                           when false, IN port is read from the keyboard
$ifdef LOG_LEVEL_ALL
    let log_reference : bool = true
    let log_machine_state : bool = true
    let force_IN_from_reference : bool = true
$else
    // emulator mode, a little faster
    // no refrence are read, no log are produced, key pressed are taken from the keyboard
    let log_reference : bool = false
    let log_machine_state : bool = false
    let force_IN_from_reference : bool = false
$endif

// "asm_use_litteral" immediate 16bits values are replaced by "a" "b", immediate 8bits by "i"
let asm_use_litteral : bool = true
