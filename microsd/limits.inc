; SPDX-License-Identifier: GPL-3.0-or-later
; Copyright (C) 2026 Lionel Tchernatinsky
; Limits of the waiting loops. High byte of a 16-bit counter that runs up to 0.
TMOINI  = 0x00          ; card start-up: 65,536 tries
TMOTOK  = 0x00          ; first data byte: 65,536 tries
DIRMAX  = 0xF000        ; folder length: 4096 sectors, the FAT32 limit
CM0TRY  = 100           ; tries of CMD0
