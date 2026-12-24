; SPDX-License-Identifier: GPL-3.0-or-later
; Copyright (C) 2026 Lionel Tchernatinsky
; Addresses of the interface. Provisional: to be set from the PC-1500 decoder.
ROMORG  = 0x8000        ; ROM, ME0
IO      = 0xC000        ; LH5810, ME1
VARS    = 0x9E00        ; 256 bytes of RAM, ME0, one page
BUF     = 0x9A00        ; 512 bytes of RAM, ME0, even page: data sector
FBUF    = 0x9C00        ; 512 bytes of RAM, ME0, even page: FAT or folder sector
