/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

default Order dec
$include <prelude.sail>
$include <string.sail>
$include <arith.sail>


// Configuration
// "log_*" are use to output (on stdout) the json of the corresponding json object
// "force_IN_from_reference" when true, read the IN port of the cpu from the content of the reference file
//   when false, IN port is read from the keyboard 
let force_IN_from_reference : bool = false
// "asm_use_litteral" immediate 16bits values are replaced by "a" "b", immediate 8bits by "i"
let asm_use_litteral : bool = true

// Build options (V_REGISTER, NEW_MNEMONICS, VEJ_ON_INTERRUPT_VECTORS)
$include "cpu_config.sail"

// Headers
$include "cpu_string_h.sail"
$include "cpu_types_h.sail"
$include "cpu_function_h.sail"
$include "cpu_bus_h.sail"
$include "cpu_debug_h.sail"
$include "cpu_asm_h.sail"

// Support functions
$include "cpu_debug.sail"
$include "cpu_types.sail"
$include "cpu_string.sail"
$include "cpu_function.sail"
$include "cpu_bus.sail"
$include "cpu_asm.sail"

// Instructions
$include "cpu_instruction.sail"

// Execution
register json_assembler : string
val cpu_run : unit -> unit
val main : unit -> unit
val interrupt : bits(4) -> unit

function interrupt(ir) = {
    let ir1 : bits(4) = (ir & 0x2);
    if ((ir1 == 0x2) & (cpu.T[IE] == 0b1)) then {
		// Timer Interrupt Routine
        let t : bits(8) = 0b000 @ cpu.T[H] @ cpu.T[V] @ cpu.T[Z] @ cpu.T[IE] @ cpu.T[C];
        bus_write(ME0, cpu.S, t);
        cpu.S = sub16(cpu.S, 0x01);
        reset_IE();
        bus_write(ME0, cpu.S, cpu.PC[7..0]);
        cpu.S = sub16(cpu.S, 0x01);
        bus_write(ME0, cpu.S, cpu.PC[15..8]);
        cpu.S = sub16(cpu.S, 0x01);
        cpu.PC = bus_read(ME0, 0xFFFA) @ bus_read(ME0, 0xFFFB);
    };
}

val SDL_Delay = pure { _: "SDL_Delay_c" } : unit -> unit

function cpu_run() = {
    foreach (i from 0 to 255) {
        let code = get_slice_int(8, i, 0);

        // prepare PC
        cpu.PC = 0x4000;

        // put instruction at the beginning of the RAM
        bus_write(ME0, 0x4000, code);
        bus_write(ME0, 0x4001, 0x12);
        bus_write(ME0, 0x4002, 0x34);
        bus_write(ME0, 0x4003, 0x56);
        bus_write(ME0, 0x4004, 0x78);

        // decode the instruction
        var x : option(ast) = None();
        var instr : bits(8) = inst_read(0);
        x = decode(instr);

        match x {
            Some(instr) => {
                asm(instr);
                json_assembler = asm_to_csv();
                print(json_assembler); print("\n");
                cont = true;
            },
            None() => {
                cont = false
            },
        };
    };
    foreach (i from 0 to 255) {
        let code = get_slice_int(8, i, 0);

        // prepare PC
        cpu.PC = 0x4000;

        // put instruction at the beginning of the RAM
        bus_write(ME0, 0x4000, 0xFD);
        bus_write(ME0, 0x4001, code);
        bus_write(ME0, 0x4002, 0x12);
        bus_write(ME0, 0x4003, 0x34);
        bus_write(ME0, 0x4004, 0x56);
        bus_write(ME0, 0x4005, 0x78);

        // decode the instruction
        var x : option(ast) = None();
        var instr : bits(8) = inst_read(0);
        if instr == 0xFD then {
            asm_FD();
            cpu.PC = cpu.PC + 1;
            instr = inst_read(0);
            x = decode_FD(instr);
        } else {
            x = decode(instr);
        };

        match x {
            Some(instr) => {
                asm(instr);
                json_assembler = asm_to_csv();
                print(json_assembler); print("\n");
                cont = true;
            },
            None() => {
                cont = false
            },
        };
    };
}

function main() = {

    open_json_file("pockemul.json");
    cpu_init();
    mem_init();
    cpu.PC = bus_read(ME0, 0xFFFE) @ bus_read(ME0, 0xFFFF);
    cpu_run();
    print("Info: (main.sail) lh5801 quitting\n");
    close_json_file();
}
