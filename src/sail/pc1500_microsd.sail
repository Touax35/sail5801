/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// The microSD interface: an LH5810 at C000H (ME1) with an SPI byte port
// behind its ports. The VHDL is microsd1500.vhd and sd_spi_port.vhd.
// The ROM and the RAM of the interface are memory at 8000H-9FFFH (ME0), see
// pc1500_bus.sail. The card itself is src/c/microsd.c.
//
// LH5810 pins:
//   PB   byte to send
//   PA   byte received
//   PC0  card select, 1 = selected
//   PC1  speed: 0 = start-up (clock / 128), 1 = fast (clock / 2)
//   PC2  each change starts the transfer of one byte
//   PC3  1 = keep the CRC at 0
//   CL1  1 = the CRC16 of the received bits is 0 (bit 7 of MSK)
//   IRQ  1 = no transfer runs (bit 4 of MSK)
//
// A transfer takes no time in the model, so IRQ is always 1 when the CPU
// reads it, and PC1 changes nothing. INT of this LH5810 is not connected.

// One bit of the CRC16 of the received data, x^16 + x^12 + x^5 + 1.
function microsd_crc_bit(crc, b) = {
    let fb : bits(1) = xor_vec(crc[15], b);
    var n : bits(16) = crc[14..0] @ fb;
    n[5] = xor_vec(crc[4], fb);
    n[12] = xor_vec(crc[11], fb);
    n
}

// One byte in each direction. All ones is the level of an open MISO line.
function microsd_transfer() = {
    // An input pin of port B sends 1 (pull-up).
    let tx : bits(8) = microsd_io.OPB | not_vec(microsd_io.DDB);
    let rx : bits(8) = microsd_card_c(microsd_io.OPC[0], tx);
    microsd_rx = rx;
    foreach (i from 7 downto 0) {
        microsd_crc = microsd_crc_bit(microsd_crc, rx[i]);
    };
    // IRQ falls and rises again: the rising edge sets IF0.
    microsd_io.IF[0] = 0b1;
}

function microsd_reset() = {
    microsd_io.G = 0x00;
    microsd_io.MSK = 0x00;
    microsd_io.IF = 0x00;
    microsd_io.DDA = 0x00;
    microsd_io.DDB = 0x00;
    microsd_io.OPA = 0x00;
    microsd_io.OPB = 0x00;
    microsd_io.F = 0x00;
    // PC2 going from 1 to 0 starts a transfer, as in the hardware.
    microsd_write(0b1000, 0x00);
}

function microsd_write(rs, data) = {
    match rs {
        0b1000 => {
            let start : bool = data[2] != microsd_io.OPC[2];
            microsd_io.OPC = data;
            if data[3] == 0b1 then microsd_crc = 0x0000;
            if start then microsd_transfer();
            if data[3] == 0b1 then microsd_crc = 0x0000;
        },
        0b0111 => microsd_io.F = data,
        0b1001 => microsd_io.G = data,
        0b1010 => microsd_io.MSK = 0x0 @ data[3..0],
        0b1011 => microsd_io.IF = microsd_io.IF[7..2] @ data[1..0],
        0b1100 => microsd_io.DDA = data,
        0b1101 => microsd_io.DDB = data,
        0b1110 => microsd_io.OPA = data,
        0b1111 => microsd_io.OPB = data,
        _ => (), // serial port and divider: not used
    }
}

function microsd_read(rs) = {
    match rs {
        0b0111 => microsd_io.F,
        0b1000 => microsd_io.OPC,
        0b1001 => microsd_io.G,
        // High nibble: the levels of CL1 (CRC good), SD1 (pulled up), PB7 and IRQ (ready).
        0b1010 => {
            let crc_ok : bits(1) = if microsd_crc == 0x0000 then 0b1 else 0b0;
            let pb7 : bits(1) = microsd_io.OPB[7] | not_vec(microsd_io.DDB[7]);
            crc_ok @ 0b1 @ pb7 @ 0b1 @ microsd_io.MSK[3..0]
        },
        0b1011 => 0x0 @ microsd_io.IF[3..0],
        0b1100 => microsd_io.DDA,
        0b1101 => microsd_io.DDB,
        0b1110 => (microsd_io.OPA & microsd_io.DDA) | (microsd_rx & not_vec(microsd_io.DDA)),
        0b1111 => microsd_io.OPB | not_vec(microsd_io.DDB),
        _ => 0xFF,
    }
}
