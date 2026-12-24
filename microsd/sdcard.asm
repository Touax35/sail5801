; SPDX-License-Identifier: GPL-3.0-or-later
; Copyright (C) 2026 Lionel Tchernatinsky
; Card commands of the microSD routines, part of sdfat.asm. A file of its own
; so that the command table can stand at 8800H between the two.

; =============================================================
; Card
; =============================================================

; VARG = the address of sector VLBA
SETARG: XP      VARG+3
        YP      VLBA+3
        SJP     MOV32
        LDA     (VHC)
        BZR     1$
        XP      VARG+3                  ; byte address: 512 * sector
        SJP     SHL32
        LDA     (VARG+1)
        STA     (VARG)
        LDA     (VARG+2)
        STA     (VARG+1)
        LDA     (VARG+3)
        STA     (VARG+2)
        LDI     A,#0
        STA     (VARG+3)
1$:     RTN

; Open sector VLBA for SDGET
SDREAD: SJP     SDEND
        SJP     SETARG
        LDI     A,#0x40+17
        SJP     CMD
        CPI     A,#0
        BZS     2$
        LDI     A,#ECMD
        JMP     THROW
2$:     ORI     #(IOPC),#0x08           ; clear the CRC until the data starts
        LDI     A,#TMOTOK
        STA     (VTMO)
        LDI     A,#0
        STA     (VTMO+1)
3$:     SJP     RECV
        CPI     A,#0xFE
        BZS     4$
        CPI     A,#0xFF
        BZR     5$
        ADI     (VTMO+1),#1
        BCR     3$
        ADI     (VTMO),#1
        BCR     3$
        LDI     A,#ETOKTO
        JMP     THROW
5$:     LDI     A,#ETOKEN
        JMP     THROW
4$:     ANI     #(IOPC),#0xF7
        LDI     A,#0xFE                 ; -512
        STA     (VREM)
        LDI     A,#0
        STA     (VREM+1)
        RTN

; Start the card
SDINIT: LDI     A,#0
        STA     #(IODDA)
        STA     #(IOMSK)
        STA     #(IOPC)                 ; not selected, low speed
        LDI     A,#0xFF
        STA     #(IODDB)
        LDI     UL,#11                  ; at least 74 clocks
1$:     SJP     RECV
        LOP     .+2-1$
        SJP     ZARG
        LDI     UH,#CM0TRY
2$:     LDI     A,#0x40+0
        SJP     CMD
        CPI     A,#0x01
        BZS     3$
        DEC     UH
        BZR     2$
        LDI     A,#ENOCRD
        JMP     THROW
3$:     LDI     A,#0x01                 ; CMD8: 2.7 to 3.6 V, pattern AA
        STA     (VARG+2)
        LDI     A,#0xAA
        STA     (VARG+3)
        LDI     A,#0x40+8
        SJP     CMD
        BII     A,#0x80
        BZR     6$
        BII     A,#0x04
        BZS     4$
        LDI     A,#0                    ; unknown command: version 1
        BCH     5$
4$:     SJP     RECV
        SJP     RECV
        SJP     RECV
        CPI     A,#0x01
        BZR     6$
        SJP     RECV
        CPI     A,#0xAA
        BZR     6$
        LDI     A,#0x40
5$:     STA     (VV2)
        STA     (VHC)
        LDI     A,#TMOINI
        STA     (VTMO)
        LDI     A,#0
        STA     (VTMO+1)
7$:     SJP     ZARG                    ; ACMD41 until the card is ready
        LDI     A,#0x40+55
        SJP     CMD
        LDA     (VV2)
        STA     (VARG)
        LDI     A,#0x40+41
        SJP     CMD
        CPI     A,#0
        BZS     8$
        ADI     (VTMO+1),#1
        BCR     7$
        ADI     (VTMO),#1
        BCR     7$
        LDI     A,#EINITO
        JMP     THROW
6$:     LDI     A,#EBADCD
        JMP     THROW
8$:     SJP     ZARG
        LDA     (VV2)
        BZS     9$
        LDI     A,#0x40+58              ; bit 30: addressed in sectors
        SJP     CMD
        CPI     A,#0
        BZR     6$
        SJP     RECV
        ANI     A,#0x40
        STA     (VHC)
        SJP     RECV
        SJP     RECV
        SJP     RECV
        LDA     (VHC)
        BZR     10$
9$:     LDI     A,#2                    ; sectors of 512 bytes
        STA     (VARG+2)
        LDI     A,#0x40+16
        SJP     CMD
        CPI     A,#0
        BZR     6$
10$:    ORI     #(IOPC),#0x02           ; high speed
        ; falls through

; Release the card
DESEL:  ANI     #(IOPC),#0xFE
        BCH     RECV

ZARG:   XP      VARG+3
        JMP     ZERO32

; Send command A with argument VARG; the answer R1 is in A. Keeps UH.
CMD:    STA     (VCMD)
        SJP     DESEL
        ORI     #(IOPC),#0x01
        SJP     RECV
        LDA     (VCMD)
        SJP     XFER
        LDA     (VARG)
        SJP     XFER
        LDA     (VARG+1)
        SJP     XFER
        LDA     (VARG+2)
        SJP     XFER
        LDA     (VARG+3)
        SJP     XFER
        LDA     (VCMD)                  ; only these two need their CRC
        CPI     A,#0x40+0
        BZR     1$
        LDI     A,#0x95
        BCH     3$
1$:     CPI     A,#0x40+8
        BZR     2$
        LDI     A,#0x87
        BCH     3$
2$:     LDI     A,#0x01
3$:     SJP     XFER
        LDI     UL,#9
4$:     SJP     RECV
        BII     A,#0x80
        BZS     5$
        LOP     .+2-4$
5$:     RTN

; Exchange one byte. RECV sends FF, XFER sends A, GO repeats the last byte sent.
RECV:   LDI     A,#0xFF
XFER:   STA     #(IOPB)
GO:     LDA     #(IOPC)
        EAI     #0x04
        STA     #(IOPC)
1$:     BII     #(IOMSK),#0x10
        BZS     1$
        LDA     #(IOPA)
        RTN
