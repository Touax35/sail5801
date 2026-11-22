/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// The LH5801: definitions. Needs cpu_core_h.sail and a board.

$ifdef LOG_LEVEL_ALL
    $include "cpu_debug.sail"
$else
    function log_bus_access(me, access, data) = { let a : int = 0;}
    function start_log_bus_access() = { let a : int = 0;}
    function end_log_bus_access() = { let a : int = 0;}
$endif
$include "cpu_types.sail"
$include "cpu_string.sail"
$include "cpu_function.sail"
$include "cpu_access.sail"
$include "cpu_asm.sail"

$include "cpu_instruction.sail"
$include "cpu_step.sail"

// Interface for the C hosts (src/ucsim/lh5801_model.c)
$include "cpu_model.sail"
