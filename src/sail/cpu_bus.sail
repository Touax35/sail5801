/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// CPU
//  └── Bus (read/write entry point)
//       ├── Address Decoder (pure logic → chip-select signals)
//       ├── Memory (RAM/ROM backing store)
//       └── Devices
//            ├── LH5810 (I/O)
//            └── Display (mapped via S6/V2/V3)

function bus_read(me, addr) = {
    var data : bits(8) = 0xFF;

    if lh5801_flat_mem() == 0b1 then {
        data = mem_read_c(ME_m(me), addr);
        log_bus_access(me, READ, data);
        data
    } else {
    let cs = chip_select(me, addr);
    let region = decode_region(cs, me, addr);

    match region {
        RAM(me_region, addr_region) => data = mem_read_c(ME_m(me_region), addr_region),
        ROM(addr_region) => data = mem_read_c(0b0, addr_region), // ME0
        DISPLAY(addr_region) => data = mem_read_c(0b0, addr_region),
        IO(addr_region) => data = lh5810_read(addr_region), // ME1
        OPEN_BUS() => data = 0xFF,
    };

    log_bus_access(me, READ, data);
    data
    }
}

function bus_write(me, addr, data) = {
    log_bus_access(me, WRITE, data);

    if lh5801_flat_mem() == 0b1 then {
        mem_write_c(ME_m(me), addr, data);
    } else {
    let cs = chip_select(me, addr);
    let region = decode_region(cs, me, addr);

    match region {
        RAM(me_region, addr_region) => {
            mem_write_c(ME_m(me_region), addr_region, data);
        },
        DISPLAY(addr_region) => {
            mem_write_c(0b0, addr_region, data);
            display_write_c(addr_region, data);
        },
        IO(addr_region) => {
            lh5810_write(addr_region, data);
        },
        _ => { print(""); /* ignore writes */ }
    };
    }
}

function IN_port_read() = {
    // Port A is initialized to 0.
    // Its default direction is input.
    // Bits of DDA (direction register) are set one at a time to configure one bit in output
    // in order to scan each column sequentially.
    let input : bits(8) = IN_port_read_c(pc1500_io.DDA);
    cpu.IN = input;

    log_bus_access(ME0, INPUT, input);
}

function decode_region(cs, me, addr) = {
    var real_addr : bits(16) = addr;

    if cs[Y0] == 0b0 then {
        // Module area (0000H-3FFFH). The CE-155 8 KB RAM module puts 2 KB
        // of its RAM at 3800H-3FFFH, under the internal RAM.
        if (lh5801_xram() == 0b1) & (me == ME0) then
            RAM(me, real_addr)
        else if (lh5801_ce155() == 0b1) & (me == ME0) & (addr[15..11] == 0b00111) then
            RAM(me, real_addr)
        else
            OPEN_BUS()
    } else if cs[Y1] == 0b0 then {

        if cs[S0] == 0b0 then {
            RAM(me, real_addr)

        } else if (lh5801_ce155() == 0b1) & ((cs[S1] == 0b0) | (cs[S2] == 0b0) | (cs[S3] == 0b0)) then {
            // Optional user RAM (4800H-5FFFH): the other 6 KB of the CE-155.
            RAM(me, real_addr)

        } else if (lh5801_xram() == 0b1) & ((cs[S1] == 0b0) | (cs[S2] == 0b0) | (cs[S3] == 0b0) | (cs[S4] == 0b0) | (cs[S5] == 0b0)) then {
            // Extended RAM (development option): 4800H-6FFFH.
            RAM(me, real_addr)

        } else if cs[S6] == 0b0 then {
            // address mirroring
            real_addr = (addr & 0x01FF) | 0x7600;
            DISPLAY(real_addr)

        } else if cs[S7] == 0b0 then {
            if addr[10] == 0b0 then
                RAM(me, real_addr)
            else
                OPEN_BUS()

        } else {
            OPEN_BUS()
        }

    } else if cs[Y2] == 0b0 then {
        // Extended RAM (development option): 8000H-BFFFH.
        if (lh5801_xram() == 0b1) & (me == ME0) then
            RAM(me, real_addr)
        else
            OPEN_BUS()

    } else if cs[Y3] == 0b0 then {
        if me == ME0 then
            ROM(addr)
        else if cs[PC1500_IO] == 0b0 then 
            IO(addr[3..0])
        else
            OPEN_BUS()

    } else {
        OPEN_BUS()

    }
}

function TC40H138(G,CBA) = {
    let G1 : bits(1) = G[2];
    let nG2A : bits(1) = G[1];
    let nG2B : bits(1) = G[0];

    var nY : bits(8) = 0xFF;

    if ((G1 == 0b1) & (nG2A == 0b0) & (nG2B == 0b0)) then {
        nY = 0xFF;
        match CBA {
            0b000 => nY[0] = 0b0,
            0b001 => nY[1] = 0b0,
            0b010 => nY[2] = 0b0,
            0b011 => nY[3] = 0b0,
            0b100 => nY[4] = 0b0,
            0b101 => nY[5] = 0b0,
            0b110 => nY[6] = 0b0,
            0b111 => nY[7] = 0b0,
        }
    } else {
        nY = 0xFF;
    };
    nY;
}

function TC40H139(nG,BA) = {
    var nY : bits(4) = 0xF;

    if (nG == 0b0) then {
        nY = 0xF;
        match BA {
            0b00 => nY[0] = 0b0,
            0b01 => nY[1] = 0b0,
            0b10 => nY[2] = 0b0,
            0b11 => nY[3] = 0b0,
        }
    } else {
        nY = 0xF;
    };
    nY;
}

function chip_select(me, addr) = {
    var cs : chip_select_b = Mk_chip_select_b(0b000000000000000);
    let BFO : bits(1) = 0b0;
    let me0 : bits(1) = not_vec(ME_m(me));
    let me1 : bits(1) = ME_m(me);

    let nY1 : bits(4) = TC40H139(BFO, addr[15] @ addr[14]);
    let nY : bits(8) = TC40H138(me0 @ nY1[1] @ 0b0, addr[13] @ addr[12] @ addr[11]);
    let nY2 : bits(4) = TC40H139(nY[6], me0 @ addr[8]); // should be DME0 (that is ME with wait states)

    // YO...... With low state of AD14 and AD15,
    //          the Y0 output goes low so as to select the (1Y0) user memory area of the module unit.
    //          (Address assignment of 0000H ~ 3FFFH)
    cs[Y0] = nY1[0];
    // Y1       With high state of AD14 and lowstate of AD15,
    //          the Y1 output goes low so as (1Y1) to select the gate (G2A) of the IC (TC40H138F).
    //          (Address assignment of 4000H ~ 7FFFH)
    cs[Y1] = nY1[1];
    // Y2...... With low state of AD 14 and high state of AD15,
    //          the Y2 output goes low so as (1Y2) to select the optional ROM area of the module unit.
    //          (Address assignment of 8000H ~ BFFFH)
    cs[Y2] = nY1[2];
    // Y3...... With high state of AD14 and AD15,
    //          the Y3 output goes low so as to select (1Y3) the system program ROM (SC61328F)
    //          and the I/O port (LH5811 or LH5810).
    //          (Address assignment of C000H ~ FFFFH)
    cs[Y3] = nY1[3];

    // S0~S7 is selected by the decoder IC (TC40H138F) when the gate signal input MEO (G1) is high,
    // Y1 (G2A) low, and G2B is low (normally low).
    // SO...... With all of AD11, AD12 and AD13 in lowstate, the SO output goes low
    //          so as (Y0) to select the user RAM (HM61 16).
    //          (Address assignment of 4000H ~ 47FFH)
    cs[S0] = nY[0];
    // S1...... With high state of AD11 and low state of AD1I2 and AD13, the SI output (Y1) goes low
    //          so as to select the optional user RAM area.
    //          (Address assignment of 4800H ~ 4FFFH)
    cs[S1] = nY[1];
    // S2...... With low state of AD11 and AD13 and high state of AD12,
    //          the S2 output (Y2) goes low so as to select the optional user RAM area.
    //          (Address assignment of 5000H ~ 57FFH)
    cs[S2] = nY[2];
    // S3...... With low state of AD11 and AD12 and high state of AD13,
    //          the S3 output (Y3) goes low so as to select the user RAM area.
    //          (Address assignment of 5800H ~ 5FFFH)
    cs[S3] = nY[3];
    // S4...... With high state of AD11 and AD13 and low state of AD12,
    //          the S4 output (Y4) goes low so as to select the user RAM area.
    //          (Address assignment of 6000H ~ 67FFH)
    cs[S4] = nY[4];
    // S5...... Do not use.
    cs[S5] = nY[5];
    // S6...... With low state of AD11 and high state of AD12 and AD13,
    //          the S6 output (Y6) goes low so as to receive on the I/O port the data from the display chip RAM or interrupt input from the option.
    //          (Address assignment of 7000H ~ 77FFH)
    cs[S6] = nY[6];
    // S7...... With all of AD11, AD12, and AD13 in high state,
    //          the S7 output goes low so (Y7) as to select the system RAM (TCS5514)
    //          (Address assignment of 7800H ~ 7FFFH)
    cs[S7] = nY[7];
    // 2Y2, 2Y3 is selected by the decoder IC (TC40H139) when the 2G gate becomes
    // effective after the selection (low state) of the TC40H138F output S6 (Y6).
    // V2...... With low state of AD8 and high state of DMEO,
    //          the 2Y2 output goes low and (2Y2) makes the NAND gate output V2 high so as to select display chip 1 and 3.
    //          (Address assignment of 7600H ~ 76FFH)
    cs[V2] = not_vec(nY2[2]);
    // V3...... With high state of AD8 and DMEO, the 2Y3 output goes low and makes the (2Y3) NAND gate output V3 high so as to select display chip 2 and 4.
    //          (Address assignment of 7700H ~ 77FFH)
    cs[V3] = not_vec(nY2[3]);

    // let's keep negative logic: active at 0b0
    cs[PC1500_IO] = 0b1;
    if me1 == 0b1 then {
        if nY1[3] == 0b0 then {
            if addr[13] @ addr[12] == 0b11 then {
                cs[PC1500_IO] = 0b0
            }
        }
    };

    cs;
}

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

function lh5810_set_pb7(level) = {
    if (level == 0b1) & (pc1500_io.PB7 == 0b0) & (pc1500_io.DDB[7] == 0b0) then {
        pc1500_io.IF[1] = 0b1;
    };
    pc1500_io.PB7 = level;
    lh5810_update_int();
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
        _ => mem_write_c(0b1, 0xF00 @ rs, data), // TODO: real registers 
    };
}

function lh5810_read(rs) = {
    var data : bits(8) = 0xFF; 
    match rs {
        // High nibble: the live inputs CL1, SD1, PB7 and IRQ (CL1, SD1 and IRQ are 0 here).
        0b1010 => data = 0b00 @ pc1500_io.PB7 @ 0b0 @ pc1500_io.MSK[3..0], // MSK register
        0b1011 => data = 0x0 @ pc1500_io.IF[3..0], // IF register
        0b1100 => data = pc1500_io.DDA, // DDA register, direction of the PA port
        0b1101 => data = pc1500_io.DDB, // DDB register, direction of the PB port
        0b1000 => data = pc1500_io.OPC, // PC port
        0b1111 => { // PB port: PB7 is the ON key when it is an input
            if pc1500_io.DDB[7] == 0b0 then {
                pc1500_io.OPB[7] = pc1500_io.PB7;
            };
            data = pc1500_io.OPB
        },
        0b1110 => data = pc1500_io.OPA, // PA port
        _ => data = mem_read_c(0b1, 0xF00 @ rs), // TODO: real registers 
    };
    data;
}

function inst_read(d) = {
    // return a byte of the instruction, always relative to cpu.PC
    let addr : bits(16) = cpu.PC + get_slice_int(16, d, 0);
// inst_read should use 
//     let inst = bus_read(ME0, addr);
// instead of
    let inst = mem_read_c(0b0, addr); // always ME0
// but:
// - this accelerate a little the simulation
// - the instructions are still read from ME0
// - the PC-1500 SYSTEM PROGRAM (ROM) is always at the same addresses
// BIG WARNING:
// - CE-158 seems to have duplicated address space selected by PV/PU and PV/nPU at @8000h-9FFFh
// - CE-150 should be on nPV @A000h-BFFFh (so without any contention with other ROMs)
// in case of issue use "let inst = bus_read(ME0, addr);"
    log_bus_access(ME0, INSTRUCTION, inst);
    inst
}

function operand_read(me, mode, reg) = {
    var ope : bits(8) = 0x00;
    var r : bits(16) = 0x0000;
    match reg_m(reg) {
        Xreg => r = cpu.X,
        Yreg => r = cpu.Y,
        Ureg => r = cpu.U,
        Vreg => r = cpu.V,
    };
    match mode {
        REGISTER_LOW => ope = r[7 .. 0],
        REGISTER_HIGH => ope = r[15 .. 8],
        INDIRECT  => ope = bus_read(me, r),
        ABSOLUTE => {
            cpu.addr_buf = inst_read(1) @ inst_read(2);
            ope = bus_read(me, cpu.addr_buf);
            cpu.PC = cpu.PC + 2;
        },
        IMMEDIATE => {
            ope = inst_read(1);
            cpu.PC = cpu.PC + 1;
        },
        REGISTER_A => ope = cpu.A,
        REGISTER_16BITS => ope = 0x00,  /* Not used in this context */
    };
    ope
}

function addr_buf_read(mode) = {
    match mode {
        ABSOLUTE => {
            cpu.addr_buf = inst_read(1) @ inst_read(2);
            cpu.PC = cpu.PC + 2;
        },
        _ => {
            // do nothing
            cpu.PC = cpu.PC;
        },
    };
}

function result_write(me, mode, reg, v) = {
    match mode {
        REGISTER_LOW =>
            match reg_m(reg) {
                Xreg => cpu.X[7..0] = v,
                Yreg => cpu.Y[7..0] = v,
                Ureg => cpu.U[7..0] = v,
                Vreg => cpu.V[7..0] = v,
            },
        REGISTER_HIGH =>
            match reg_m(reg) {
                Xreg => cpu.X[15..8] = v,
                Yreg => cpu.Y[15..8] = v,
                Ureg => cpu.U[15..8] = v,
                Vreg => cpu.V[15..8] = v,
            },
        INDIRECT =>
            match reg_m(reg) {
                Xreg => bus_write(me, cpu.X, v),
                Yreg => bus_write(me, cpu.Y, v),
                Ureg => bus_write(me, cpu.U, v),
                Vreg => bus_write(me, cpu.V, v),
            },
        ABSOLUTE => bus_write(me, cpu.addr_buf, v),
        IMMEDIATE => (),  /* Not used in this context */
        REGISTER_A => cpu.A = v,
        REGISTER_16BITS => (),  /* Not used in this context */
    };
}


function mem_init() = {
    // set all low address to 0xFF
    var a : bits(16) = 0x0000;
    foreach i from 0 to 30207 do {
        mem_write_c(0b0, a, 0xFF);
        a = a + 0x0001;
    };
    foreach i from 30208 to 32767 do {
        mem_write_c(0b0, a, 0x00);
        a = a + 0x0001;
    };

    a = 0x7600;
    foreach i from 0 to 1536 do {
        mem_write_c(0b0, a, 0xFF);
        a = a + 0x0001;
    };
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
