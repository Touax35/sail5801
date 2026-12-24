/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// The LH5810 I/O controller of the PC-1500.

// Interrupt control (lh5810.pdf; register codes as in T5810/src/LH5810_pkg.vhd).
// IF0 is set by a rising edge of IRQ, IF1 by a rising edge of PB7 when PB7
// is an input (DDB7 = 0). The flags are set whatever MSK; MSK gates only
// INT. On the PC-1500, INT drives the MI input of the LH5801: a rising
// edge of INT sets the flipflop IR2.
function lh5810_update_int() = {
    let int_now : bits(1) = if (pc1500_io.IF[3..0] & pc1500_io.MSK[3..0]) != 0x0 then 0b1 else 0b0;
    if (int_now == 0b1) & (pc1500_io.INT == 0b0) then {
        cpu.IR[2] = 0b1;
    };
    pc1500_io.INT = int_now;
}

// The IRQ input. The INT output of a plugged-in CE-150 is on it. A rising edge
// sets IF0 (the flag is set whatever MSK).
function lh5810_set_irq(level) = {
    if (level == 0b1) & (pc1500_io.IRQ == 0b0) then {
        pc1500_io.IF[0] = 0b1;
    };
    pc1500_io.IRQ = level;
    lh5810_update_int();
}

function lh5810_set_pb7(level) = {
    if (level == 0b1) & (pc1500_io.PB7 == 0b0) & (pc1500_io.DDB[7] == 0b0) then {
        pc1500_io.IF[1] = 0b1;
    };
    pc1500_io.PB7 = level;
    lh5810_update_int();
}

// The TP output of the uPD1990AC clock chip goes to PB5 (PC1500_connections.md
// in pc1500/devices/pc1500/doc). It is a 64 Hz square wave: the ROM counts its
// edges to measure time, for example the menu delay of the CE-158 TERMINAL.
// Only TP is modelled, not the clock itself. Half a period of 64 Hz is
// 1,300,000 / 128 = 10,156 CPU cycles.
let rtc_tp_half : int = 10156
register rtc_tp_count : int

function rtc_tp_step(c) = {
    rtc_tp_count = rtc_tp_count + c;
    if rtc_tp_count >= rtc_tp_half then {
        rtc_tp_count = rtc_tp_count - rtc_tp_half;
        pc1500_io.TP = not_vec(pc1500_io.TP);
    };
}

// RESET: all internal registers are 0, PA and PB are inputs (lh5810.pdf
// section 3-4-4; T5810/src/LH5810.vhd). PB7 is the level of an input pin,
// not a register: it is kept, so a key held during the reset does not make
// a rising edge after it.
function lh5810_reset() = {
    pc1500_io.G = 0x00;
    pc1500_io.MSK = 0x00;
    pc1500_io.IF = 0x00;
    pc1500_io.DDA = 0x00;
    pc1500_io.DDB = 0x00;
    pc1500_io.OPA = 0x00;
    pc1500_io.OPB = 0x00;
    pc1500_io.OPC = 0x00;
    pc1500_io.F = 0x00;
    pc1500_io.INT = 0b0;
}

// The registers that ce150_cmt.c holds while a CE-150 is plugged in:
// RS 4 (reset the divider), 6 (L), 7 (F) and 9 (G) are written, 5 (U),
// 7 and 9 are read.
function cmt_write_reg(rs : bits(4)) -> bool =
    (rs == 0b0100) | (rs == 0b0110) | (rs == 0b0111) | (rs == 0b1001)

function cmt_read_reg(rs : bits(4)) -> bool =
    (rs == 0b0101) | (rs == 0b0111) | (rs == 0b1001)

function lh5810_write(rs, data) = {
    match rs {
        0b1010 => { pc1500_io.MSK = 0x0 @ data[3..0]; lh5810_update_int() }, // MSK register
        0b1011 => { // IF register: IF0 and IF1 are written, RD and TD are read-only
            pc1500_io.IF = pc1500_io.IF[7..2] @ data[1..0];
            lh5810_update_int()
        },
        0b1100 => pc1500_io.DDA = data, // DDA register, direction of the PA port
        0b1101 => pc1500_io.DDB = data, // DDB register, direction of the PB port
        0b1000 => pc1500_io.OPC = data, // PC port
        0b1111 => pc1500_io.OPB = data, // PB port
        0b1110 => pc1500_io.OPA = data, // PA port
        _ => {
            if ((lh5801_ce150() == 0b1) | (lh5801_tram() == 0b1)) & cmt_write_reg(rs) then {
                // Serial transmitter, G and F: the cassette of the CE-150 (ce150_cmt.c).
                if rs == 0b0110 then {
                    pc1500_io.IF[3] = 0b0; // L register: reset TD
                    lh5810_update_int();
                };
                cmt_write_c(rs, data)
            } else
                mem_write_c(0b1, 0xF00 @ rs, data) // TODO: real registers
        }, 
    };
}

function lh5810_read(rs) = {
    var data : bits(8) = 0xFF; 
    match rs {
        // High nibble: the live inputs CL1, SD1, PB7 and IRQ (CL1 and SD1 are 0 here).
        0b1010 => {
            if lh5801_ce150() == 0b1 then
                // With a CE-150: CL1 is the serial clock (CL0 looped back, ce150_cmt.c) and
                // SD1 is pulled up. The CE-150 ROM times the cassette with them.
                data = cmt_cl1_c() @ 0b1 @ pc1500_io.PB7 @ pc1500_io.IRQ @ pc1500_io.MSK[3..0]
            else
                data = 0b00 @ pc1500_io.PB7 @ pc1500_io.IRQ @ pc1500_io.MSK[3..0]
        }, // MSK register
        0b1011 => data = 0x0 @ pc1500_io.IF[3..0], // IF register
        0b1100 => data = pc1500_io.DDA, // DDA register, direction of the PA port
        0b1101 => data = pc1500_io.DDB, // DDB register, direction of the PB port
        0b1000 => data = pc1500_io.OPC, // PC port
        0b1111 => { // PB port: PB7 is the ON key when it is an input
            if pc1500_io.DDB[7] == 0b0 then {
                pc1500_io.OPB[7] = pc1500_io.PB7;
            };
            data = pc1500_io.OPB;
            // PB5 is the TP output of the clock chip when it is an input.
            if pc1500_io.DDB[5] == 0b0 then {
                data[5] = pc1500_io.TP;
            };
            // PB2 is CMT IN, the cassette input, with a CE-150.
            if (pc1500_io.DDB[2] == 0b0) & (lh5801_ce150() == 0b1) then {
                data[2] = cmt_pb2_c(cpu.PC);
            }
        },
        0b1110 => data = pc1500_io.OPA, // PA port
        _ => {
            if ((lh5801_ce150() == 0b1) | (lh5801_tram() == 0b1)) & cmt_read_reg(rs) then
                data = cmt_read_c(rs) // U, F, G
            else
                data = mem_read_c(0b1, 0xF00 @ rs) // TODO: real registers
        },
    };
    data;
}

function lh5810_init() = {
    // LH5810
    mem_write_c(0b1, 0xF000, 0x00);
    mem_write_c(0b1, 0xF001, 0x00);
    mem_write_c(0b1, 0xF002, 0x00);
    mem_write_c(0b1, 0xF003, 0x00);
    mem_write_c(0b1, 0xF004, 0x00);
    mem_write_c(0b1, 0xF005, 0x00);
    mem_write_c(0b1, 0xF006, 0x00);
    mem_write_c(0b1, 0xF007, 0x00);
    mem_write_c(0b1, 0xF008, 0xC0);
    mem_write_c(0b1, 0xF009, 0x00);
    mem_write_c(0b1, 0xF00A, 0x00);
    mem_write_c(0b1, 0xF00B, 0x00);
    mem_write_c(0b1, 0xF00C, 0x00);
    mem_write_c(0b1, 0xF00D, 0x00);
    mem_write_c(0b1, 0xF00E, 0x00);
    mem_write_c(0b1, 0xF00F, 0x00);
}
