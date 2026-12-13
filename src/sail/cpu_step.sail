/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// Interrupts, RESET and one instruction step.

register json_assembler : string
val fetch_decode_execute : unit -> int // invalid return 0 cycle
val interrupt : bits(4) -> bool

// Push T, reset IE, push PC, and jump through the vector at vh (high
// byte) and vh + 1 (low byte). The three interrupts use this sequence.
val interrupt_enter : bits(16) -> unit
function interrupt_enter(vh) = {
    bus_write(ME0, cpu.S, flags_to_bits(cpu.T));
    cpu.S = sub16(cpu.S, 0x01);
    reset_IE();
    bus_write(ME0, cpu.S, cpu.PC[7..0]);
    cpu.S = sub16(cpu.S, 0x01);
    bus_write(ME0, cpu.S, cpu.PC[15..8]);
    cpu.S = sub16(cpu.S, 0x01);
    cpu.PC = bus_read(ME0, vh) @ bus_read(ME0, vh + 0x0001);
}

// Reset the flipflop of request n, then enter through its vector. Always
// returns true: the request was acknowledged.
val interrupt_serve : (range(0, 2), bits(16)) -> bool
function interrupt_serve(n, vh) = {
    cpu.IR[n] = 0b0;
    interrupt_enter(vh);
    true
}

// IR0 non-maskable (FFFC), IR1 timer (FFFA), IR2 maskable (FFF8), in
// this order of priority. IE gates IR1 and IR2 only. The flipflop of the
// interrupt that is served is reset. Returns true when an interrupt
// was acknowledged.
function interrupt(ir) = {
    let ie : bool = cpu.T[IE] == 0b1;
    if ir[0] == 0b1 then {
        interrupt_serve(0, 0xFFFC)
    } else if (ir[1] == 0b1) & ie then {
        interrupt_serve(1, 0xFFFA)
    } else if (ir[2] == 0b1) & ie then {
        interrupt_serve(2, 0xFFF8)
    } else {
        false
    }
}

// Timer (Chapter 2, 2-3-1). TM is a 9-bit polynomial counter clocked by
// phiF = crystal / 128. The CPU clock is crystal / 2, so TM steps once
// every 64 CPU cycles. A step shifts TM right and puts bit 0 XOR bit 4
// into bit 8 (1FF -> 0FF -> 07F ... as in the manual's table). 000 is
// outside the sequence: the counter stays there. Reaching 1FF sets IR1;
// IE only decides whether the request is acknowledged.
val timer_advance : int -> unit
function timer_advance(cycles) = {
    if cycles > 0 then {
        let total : int = unsigned(cpu.TMDIV) + cycles;
        cpu.TMDIV = get_slice_int(6, total, 0);
        var steps : int = unsigned(get_slice_int(16, total, 6));
        while (steps > 0) & (cpu.TM != 0b000000000) do {
            cpu.TM = xor_vec(cpu.TM[0 .. 0], cpu.TM[4 .. 4]) @ cpu.TM[8 .. 1];
            if cpu.TM == 0b111111111 then {
                cpu.IR[1] = 0b1;
            };
            steps = steps - 1;
        };
    };
}

// Cycles of one step while the CPU is stopped by HLT. The manual gives
// no figure; it must be > 0 because hosts read 0 as an illegal opcode,
// and time must go on so that a device can raise an interrupt.
let halt_idle_cycles : int = 1

// RESET pin (Chapter 2): IE, IR0 to IR2, PU and PV are reset, and P is
// loaded from FFFE (high) and FFFF (low). The other registers and the
// memory keep their contents.
val cpu_reset_pin : unit -> unit
function cpu_reset_pin() = {
    reset_IE();
    cpu.IR = 0x0;
    cpu.PU = 0b0;
    cpu.PV = 0b0;
    cpu.HALT = 0b0;
    cpu.PC = bus_read(ME0, 0xFFFE) @ bus_read(ME0, 0xFFFF);
}

// One instruction. Returns the cycle count, 0 for an illegal opcode,
// and a negative value when decode fails. After HLT, only an
// acknowledged interrupt restarts the CPU; until then a step fetches
// nothing and returns halt_idle_cycles. Hosts such as uCsim call this
// directly; cpu_run is the standalone loop.
function fetch_decode_execute() = {
    var cycle : int = 0;
    var x : option(ast) = None();
    if interrupt(cpu.IR) then {
        cpu.HALT = 0b0;
    };
    if cpu.HALT == 0b1 then {
        timer_advance(halt_idle_cycles);
        return halt_idle_cycles;
    };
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
            timer_advance(cycle);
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
