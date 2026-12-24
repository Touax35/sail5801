; SPDX-License-Identifier: GPL-3.0-or-later
; Copyright (C) 2026 Lionel Tchernatinsky
; ROM of the microSD interface, 8000H-99FFH (ME0, PV = 0)
        .lh5801
        .include "config.inc"
        .include "limits.inc"
        .area   CODE (ABS)
        .org    ROMORG
; Entry points for machine code programs. The first byte must not be 55H.
        JMP     FMOUNT                  ; 8000
        JMP     FOPEN                   ; 8003
        JMP     FREAD                   ; 8006
        JMP     FCLOSE                  ; 8009
        JMP     FLIST                   ; 800C
        JMP     FNEXT                   ; 800F
        JMP     FNEW                    ; 8012
        JMP     FWRITE                  ; 8015
        JMP     FWCLOS                  ; 8018
        JMP     FWABRT                  ; 801B
        JMP     FDEL                    ; 801E
        JMP     FRENAM                  ; 8021
        .include "sdfat.asm"
        .include "text.asm"
TEXEND:
        .org    ROMORG+0x0800
        .include "header.asm"
        .include "sdcard.asm"
        .include "sdwrite.asm"
        .include "basic.asm"
ROMEND:
