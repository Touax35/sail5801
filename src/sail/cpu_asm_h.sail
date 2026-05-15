/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

struct asm_struct = {
    next_FD : bool,
    FD : bool,
    mnemonic : string,
    argc : nat, // range(0, 3),
    argv : vector(4, string),
    codec : nat,
    codev : vector(5, string),
}

// function need to build the assembler

// add FD prefix
val asm_FD : unit -> unit
// add mnemonic
val asm_mnemonic : string -> unit
// add low or high register or register
val asm_register_low : reg_e -> unit
val asm_register_high : reg_e -> unit
val asm_register : reg_e -> unit
// add special register A, S or P
val asm_register_aux : reg_aux_e -> unit
// add ME0 or ME1
val asm_me : ME_e -> unit
// add indirect to register
val asm_indirect : reg_e -> unit
// add indirect to absolute address
val asm_absolute : int -> unit
// add absolute address (use by JMP, SJP or LDI S (lds))
val asm_address : int -> unit
// add immediate (8 bits)
val asm_immediate : int -> unit
// add displacement
val asm_displacement : (bits(1), int) -> unit
// use by VEJ when operand is the instruction opcode
val asm_mnemonic_info : bits(8) -> unit

// generate a json record of the asm
val asm_to_json : unit -> string
// generate a csv record of the asm
val asm_to_csv : unit -> string

