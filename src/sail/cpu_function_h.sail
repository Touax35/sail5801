/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

val add_and_flags : (bits(8), bits(8), bits(1)) -> bits(8)
val decimaladd_and_flags : (bits(8), bits(8), bits(1)) -> unit
val sub_and_flags : (bits(8), bits(8), bits(1)) -> bits(8)
val decimalsub_and_flags : (bits(8), bits(8), bits(1)) -> unit
val add16 : (bits(16), bits(8)) -> bits(16)
val sub16 : (bits(16), bits(8)) -> bits(16)
val add8 : (bits(8), bits(8)) -> bits(8)
val sub8 : (bits(8), bits(8)) -> bits(8)
