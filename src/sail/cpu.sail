/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

default Order dec
$include <prelude.sail>
$include <string.sail>
$include <arith.sail>

// Configuration
// LOG_LEVEL_ALL
//   shows how to use an external file as reference and outputs a record for each instruction
//   the key pressed are taken from the reference
// $define LOG_LEVEL_ALL // UNCOMMENT for more log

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
let log_use_new_mnemonic : bool = false
$define V_REGISTER

// Headers
$include "cpu_string_h.sail"
$include "cpu_types_h.sail"
$include "cpu_function_h.sail"
$include "cpu_bus_h.sail"
$include "cpu_asm_h.sail"
$include "cpu_debug_h.sail"

// Support functions
$ifdef LOG_LEVEL_ALL
    $include "cpu_debug.sail"
$else
    function log_bus_access(me, access, data) = { let a : int = 0;}
    function start_log_bus_access() = { let a : int = 0;}
    function end_log_bus_access() = { let a : int = 0;}
$endif
$include "cpu_types.sail"
$include "cpu_string.sail"
$include "cpu_function.sail"
$include "cpu_bus.sail"
$include "cpu_asm.sail"

// Instructions
$include "cpu_instruction.sail"

// Execution
register json_assembler : string
val fetch_decode_execute : unit -> int // invalid return 0 cycle
val cpu_run : int -> unit
val main : unit -> unit
val interrupt : bits(4) -> unit

function interrupt(ir) = {
    if (cpu.T[IE] == 0b1) then {
        var vector_addr : bits(16) = 0x0000;
        var handled : bool = false;

        /* Check timer interrupt (IR[1]) - vector FFFA/FFFB */
        if ((ir & 0x2) == 0x2) then {
            vector_addr = 0xFFFA;
            handled = true;
        }
        /* Check non-maskable interrupt (IR[0]) - vector FFFC/FFFD */
        else if ((ir & 0x1) == 0x1) then {
            vector_addr = 0xFFFC;
            handled = true;
        }
        /* Check interrupt 2 (IR[2]) - vector FFF8/FFF9 */
        else if ((ir & 0x4) == 0x4) then {
            vector_addr = 0xFFF8;
            handled = true;
        }
        /* Check interrupt 3 (IR[3]) - vector FFF6/FFF7 */
        else if ((ir & 0x8) == 0x8) then {
            vector_addr = 0xFFF6;
            handled = true;
        };

        if (handled) then {
            /* Save T register (flags) */
            let t : bits(8) = 0b000 @ cpu.T[H] @ cpu.T[V] @ cpu.T[Z] @ cpu.T[IE] @ cpu.T[C];
            bus_write(ME0, cpu.S, t);
            cpu.S = sub16(cpu.S, 0x01);

            /* Clear IE flag */
            reset_IE();

            /* Save PC (low byte then high byte) */
            bus_write(ME0, cpu.S, cpu.PC[7..0]);
            cpu.S = sub16(cpu.S, 0x01);
            bus_write(ME0, cpu.S, cpu.PC[15..8]);
            cpu.S = sub16(cpu.S, 0x01);

            /* Jump to interrupt vector */
            cpu.PC = bus_read(ME0, vector_addr) @ bus_read(ME0, vector_addr + 1);
        };
    };
}

val SDL_Delay = pure { _: "SDL_Delay_c" } : unit -> unit

// One instruction. Returns the cycle count, 0 for an illegal opcode,
// and a negative value when decode fails. Hosts such as uCsim call this
// directly; cpu_run is the standalone loop.
function fetch_decode_execute() = {
    var cycle : int = 0;
    var x : option(ast) = None();
    interrupt(cpu.IR);
    var instr : bits(8) = inst_read(0);
    if instr == 0xFD then {
        asm_FD(); // notify the FD prefix to the assembler
        cpu.PC = cpu.PC + 1;
        instr = inst_read(0);
        x = decode_FD(instr);
    } else {
        x = decode(instr);
    };
    match x {
        Some(instr) => {
            // asm should be before the execute since execute modifies the PC.
            // log_machine_state is constant-folded from the build mode.
            if log_machine_state then {
                asm(instr);
            };
            cycle = execute(instr);
            if log_machine_state then {
                json_assembler = asm_to_json();
            };
        },
        None() => {
            cycle = 0 - 1;
        },
    };
    return cycle;
}

$ifdef LOG_LEVEL_ALL
    function cpu_run(limit) = {
        cycle : int = 0;
        cont : bool = true;
        about_to_quit : bool = false;
        while cont do {
            SDL_Delay();
            cont = false;
    
            cont = json_read_expected_cpu_registers();
            if cont then {
                if log_reference then {
                    print("{");
                    print(json_cpu_registers(expected));
                    print("}\n");
                };
        
                start_log_bus_access();
                cpu.IN = expected.IN;
                cpu.IR = expected.IR;    
                let c : int = fetch_decode_execute();
                end_log_bus_access();

                // log machine state in json format
                if log_machine_state then {
                    print("{");
                    print(json_cpu_registers(cpu));
                    print(", ");
                    print(json_assembler);
                    print(", ");
                    print(json_log_access_elements());
                    print("}\n");
                };

                cycle = cycle + c;
                if c <= 0 then {
                    cont = false
                } else if cycle < limit then {
                    cont = true
                };
        
                if (about_to_quit == false) then {
                    if (json_compare_against_expected(cpu) == false) then {
                        print("-----------------------------------------------------\n");
                        about_to_quit = true;
                        cycle = limit - 20;
                    };
                };
            }
        }
    }
$else // not LOG_LEVEL_ALL
    function cpu_run(limit) = {
        var time : int = 0;
        var cycle : int = 0;
        var cont : bool = true;

        while cont do {
            SDL_Delay();
            let c : int = fetch_decode_execute();
            // Illegal opcodes return 0 and are skipped, matching the
            // previous emulator loop. Only a failed decode stops the run.
            if c < 0 then {
                cont = false;
            } else {
                cycle = cycle + c;
                cont = true;
            };
            if cycle > 1300000 then {
                time = time + 1;
                print_int("time ", time);
                cycle = cycle - 1300000;
            };
        }
    }
$endif

function main() = {

    open_json_file("pockemul.json");
    cpu_init();
    mem_init();
    cpu.PC = bus_read(ME0, 0xFFFE) @ bus_read(ME0, 0xFFFF);
    cpu_run(16777216);  // (0x0000000001000000);
    print("Info: (main.sail) lh5801 quitting\n");
    close_json_file();
}
