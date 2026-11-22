/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// The LH5801 on a flat bus: the model that uCsim, the test runner and
// lhconf step through src/ucsim/lh5801_model.c. No PC-1500 hardware.

default Order dec
$include <prelude.sail>
$include <string.sail>
$include <arith.sail>

$include "cpu_core_h.sail"
$include "bus_flat.sail"
$include "cpu_core.sail"

// Sail's generated model_main calls main. The hosts step the model through
// lh5801_model.c and never call it.
val main : unit -> unit
function main() = ()
