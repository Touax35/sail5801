/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

enum log_access_e = INSTRUCTION | READ | WRITE | INPUT
val log_bus_access : (ME_e, log_access_e, bits(8)) -> unit
val start_log_bus_access : unit -> unit
val end_log_bus_access : unit -> unit

// The PockEmul trace of LOG_LEVEL_ALL (cpu_config.sail): only then.
$ifdef LOG_LEVEL_ALL
val open_json_file = impure { _: "open_json_file" } : (string) -> unit
val read_one_json_line = impure { _: "read_one_json_line" } : (unit) -> bits(8)
val close_json_file = impure { _: "close_json_file" } : (unit) -> unit
val str_json_get_field = impure { _: "str_json_get_field" } : (string) -> string
val int_json_get_field4 = impure { _: "int_json_get_field" } : (string) -> bits(4)
val int_json_get_field8 = impure { _: "int_json_get_field" } : (string) -> bits(8)
val int_json_get_field9 = impure { _: "int_json_get_field" } : (string) -> bits(9)
val int_json_get_field16 = impure { _: "int_json_get_field" } : (string) -> bits(16)
overload int_json_get_field = {int_json_get_field4, int_json_get_field8, int_json_get_field9, int_json_get_field16}

val json_element : (string, vector(5, bits(8)), int) -> string
val json_cpu_register16 : (string, bits(16)) -> string
val json_cpu_register9 : (string, bits(9)) -> string
val json_cpu_register8 : (string, bits(8)) -> string
val json_cpu_register4 : (string, bits(4)) -> string
overload json_cpu_register = {json_cpu_register16, json_cpu_register9, json_cpu_register8, json_cpu_register4}
val json_log_access_elements : unit -> string
val json_cpu_registers : cpu_state -> string
val json_read_expected_cpu_registers : unit -> bool
val json_compare_against_expected : cpu_state -> bool
$endif
