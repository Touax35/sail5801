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

// Build options (V_REGISTER, NEW_MNEMONICS, VEJ_ON_INTERRUPT_VECTORS)
$include "cpu_config.sail"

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

// Push T, reset IE, push PC, and jump through the vector at vh (high
// byte) and vh + 1 (low byte). The three interrupts use this sequence.
val interrupt_enter : bits(16) -> unit
function interrupt_enter(vh) = {
    let t : bits(8) = 0b000 @ cpu.T[H] @ cpu.T[V] @ cpu.T[Z] @ cpu.T[IE] @ cpu.T[C];
    bus_write(ME0, cpu.S, t);
    cpu.S = sub16(cpu.S, 0x01);
    reset_IE();
    bus_write(ME0, cpu.S, cpu.PC[7..0]);
    cpu.S = sub16(cpu.S, 0x01);
    bus_write(ME0, cpu.S, cpu.PC[15..8]);
    cpu.S = sub16(cpu.S, 0x01);
    cpu.PC = bus_read(ME0, vh) @ bus_read(ME0, vh + 0x0001);
}

// IR0 non-maskable (FFFC), IR1 timer (FFFA), IR2 maskable (FFF8), in
// this order of priority. IE gates IR1 and IR2 only. The flipflop of the
// interrupt that is served is reset.
function interrupt(ir) = {
    if ir[0] == 0b1 then {
        cpu.IR[0] = 0b0;
        interrupt_enter(0xFFFC);
    } else if (ir[1] == 0b1) & (cpu.T[IE] == 0b1) then {
        cpu.IR[1] = 0b0;
        interrupt_enter(0xFFFA);
    } else if (ir[2] == 0b1) & (cpu.T[IE] == 0b1) then {
        cpu.IR[2] = 0b0;
        interrupt_enter(0xFFF8);
    };
}

val SDL_Delay = pure { _: "SDL_Delay_c" } : unit -> unit
// Holds the standalone emulator to the speed of the CPU: called once for
// each slice of about 10 ms of emulated time (cycles of the slice), it
// sleeps while the emulation is ahead of the host clock.
val host_throttle_c = impure { _: "host_throttle_c" } : bits(32) -> unit
let throttle_slice : int = 13000 // cycles, 10 ms at 1.3 MHz
// Host inputs of the standalone emulator, read once per instruction:
// bit 0 = ON/BREAK key level (LH5810 PB7), bit 1 = ALL RESET request.
val host_poll_c = impure { _: "host_poll_c" } : unit -> bits(8)
// Called once after mem_init, before the first instruction: the host may
// fill memory (for example a program in a RAM module) that mem_init would
// otherwise overwrite.
val host_mem_ready_c = impure { _: "host_mem_ready_c" } : unit -> unit

// ALL RESET of the PC-1500: the switch drives the RESET input of the CPU
// and of the LH5810 (service manual, reset network).
// CPU (Chapter 2, RESET pin): IE, IR0 to IR2, PU and PV are reset, and P is
// loaded from FFFE (high) and FFFF (low). The other registers and the
// memory keep their contents.
val cpu_reset : unit -> unit
function cpu_reset() = {
    reset_IE();
    cpu.IR = 0x0;
    cpu.PU = 0b0;
    cpu.PV = 0b0;
    lh5810_reset();
    cpu.PC = bus_read(ME0, 0xFFFE) @ bus_read(ME0, 0xFFFF);
}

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
        var slice_cycle : int = 0;
        var cont : bool = true;

        while cont do {
            let host : bits(8) = host_poll_c();
            if host[1] == 0b1 then {
                cpu_reset();
            };
            lh5810_set_pb7(host[0]);
            let c : int = fetch_decode_execute();
            // Illegal opcodes return 0 and are skipped, matching the
            // previous emulator loop. Only a failed decode stops the run.
            if c < 0 then {
                cont = false;
            } else {
                cycle = cycle + c;
                slice_cycle = slice_cycle + c;
                cont = true;
            };
            if slice_cycle >= throttle_slice then {
                host_throttle_c(get_slice_int(32, slice_cycle, 0));
                slice_cycle = 0;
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
    host_mem_ready_c();
    pc1500_io.PB7 = 0b0;
    lh5810_reset();
    cpu.PC = bus_read(ME0, 0xFFFE) @ bus_read(ME0, 0xFFFF);
    cpu_run(16777216);  // (0x0000000001000000);
    print("Info: (main.sail) lh5801 quitting\n");
    close_json_file();
}
