/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// The standalone PC-1500 emulator: host functions, ALL RESET, the run
// loop and main.

val cpu_run : int -> unit
val main : unit -> unit

val SDL_Delay = impure { _: "SDL_Delay_c" } : unit -> unit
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
// The CPU side is cpu_reset_pin (cpu_step.sail). The LH5810 reset does not
// read memory, so its order with the vector fetch does not matter.
function pc1500_all_reset() = {
    cpu_reset_pin();
    lh5810_reset();
    if lh5801_ce150() == 0b1 then ce150_reset_c();
    if lh5801_tram() == 0b1 then tram_reset_c();
}

// The PockEmul trace (LOG_LEVEL_ALL): main opens it before the first
// instruction and closes it at the end. Without the option, these do nothing.
val trace_open : unit -> unit
val trace_close : unit -> unit

$ifdef LOG_LEVEL_ALL
    function trace_open() = open_json_file("pockemul.json")
    function trace_close() = close_json_file()

    function cpu_run(limit) = {
        cycle : int = 0;
        cont : bool = true;
        about_to_quit : bool = false;
        while cont do {
            SDL_Delay();
            cont = false;
    
            cont = json_read_expected_cpu_registers();
            if cont then {
                print("{");
                print(json_cpu_registers(expected));
                print("}\n");
        
                start_log_bus_access();
                cpu.IN = expected.IN;
                cpu.IR = expected.IR;    
                let c : int = fetch_decode_execute();
                end_log_bus_access();

                // log machine state in json format
                print("{");
                print(json_cpu_registers(cpu));
                print(", ");
                print(json_assembler);
                print(", ");
                print(json_log_access_elements());
                print("}\n");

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
    function trace_open() = ()
    function trace_close() = ()

    function cpu_run(limit) = {
        var time : int = 0;
        var cycle : int = 0;
        var slice_cycle : int = 0;
        var cont : bool = true;

        while cont do {
            let host : bits(8) = host_poll_c();
            if host[1] == 0b1 then {
                pc1500_all_reset();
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
                rtc_tp_step(c);
                if lh5801_ce158() == 0b1 then {
                    ce158_tick_c(get_slice_int(32, c, 0));
                };
                if lh5801_tram() == 0b1 then {
                    tram_tick_c(get_slice_int(32, c, 0));
                };
                if lh5801_ce150() == 0b1 then {
                    ce150_tick_c(get_slice_int(32, c, 0));
                    lh5810_set_irq(ce150_int_c());
                };
                // The serial transmitter (U, F, G) runs with a CE-150 or a TRAMsoft module:
                // its end of a byte keeps the power-off prevention routine going.
                if (lh5801_ce150() == 0b1) | (lh5801_tram() == 0b1) then {
                    if cmt_tick_c(get_slice_int(32, c, 0)) == 0b1 then {
                        pc1500_io.IF[3] = 0b1; // TD: the transmitter has sent a byte
                        lh5810_update_int();
                    };
                };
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

    trace_open();
    cpu_init();
    mem_init();
    host_mem_ready_c();
    pc1500_io.PB7 = 0b0;
    pc1500_io.TP = 0b0;
    pc1500_io.IRQ = 0b0;
    rtc_tp_count = 0;
    lh5810_reset();
    cpu.PC = bus_read(ME0, 0xFFFE) @ bus_read(ME0, 0xFFFF);
    cpu_run(16777216);  // (0x0000000001000000);
    print("Info: (main.sail) lh5801 quitting\n");
    trace_close();
}
