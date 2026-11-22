/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// Interrupts, RESET and one instruction step.

register json_assembler : string
val fetch_decode_execute : unit -> int // invalid return 0 cycle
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

// RESET pin (Chapter 2): IE, IR0 to IR2, PU and PV are reset, and P is
// loaded from FFFE (high) and FFFF (low). The other registers and the
// memory keep their contents.
val cpu_reset_pin : unit -> unit
function cpu_reset_pin() = {
    reset_IE();
    cpu.IR = 0x0;
    cpu.PU = 0b0;
    cpu.PV = 0b0;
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
