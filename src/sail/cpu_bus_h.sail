/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// The CPU side of the bus. The board (bus_flat.sail or pc1500_bus.sail,
// chosen by the top file) defines bus_data, bus_store and in_port_select;
// cpu_access.sail defines the rest on top of them.

// external C functions
val mem_read_c = impure { _: "mem_read_c" } : (bits(1), bits(16)) -> bits(8)
val mem_write_c = impure { _: "mem_write_c" } : (bits(1), bits(16), bits(8)) -> unit
val IN_port_read_c = impure { _: "IN_port_read_c" } : bits(8) -> bits(8)

// The board.
// bus_data: the byte at addr, without a log entry.
// bus_store: writes the byte at addr, without a log entry.
// in_port_select: the value that the IN port hook (IN_port_read_c) receives.
val bus_data : (ME_e, bits(16)) -> bits(8)
val bus_store : (ME_e, bits(16), bits(8)) -> unit
val in_port_select : unit -> bits(8)

// bus_read and bus_write: bus_data and bus_store with a READ or WRITE log
// entry. inst_read uses bus_data with an INSTRUCTION log entry.
val bus_read : (ME_e, bits(16)) -> bits(8)
val bus_write : (ME_e, bits(16), bits(8)) -> unit

val IN_port_read : unit -> unit

val inst_read : int -> bits(8)
val addr_buf_read : mode_e -> unit
val operand_read : (ME_e, mode_e, bits(2)) -> bits(8)
val result_write : (ME_e, mode_e, bits(2), bits(8)) -> unit
