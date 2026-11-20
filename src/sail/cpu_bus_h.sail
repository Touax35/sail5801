/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// external C functions
val mem_read_c = impure { _: "mem_read_c" } : (bits(1), bits(16)) -> bits(8)
val mem_write_c = pure { _: "mem_write_c" } : (bits(1), bits(16), bits(8)) -> unit
/* uCsim sets this so ME0/ME1 are the loaded image, not the PC-1500 decode. */
val lh5801_flat_mem = impure { _: "lh5801_flat_mem" } : unit -> bits(1)
/* The standalone emulator sets this when a CE-155 8 KB RAM module is plugged
   in: RAM at 3800H-3FFFH and 4800H-5FFFH (ME0). */
val lh5801_ce155 = impure { _: "lh5801_ce155" } : unit -> bits(1)
/* Development option of the standalone emulator, not a real module: RAM in
   the open-bus ME0 areas 0000H-3FFFH, 4800H-6FFFH and 8000H-BFFFH. */
val lh5801_xram = impure { _: "lh5801_xram" } : unit -> bits(1)
val display_write_c = pure { _: "display_write_c" } : (bits(16), bits(8)) -> unit
val IN_port_read_c = impure { _: "IN_port_read_c" } : bits(8) -> bits(8)

union region_t = {
    RAM : (ME_e, bits(16)),
    ROM : bits(16),
    DISPLAY : bits(16),
    IO : bits(4),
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

  
val bus_read : (ME_e, bits(16)) -> bits(8)
val bus_write : (ME_e, bits(16), bits(8)) -> unit

val IN_port_read : unit -> unit
val mem_init : unit -> unit

val lh5810_init : unit -> unit
val lh5810_read : bits(4) -> bits(8)
val lh5810_write : (bits(4), bits(8)) -> unit
val lh5810_reset : unit -> unit
val lh5810_update_int : unit -> unit
val lh5810_set_pb7 : bits(1) -> unit

val inst_read : int -> bits(8)
val addr_buf_read : mode_e -> unit
val operand_read : (ME_e, mode_e, bits(2)) -> bits(8)
val result_write : (ME_e, mode_e, bits(2), bits(8)) -> unit


