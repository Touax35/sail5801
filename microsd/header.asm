; SPDX-License-Identifier: GPL-3.0-or-later
; Copyright (C) 2026 Lionel Tchernatinsky
; =============================================================
; BASIC command table of the microSD ROM, at 8800H (PV = 0). The system ROM
; finds it by its 55H mark. Tokens E1xx belong to this page.
;
; Not at 8000H: a table there would need tokens E0xx, which the abbreviation
; with a full stop does not find.
; =============================================================

; Word NAME, token, routine. "first" is 0x10 for the first word of a letter.
; "attr" goes into the head of the NEXT word: 0x40 = typed and in programs,
; 0x20 = in programs only for a command; for a function 0x40 = no argument,
; 0x20 = one number.
        .db     0x55
        .db     15                      ; table number
        .ascii  "SDCARD"
        .db     0x0D,0x0D
        JMP     PWRON                   ; 880A: power-on and ALL RESET
        LDI     UH,#0x1B                ; 880D: INPUT #-15: ERROR 27
        .db     0xE0
        BCH     .-3                     ; 8810: PRINT #-15: the same
        .db     0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A
        .dw     0xC4AF                  ; 881D: TRACE of the system ROM
        .db     0xFF
        .dw     0,0,0                   ; A B C
        .dw     WORDS+2                 ; D: second letter of the first word
        .dw     0,0,0,0,0,0,0,0,0,0,0   ; E to O
        .dw     0,0,0,0,0,0,0,0,0,0,0   ; P to Z
WORDS:  .db     0x80+0x10+5
        .ascii  "DLOAD"
        .dw     0xE181,CDLOAD
        .db     0x80+0x40+5
        .ascii  "DSAVE"
        .dw     0xE180,CDSAVE
        .db     0x80+0x40+4
        .ascii  "DIR$"
        .dw     0xE160,FDIR
        .db     0x80+0x20+3
        .ascii  "DIR"
        .dw     0xE185,CDIR
        .db     0x80+0x40+7
        .ascii  "DVERIFY"
        .dw     0xE182,CDVER
        .db     0x80+0x40+6
        .ascii  "DCHAIN"
        .dw     0xE183,CDCHN
        .db     0x80+0x20+4
        .ascii  "DCMD"
        .dw     0xE184,CDCMD
        .db     0x80+0x40+7
        .ascii  "DEFDISK"
        .dw     0xE186,CDDEF
        .db     0x80+0x40+4
        .ascii  "DFRE"
        .dw     0xE161,FDFRE
        .db     0x80+0x20+6
        .ascii  "DSTAT$"
        .dw     0xE157,FDSTAT
        .db     0x80+0x40+0x10          ; end of the letter and of the table
        .db     0xD0
