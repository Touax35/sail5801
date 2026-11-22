/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

val sprintf_hex_c16 = pure { _: "sprintf_hex_c" } : (string, bits(16)) -> string
val sprintf_hex16 : bits(16) -> string
val sprintf_hex_c9 = pure { _: "sprintf_hex_c" } : (string, bits(9)) -> string
val sprintf_hex9 : bits(9) -> string
val sprintf_hex_c8 = pure { _: "sprintf_hex_c" } : (string, bits(8)) -> string
val sprintf_hex8 : bits(8) -> string
val sprintf_hex_c4 = pure { _: "sprintf_hex_c" } : (string, bits(4)) -> string
val sprintf_hex4 : bits(4) -> string
overload hex_strf = {sprintf_hex16, sprintf_hex9, sprintf_hex8, sprintf_hex4}
val printf_hex_c16 = impure { _: "printf_hex_c" } : (string, bits(16)) -> unit
val printf_hex16 : bits(16) -> unit
val printf_hex_c9 = impure { _: "printf_hex_c" } : (string, bits(9)) -> unit
val printf_hex9 : bits(9) -> unit
val printf_hex_c8 = impure { _: "printf_hex_c" } : (string, bits(8)) -> unit
val printf_hex8 : bits(8) -> unit
overload printf_hex = {printf_hex16, printf_hex9, printf_hex8}

