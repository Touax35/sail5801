/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// The PC-1500: the LH5801, its address decoder, memory, display and LH5810,
// and the standalone emulator's run loop (src/c, make run).

default Order dec
$include <prelude.sail>
$include <string.sail>
$include <arith.sail>

$include "cpu_core_h.sail"
$include "pc1500_h.sail"
$include "pc1500_bus.sail"
$include "pc1500_lh5810.sail"
$include "pc1500_microsd.sail"
$include "cpu_core.sail"
$include "pc1500_main.sail"
