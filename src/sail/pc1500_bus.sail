/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// CPU (cpu_access.sail: bus_read, bus_write)
//  └── Bus (bus_data, bus_store)
//       ├── Address Decoder (pure logic → chip-select signals)
//       ├── Memory (RAM/ROM backing store)
//       └── Devices
//            ├── LH5810 (I/O)
//            └── Display (mapped via S6/V2/V3)

function bus_data(me, addr) = {
    let cs = chip_select(me, addr);
    let region = decode_region(cs, me, addr);

    match region {
        RAM(me_region, addr_region) => mem_read_c(ME_m(me_region), addr_region),
        ROM(addr_region) => mem_read_c(0b0, addr_region), // ME0
        DISPLAY(addr_region) => mem_read_c(0b0, addr_region),
        IO(addr_region) => lh5810_read(addr_region), // ME1
        CE158_ROM(addr_region) => ce158_read_c(cpu.PU, 0b0, addr_region), // ME0
        CE158_IO(addr_region) => ce158_read_c(cpu.PU, 0b1, addr_region), // ME1
        CE150_ROM(addr_region) => ce150_read_c(0b0, addr_region), // ME0
        CE150_IO(addr_region) => ce150_read_c(0b1, addr_region), // ME1
        MICROSD_IO(addr_region) => microsd_read(addr_region), // ME1
        OPEN_BUS() => 0xFF,
    }
}

function bus_store(me, addr, data) = {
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
        CE158_IO(addr_region) => {
            ce158_write_c(addr_region, data);
        },
        CE150_IO(addr_region) => {
            ce150_write_c(addr_region, data);
        },
        MICROSD_IO(addr_region) => {
            microsd_write(addr_region, data);
        },
        _ => { print(""); /* ignore writes */ }
    };
}

// The IN port reads the key rows of the column that the LH5810 port A
// drives: the hook receives DDA.
function in_port_select() = pc1500_io.DDA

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
        // The CE-158 ROM: 8 KB at 8000H-9FFFH while PV is set.
        if (lh5801_ce158() == 0b1) & (me == ME0) & (cpu.PV == 0b1) & (addr[15..13] == 0b100) then
            CE158_ROM(addr)
        // The CE-150 ROM: 8 KB at A000H-BFFFH while PV is clear.
        else if (lh5801_ce150() == 0b1) & (me == ME0) & (cpu.PV == 0b0) & (addr[15..13] == 0b101) then
            CE150_ROM(addr)
        // The CE-150 LH5811: B000H-BFFFH in ME1.
        else if (lh5801_ce150() == 0b1) & (me == ME1) & (addr[15..12] == 0xB) then
            CE150_IO(addr)
        // The microSD interface: 6.5 KB of ROM at 8000H-99FFH and 1.5 KB of RAM
        // at 9A00H-9FFFH, while PV is clear.
        else if (lh5801_microsd() == 0b1) & (me == ME0) & (cpu.PV == 0b0) & (addr[15..13] == 0b100) then {
            if (addr[12..11] == 0b11) & (addr[10..9] != 0b00) then
                RAM(me, real_addr)
            else
                ROM(addr)
        }
        // Extended RAM (development option): 8000H-BFFFH.
        else if (lh5801_xram() == 0b1) & (me == ME0) then
            RAM(me, real_addr)
        else
            OPEN_BUS()

    } else if cs[Y3] == 0b0 then {
        if me == ME0 then
            ROM(addr)
        else if cs[PC1500_IO] == 0b0 then 
            IO(addr[3..0])
        else if (lh5801_ce158() == 0b1) & (addr[15..12] == 0xD) then
            CE158_IO(addr)
        else if (lh5801_microsd() == 0b1) & (addr[15..12] == 0xC) then
            MICROSD_IO(addr[3..0])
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
