; SPDX-License-Identifier: GPL-3.0-or-later
; Copyright (C) 2026 Lionel Tchernatinsky
; =============================================================
; File names and text lines, part of basic.asm. A file of its own because it
; fits in the space before the command table.
; =============================================================

; Name of UL characters at X to 11 characters at Y. C = 1: bad name, A = code
PARSE:  LDI     A,#0
        STA     (VPART2)
        LDA     UL
        PSH     A
        PSH     Y
        LDI     UL,#10
        LDI     A,#0x20
1$:     SIN     Y
        LOP     .+2-1$
        POP     Y
        POP     A
        STA     UL
        LDI     UH,#8                   ; room in this part
2$:     DEC     UL
        BCR     8$
        LIN     X
        CPI     A,#0x2E
        BZS     5$
        SJP     CHKCHR
        BCS     9$
        CPI     A,#0x2A
        BZS     4$
        CPI     UH,#0
        BZS     9$
        SIN     Y
        DEC     UH
        BCH     2$
4$:     ORI     (VPART2),#2
        SJP     FILLQ
        BCH     2$
5$:     LDA     (VPART2)
        SHR
        BCS     9$
        CPI     UH,#8
        BZS     9$
        ORI     (VPART2),#1
        LDA     UH
        ADR     Y
        LDI     UH,#3
        BCH     2$
8$:     LDA     (VPART2)
        SHR
        BCS     10$
        CPI     UH,#8
        BZS     9$
        LDA     (VPART2)                ; "BA*" means "BA*.*"
        BZS     10$
        LDI     UH,#3
        SJP     FILLQ
10$:    REC
        RTN
9$:     LDI     A,#ENAME
        STA     (VSTAT)
        SEC
        RTN

; UH times ? to (Y)
FILLQ:  CPI     UH,#0
        BZS     1$
        LDI     A,#0x3F
        SIN     Y
        DEC     UH
        BCH     FILLQ
1$:     RTN

; Character A in upper case, C = 1 if a name cannot have it
CHKCHR: CPI     A,#0x61
        BCR     1$
        CPI     A,#0x7B
        BCS     1$
        ANI     A,#0xDF
1$:     CPI     A,#0x21
        BCR     8$
        CPI     A,#0x7F
        BCS     7$
        CPI     A,#0x2A
        BZS     2$
        CPI     A,#0x3F
        BZR     3$
2$:     PSH     A
        LDA     (VWLD)
        SHR                             ; C = 1: allowed
        POP     A
        BCR     8$
        REC
        RTN
3$:     PSH     X
        PSH     U
        XP      TBADCH
        LDI     UL,#12
4$:     CPA     (X)
        BZS     5$
        INC     X
        LOP     .+2-4$
        POP     U
        POP     X
        REC
        RTN
5$:     POP     U
        POP     X
7$:     SEC
        RTN
8$:     SEC
        RTN
TBADCH: .db     0x22,0x2B,0x2C,0x2F,0x3A,0x3B,0x3C,0x3D,0x3E,0x5B,0x5C,0x5D,0x7C

; Name of 11 characters at X as NAME.EXT to (Y)
FMTNAM: LDI     UL,#7
        SJP     3$
        LDA     (X)
        CPI     A,#0x20
        BZS     4$
        LDI     A,#0x2E
        SIN     Y
        LDI     UL,#2
3$:     LIN     X
        CPI     A,#0x20
        BZS     5$
        SIN     Y
5$:     LOP     .+2-3$
4$:     RTN

; LINE = 24 spaces
CLRLIN: XP      LINE
        LDI     UL,#23
        LDI     A,#0x20
1$:     SIN     X
        LOP     .+2-1$
        RTN

; LINE = name and size of the file in VENT
ENTLIN: SJP     CLRLIN
        XP      VENT
        YP      LINE
        SJP     FMTNAM
        XP      VNUM+3
        YP      VSIZE+3
        SJP     MOV32
        SJP     TOBCD
        YP      LINE+14
        BCH     PUTNUM

; VBCD = VNUM in decimal, 10 digits. VNUM is lost.
TOBCD:  XP      VBCD
        LDI     UL,#4
        LDI     A,#0
1$:     SIN     X
        LOP     .+2-1$
        LDI     UH,#32
2$:     XP      VNUM+3
        SJP     SHL32                   ; C = next bit
        XP      VBCD+4
        LDI     UL,#4
3$:     LDA     (X)
        DCA     (X)
        SDE     X
        LOP     .+2-3$
        DEC     UH
        BZR     2$
        RTN

; VBCD to (Y) as 10 characters without leading zeros
PUTNUM: XP      VBCD
        LDI     UL,#4
        LDI     UH,#0x20                ; leading: space
1$:     LDA     (X)
        AEX
        SJP     3$
        CPI     UL,#0                   ; the last digit always shows
        BZR     2$
        LDI     UH,#0x30
2$:     LIN     X
        SJP     3$
        LOP     .+2-1$
        RTN
3$:     ANI     A,#0x0F
        BZS     4$
        LDI     UH,#0x30
        ORI     A,#0x30
        SIN     Y
        RTN
4$:     LDA     UH
        SIN     Y
        RTN
