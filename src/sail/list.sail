/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

default Order dec
$include <prelude.sail>
$include <string.sail>
$include <arith.sail>


// The instruction table (make list, make isa): the LH5801 on the flat bus.
$include "cpu_core_h.sail"
$include "bus_flat.sail"
$include "cpu_core.sail"

// Execution
val cpu_run : unit -> unit
val main : unit -> unit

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
    cpu.PC = bus_read(ME0, 0xFFFE) @ bus_read(ME0, 0xFFFF);
    cpu_run();
    print("Info: (main.sail) lh5801 quitting\n");
    close_json_file();
}
