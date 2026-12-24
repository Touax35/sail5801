/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// The PC-1500 around the LH5801: address decoder, memory, display and the
// LH5810 (top file pc1500.sail, the standalone emulator).

/* The standalone emulator sets this when a CE-155 8 KB RAM module is plugged
   in: RAM at 3800H-3FFFH and 4800H-5FFFH (ME0). */
val lh5801_ce155 = impure { _: "lh5801_ce155" } : unit -> bits(1)
/* Development option of the standalone emulator, not a real module: RAM in
   the open-bus ME0 areas 0000H-3FFFH, 4800H-6FFFH and 8000H-BFFFH. */
val lh5801_xram = impure { _: "lh5801_xram" } : unit -> bits(1)
/* The standalone emulator sets this when a CE-158 (RS-232C and printer
   interface) is plugged in: its ROM at 8000H-9FFFH (ME0, when PV is set,
   bank by PU) and its LH5811 and UART at D000H-DFFFH (ME1). */
val lh5801_ce158 = impure { _: "lh5801_ce158" } : unit -> bits(1)
/* CE-158 bus cycles (src/c/ce158.c). pu is the CPU flip-flop PU, which
   selects the ROM bank. */
val ce158_read_c = impure { _: "ce158_read_c" } : (bits(1), bits(1), bits(16)) -> bits(8)
val ce158_write_c = impure { _: "ce158_write_c" } : (bits(16), bits(8)) -> unit
// Called after each instruction with its cycles: the UART receive timing.
val ce158_tick_c = impure { _: "ce158_tick_c" } : bits(32) -> unit
/* The standalone emulator sets this when a CE-150 (color graphic printer)
   is plugged in: its ROM at A000H-BFFFH (ME0, when PV is clear) and its
   LH5811 at B000H-BFFFH (ME1). */
val lh5801_ce150 = impure { _: "lh5801_ce150" } : unit -> bits(1)
/* CE-150 bus cycles (src/c/ce150.c). me is 0 for the ROM, 1 for the LH5811. */
val ce150_read_c = impure { _: "ce150_read_c" } : (bits(1), bits(16)) -> bits(8)
val ce150_write_c = impure { _: "ce150_write_c" } : (bits(16), bits(8)) -> unit
val ce150_tick_c = impure { _: "ce150_tick_c" } : bits(32) -> unit
val ce150_int_c = impure { _: "ce150_int_c" } : unit -> bits(1)
val cmt_write_c = impure { _: "cmt_write_c" } : (bits(4), bits(8)) -> unit
val cmt_read_c = impure { _: "cmt_read_c" } : bits(4) -> bits(8)
val cmt_tick_c = impure { _: "cmt_tick_c" } : bits(32) -> bits(1)
val cmt_cl1_c = impure { _: "cmt_cl1_c" } : unit -> bits(1)
val cmt_pb2_c = impure { _: "cmt_pb2_c" } : bits(16) -> bits(1)
val ce150_reset_c = impure { _: "ce150_reset_c" } : unit -> unit
/* The standalone emulator sets this when the microSD interface is plugged in:
   its ROM at 8000H-99FFH and its RAM at 9A00H-9FFFH (ME0, when PV is clear),
   and its LH5810 at C000H-CFFFH (ME1). */
val lh5801_microsd = impure { _: "lh5801_microsd" } : unit -> bits(1)
/* One SPI byte to and from the card (src/c/microsd.c): select, byte sent. */
val microsd_card_c = impure { _: "microsd_card_c" } : (bits(1), bits(8)) -> bits(8)
val display_write_c = impure { _: "display_write_c" } : (bits(16), bits(8)) -> unit

union region_t = {
    RAM : (ME_e, bits(16)),
    ROM : bits(16),
    DISPLAY : bits(16),
    IO : bits(4),
    CE158_ROM : bits(16),
    CE158_IO : bits(16),
    CE150_ROM : bits(16),
    CE150_IO : bits(16),
    MICROSD_IO : bits(4),
    OPEN_BUS : unit,
}

bitfield chip_select_b : bits(15) = {
    Y0 : 0,
    Y1 : 1,
    Y2 : 2,
    Y3 : 3,
    S0 : 4,
    S1 : 5,
    S2 : 6,
    S3 : 7,
    S4 : 8,
    S5 : 9,
    S6 : 10,
    S7 : 11,
    V2 : 12,
    V3 : 13,
    PC1500_IO : 14,
}
val TC40H138 : (bits(3), bits(3)) -> bits(8)
val TC40H139 : (bits(1), bits(2)) -> bits(4)
val chip_select : (ME_e, bits(16)) -> chip_select_b
val decode_region : (chip_select_b, ME_e, bits(16)) -> region_t

val mem_init : unit -> unit

// LH5810 registers
struct lh5810_state = {
    G : bits(8), // G register
    MSK : bits(8), // MSK register
    IF : bits(8), // IF register
    DDA : bits(8), // DDA register
    DDB : bits(8), // DDB register
    OPA : bits(8), // OPA register
    OPB : bits(8), // OPB register
    OPC : bits(8), // OPC register
    F : bits(8), // F register
    PB7 : bits(1), // level of the PB7 input pin (the ON key on the PC-1500)
    TP : bits(1), // level of the PB5 input pin: TP output of the uPD1990AC clock chip
    INT : bits(1), // INT output, active high here: OR of (IF & MSK)
    IRQ : bits(1), // level of the IRQ input pin (the INT output of a CE-150)
}

register pc1500_io : lh5810_state

val lh5810_init : unit -> unit
val lh5810_read : bits(4) -> bits(8)
val lh5810_write : (bits(4), bits(8)) -> unit
val lh5810_reset : unit -> unit
val lh5810_update_int : unit -> unit
val lh5810_set_pb7 : bits(1) -> unit
val lh5810_set_irq : bits(1) -> unit
val rtc_tp_step : int -> unit

// The LH5810 and the SPI port of the microSD interface (pc1500_microsd.sail)
register microsd_io : lh5810_state
register microsd_rx : bits(8) // shift register: the last byte received
register microsd_crc : bits(16) // CRC16 of the received bits

val microsd_crc_bit : (bits(16), bits(1)) -> bits(16)
val microsd_transfer : unit -> unit
val microsd_read : bits(4) -> bits(8)
val microsd_write : (bits(4), bits(8)) -> unit
val microsd_reset : unit -> unit

// ALL RESET of the PC-1500 (pc1500_main.sail)
val pc1500_all_reset : unit -> unit
