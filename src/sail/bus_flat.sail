/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// Flat bus: ME0 and ME1 are the host's memory (mem_read_c, mem_write_c),
// with no address decoder and no device. uCsim, the test runner, lhconf
// and the instruction table use it (top file lh5801.sail).

function bus_data(me, addr) = mem_read_c(ME_m(me), addr)

function bus_store(me, addr, data) = mem_write_c(ME_m(me), addr, data)

// There is no LH5810 on this bus, so no key column is selected: the IN
// port hook receives 00. (Before the CPU/board split, it received the DDA
// register of an LH5810 that a flat bus never writes, which is 00 too.)
function in_port_select() = 0x00
