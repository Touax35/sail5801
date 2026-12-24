; SPDX-License-Identifier: GPL-3.0-or-later
; Copyright (C) 2026 Lionel Tchernatinsky
; =============================================================
; BASIC commands of the microSD ROM. Needs sdfat.asm and sdwrite.asm.
;
; The command names and their arguments follow the floppy interface of
; TRAMsoft. See the specification.
;
; A command gets Y = the program text after its name, and ends with NEXTST.
; A function gets its argument in AR-X, returns its value there with UH = 0,
; or an error number in UH.
;
; System ROM routines used (the same addresses in revisions A01, A03, A04):
;   (C2) c,d  next character is c, else branch   (C4) c,d  same, U already read
;   (C6)      Y back to the character in U       (C8) d    end of the statement
;   (D0) r,d  AR-X to U                          (D8)      Z = 1: typed command
;   (DE) d    calculate an expression to AR-X    (DC)      text in AR-X: X, UL
;   (E0) ERROR UH   (E2) next statement   (E4) ERROR 1   (EC) AR-X = 0
;   (E8) normalise AR-X   (F2) clear the display   (CC) X = word at 78xx
;   (F6) word at an address = U
; =============================================================

ENAME   = 0x19          ; bad file name
ECMDU   = 0x1A          ; unknown DCMD command
EMEM    = 0x1B          ; not enough memory
EVERFY  = 0x1C          ; difference found by DVERIFY
ETYPE   = 0x1D          ; not a file of this type, or damaged

VSTAT   = VARS+196      ; 1  result of the last command, for DSTAT$
VSTX    = VARS+197      ; 1  files deleted
VOP     = VARS+198      ; 1  1 = the command writes
VTYP    = VARS+199      ; 1  1 = M variant
VBEG    = VARS+200      ; 1  1 = load address given
VMODE   = VARS+201      ; 1  0 load, 1 verify, 2 chain
VPTR    = VARS+202      ; 2  memory address
VCN     = VARS+204      ; 2  bytes left - 1
VWLD    = VARS+206      ; 1  1 = * and ? allowed in the name
VPART2  = VARS+207      ; 1  parser: bit 0 = after the dot, bit 1 = * seen
VNUM    = VARS+208      ; 4
VHDR    = VARS+212      ; 27 file header
VBCD    = VARS+240      ; 5
VSTA    = VARS+246      ; 2  start of the program
LINE    = VARS+256      ; 26 text line
CMDB    = VARS+288      ; 40 DCMD text

HDRLEN  = 27
STATUS  = 0x764F        ; b4 RESERVE mode
ERRB    = 0x7885

        .macro  NEXTCH  c, where        ; next character c, else branch
        .db     0xC2
        .db     c
        .db     where-.-1
        .endm
        .macro  THISCH  c, where        ; character already read is c, else branch
        .db     0xC4
        .db     c
        .db     where-.-1
        .endm
        .macro  EXPR    where           ; expression to AR-X, error in UH: branch
        .db     0xDE
        .db     where-.-1
        .endm
        .macro  TOU     range, where    ; AR-X to U
        .db     0xD0
        .db     range
        .db     where-.-1
        .endm
        .macro  ENDST   where           ; end of the statement, else branch
        .db     0xC8
        .db     where-.-1
        .endm
        .macro  VMJ1    n
        .db     0xCD
        .db     n
        .endm
        .macro  NEXTST                  ; next statement, Y after its end
        DEC     Y
        .db     0xE2
        .endm

; Power-on: UH = 2, the search counter of the system ROM (PV = 0)
PWRON:  SJP     FINIT
        STA     (VSTAT)
        STA     (VSTX)
        LDI     UH,#2
        RTN

; =============================================================
; DSAVE "name"   DSAVE M "name",begin,end[,start]
; =============================================================
CDSAVE: LDI     A,#1
        SJP     BEGIN
        SJP     GETM
        SJP     GETNAM
        LDA     (VTYP)
        BZR     3$
        ENDST   SYNT1
        BII     (STATUS),#0x10
        BZR     1$
        VMJ1    0x14                    ; X = start, U = length - 1
        BCS     2$
        NEXTST                          ; no program: nothing to save
1$:     VMJ1    0x38                    ; reserve memory
        BCR     ERRU1
        LDI     UH,#0
        LDI     UL,#187
        LDI     A,#0x41
        BCH     4$
2$:     LDI     A,#0x40
4$:     STA     (VHDR+1)
        SJP     SETSTA
        LDA     UH
        STA     (VHDR+23)
        LDA     UL
        STA     (VHDR+24)
        LDI     A,#0xFF
        STA     (VHDR+25)
        STA     (VHDR+26)
        BCH     SAVE

3$:     NEXTCH  0x2C, SYNT1
        EXPR    ERRU1
        TOU     0, ERRU1
        LDX     U
        SJP     SETSTA
        NEXTCH  0x2C, SYNT1
        EXPR    ERRU1
        TOU     0, ERRU1
        SEC
        LDA     UL
        SBC     (VHDR+22)
        STA     (VHDR+24)
        LDA     UH
        SBC     (VHDR+21)
        STA     (VHDR+23)
        LDI     UH,#19                  ; end before begin
        BCR     ERRU1
        LDI     A,#0xFF
        STA     (VHDR+25)
        STA     (VHDR+26)
        LDI     A,#0x42
        STA     (VHDR+1)
        NEXTCH  0x2C, DSAVE5
        EXPR    ERRU1
        TOU     0, ERRU1
        LDA     UH
        STA     (VHDR+25)
        LDA     UL
        STA     (VHDR+26)
        ENDST   SYNT1
        BCH     SAVE
SYNT1:  .db     0xE4
ERRU1:  .db     0xE0
DSAVE5: THISCH  0x3A, 6$
        BCH     SAVE
6$:     THISCH  0x0D, SYNT1

SAVE:   PSH     Y
        SJP     HDRTXT
        LDA     (VHDR+21)
        STA     (VSTA)
        LDA     (VHDR+22)
        STA     (VSTA+1)
        SJP     FMOUNT
        BCS     2$
        XP      VNAME
        SJP     FNEW
        BCS     2$
        XP      VHDR
        LDI     UH,#0
        LDI     UL,#HDRLEN-1
        SJP     WRBLK
        BCS     1$
        LDA     (VHDR+23)
        STA     UH
        LDA     (VHDR+24)
        STA     UL
        LDA     (VSTA)
        STA     XH
        LDA     (VSTA+1)
        STA     XL
        SJP     WRBLK
        BCS     1$
        SJP     FWCLOS
        BCR     DONE
1$:     STA     (VSTAT)
        SJP     FWABRT
        LDA     (VSTAT)
2$:     JMP     FAIL
DONE:   POP     Y
        NEXTST

; Header: address X
SETSTA: LDA     XH
        STA     (VHDR+21)
        LDA     XL
        STA     (VHDR+22)
        RTN

; Header: mark and file name
HDRTXT: LDI     A,#0x01
        STA     (VHDR)
        LDI     A,#0x43
        STA     (VHDR+2)
        LDI     A,#0x4F
        STA     (VHDR+3)
        LDI     A,#0x4D
        STA     (VHDR+4)
        YP      VHDR+5
        PSH     Y
        LDI     UL,#15
        LDI     A,#0
1$:     SIN     Y
        LOP     .+2-1$
        POP     Y
        XP      VNAME
        JMP     FMTNAM

; Write U + 1 bytes from X
WRBLK:  SJP     SETBLK
1$:     SJP     NXPTR
        LDA     (X)
        SJP     FWRITE
        BCS     2$
        SJP     COUNT
        BCS     1$
        REC
2$:     RTN

SETBLK: LDA     XH
        STA     (VPTR)
        LDA     XL
        STA     (VPTR+1)
        LDA     UH
        STA     (VCN)
        LDA     UL
        STA     (VCN+1)
        RTN

; X = VPTR, then VPTR = VPTR + 1
NXPTR:  LDA     (VPTR)
        STA     XH
        LDA     (VPTR+1)
        STA     XL
        ADI     (VPTR+1),#1
        BCR     1$
        ADI     (VPTR),#1
1$:     RTN

; VCN = VCN - 1, C = 0 after the last byte
COUNT:  ADI     (VCN+1),#0xFF
        BCS     1$
        ADI     (VCN),#0xFF
1$:     RTN

; =============================================================
; DLOAD "name"   DLOAD M "name"[,begin]   DVERIFY the same
; DCHAIN "name"[,line or label]
; =============================================================
CDVER:  LDI     A,#1
        BCH     LOAD0
CDLOAD: LDI     A,#0
LOAD0:  PSH     A
        LDI     A,#0
        SJP     BEGIN
        POP     A
        STA     (VMODE)
        SJP     GETM
        SJP     GETNAW
        LDA     (VTYP)
        BZR     LOADM
        ENDST   SYNT2
        LDA     (VMODE)
        BZR     LOAD
        .db     0xD8                    ; DLOAD of a program: typed only
        BZS     LOAD
SYNT2:  .db     0xE4
LOADM:  NEXTCH  0x2C, 2$
        EXPR    ERRU2
        TOU     0, ERRU2
        LDA     UH
        STA     (VSTA)
        LDA     UL
        STA     (VSTA+1)
        LDI     A,#1
        STA     (VBEG)
        ENDST   SYNT2
        BCH     LOAD
2$:     THISCH  0x0D, 3$
        BCH     LOAD
3$:     THISCH  0x3A, SYNT2
        BCH     LOAD
ERRU2:  .db     0xE0

CDCHN:  LDI     A,#0
        SJP     BEGIN
        LDI     A,#2
        STA     (VMODE)
        LDI     A,#0
        STA     (VTYP)
        SJP     GETNAW
        ENDST   1$
        .db     0xEC                    ; from the first line
        BCH     LOAD
1$:     THISCH  0x2C, SYNT2
        EXPR    ERRU2
        TOU     0x83, ERRU2             ; line number or label
        CPI     UH,#0xFF
        BZR     2$
        SJP     0xDF9B                  ; label to the string buffer
        .db     ERRU2-.-1
2$:     ENDST   SYNT2

LOAD:   PSH     Y
        SJP     FMOUNT
        BCS     1$
        XP      VNAME
        SJP     FOPEN
        BCS     1$
        XP      VHDR
        LDI     UH,#0
        LDI     UL,#HDRLEN-1
        SJP     RDBLK
        BCS     1$
        LDA     (VHDR)
        CPI     A,#0x01
        BZR     3$
        LDA     (VHDR+2)
        CPI     A,#0x43
        BZR     3$
        LDA     (VHDR+3)
        CPI     A,#0x4F
        BZR     3$
        LDA     (VHDR+4)
        CPI     A,#0x4D
        BZR     3$
        ; the file must hold all bytes that the header promises
        LDA     (VSIZE)
        ORA     (VSIZE+1)
        BZR     4$
        SEC
        LDA     (VSIZE+3)
        SBI     A,#HDRLEN+1
        STA     XL
        LDA     (VSIZE+2)
        SBI     A,#0
        STA     XH
        BCR     3$
        LDA     XL                      ; C = 1
        SBC     (VHDR+24)
        LDA     XH
        SBC     (VHDR+23)
        BCS     4$
3$:     LDI     A,#ETYPE
1$:     JMP     FAIL
4$:     LDA     (VHDR+23)
        STA     UH
        LDA     (VHDR+24)
        STA     UL
        LDA     (VTYP)
        BZS     LODPRG
        ; machine code or data
        LDA     (VHDR+1)
        CPI     A,#0x42
        BZR     3$
        LDA     (VBEG)
        BZR     5$
        LDA     (VHDR+21)
        STA     (VSTA)
        LDA     (VHDR+22)
        STA     (VSTA+1)
5$:     SJP     LDBODY
        BCS     1$
        LDA     (VBEG)
        ORA     (VMODE)
        BZR     6$
        LDA     (VHDR+25)
        AND     (VHDR+26)
        CPI     A,#0xFF
        BZS     6$
        LDA     (VHDR+25)
        STA     XH
        LDA     (VHDR+26)
        STA     XL
        POP     Y
        STX     P                       ; start it, as CLOAD M does
6$:     JMP     DONE

; Load U + 1 bytes to VSTA, or compare them
LDBODY: LDA     (VSTA)
        STA     XH
        LDA     (VSTA+1)
        STA     XL
        SJP     RDBLKV
        BCS     1$
        SJP     FCLOSE
        REC
1$:     RTN

LODPRG: BII     (STATUS),#0x10
        BZS     2$
        ; reserve memory
        LDA     (VHDR+1)
        CPI     A,#0x41
        BZR     LDTYP
        LDA     (VHDR+23)
        BZR     LDTYP
        LDA     (VHDR+24)
        CPI     A,#190
        BCS     LDTYP
        PSH     U
        VMJ1    0x38
        POP     U
        BCS     1$
        LDI     UH,#0x18                ; protected
        POP     Y
        .db     0xE0
1$:     SJP     SETVST
        SJP     LDBODY
        BCS     LDFAIL
        JMP     DONE
2$:     LDA     (VHDR+1)
        CPI     A,#0x40
        BZR     LDTYP
        SJP     0xDFD9                  ; X = program start, U = room - 1
        BCR     LDMEM
        SJP     SETVST
        LDA     (VHDR+24)               ; fits with its end mark?
        SEC
        SBC     UL
        LDA     (VHDR+23)
        SBC     UH
        BCS     LDMEM
        LDA     (VHDR+23)
        STA     UH
        LDA     (VHDR+24)
        STA     UL
        LDA     (VMODE)
        CPI     A,#1
        BZS     LDVER
        CPI     A,#2
        BZR     3$
        LDI     A,#0                    ; DCHAIN: the old program will be gone
        STA     (0x789C)
        STA     (0x789D)
        POP     Y
        LDI     YH,#0
        PSH     Y
3$:     SJP     LDBODY
        PSH     A
        LDA     (VPTR)
        STA     UH
        LDA     (VPTR+1)
        STA     UL
        BCS     LDBAD
        SJP     PRGEND
        POP     A
        LDA     (VMODE)
        CPI     A,#2
        BZS     CHAIN2
        JMP     DONE
LDVER:  SJP     LDBODY
        BCS     LDFAIL
        SJP     NXPTR                   ; the end mark must follow
        LDA     (X)
        CPI     A,#0xFF
        BZR     1$
        JMP     DONE
1$:     LDI     A,#EVERFY
        BCH     LDFAIL
LDBAD:  SJP     PRGEND                  ; drops overwritten variables
        LDA     (VSTA)
        STA     UH
        LDA     (VSTA+1)
        STA     UL
        SJP     PRGEND                  ; no program
        POP     A
LDFAIL: JMP     FAIL
LDTYP:  LDI     A,#ETYPE
        BCH     LDFAIL
LDMEM:  LDI     A,#EMEM
        BCH     LDFAIL

SETVST: LDA     XH
        STA     (VSTA)
        LDA     XL
        STA     (VSTA+1)
        RTN

; The program is at VSTA and its end mark goes to U
PRGEND: LDI     A,#0xFF
        STA     (U)
        .db     0xF6
        .db     0x78,0x67
        LDA     (VSTA)
        STA     UH
        LDA     (VSTA+1)
        STA     UL
        .db     0xF6
        .db     0x78,0x69
        JMP     0xD09C

; Run the chained program, as CHAIN of the CE-150 does
CHAIN2: POP     Y
        SJP     0xCC9C                  ; line or label in AR-X
        .db     9$-.-1
        LDA     UL
        BZR     1$
        .db     0xCC,0x65
        SJP     0xD0B4                  ; the first line
1$:     LDA     (0x7B0E)
        PSH     A
        SJP     0xD00D
        POP     A
        STA     (0x7B0E)
        JMP     0xC8C1
9$:     .db     0xE0

; Read U + 1 bytes to X. RDBLKV compares them if VMODE = 1.
RDBLK:  SJP     SETBLK
1$:     SJP     FREAD
        BCS     2$
        PSH     A
        SJP     NXPTR
        POP     A
        STA     (X)
        SJP     COUNT
        BCS     1$
        REC
2$:     RTN
RDBLKV: LDA     (VMODE)
        CPI     A,#1
        BZR     RDBLK
        SJP     SETBLK
1$:     SJP     FREAD
        BCS     2$
        PSH     A
        SJP     NXPTR
        POP     A
        CPA     (X)
        BZR     3$
        SJP     COUNT
        BCS     1$
        REC
2$:     RTN
3$:     LDI     A,#EVERFY
        SEC
        RTN

; =============================================================
; DIR [drive]: one file on the display; ENTER or cursor down = next
; =============================================================
CDIR:   LDI     A,#0
        SJP     BEGIN
        SJP     DRIVE
        PSH     Y
        SJP     FMOUNT
        BCS     4$
        SJP     FLIST
        BCS     4$
1$:     SJP     FNEXT
        BCS     2$
        SJP     ENTLIN
        SJP     SHOW
        BCS     3$
        BCH     1$
2$:     CPI     A,#EEOF
        BZR     4$
        SJP     FRELIN
        SJP     SHOW
3$:     .db     0xF2
        JMP     DONE
4$:     JMP     FAIL

; Show LINE and wait for a key. C = 0: ENTER or cursor down
SHOW:   .db     0xF2
        LDI     UH,#>(LINE)
        LDI     UL,#<(LINE)
        LDI     XL,#24
        SJP     0xED3B
        SJP     0xE243
        BCS     1$
        CPI     A,#0x0D
        BZS     2$
        CPI     A,#0x0A
        BZS     2$
        SEC
        RTN
1$:     ANI     #(0xF00B),#0xFD         ; BREAK key: clear its flag
        SEC
        RTN
2$:     REC
        RTN

; =============================================================
; DEFDISK drive: accepted for programs written for the floppy interface
; =============================================================
CDDEF:  EXPR    ERRU3
        ENDST   SYNT3
        NEXTST
SYNT3:  .db     0xE4
ERRU3:  .db     0xE0

; Optional drive number at the end of a statement
DRIVE:  ENDST   1$
        RTN
1$:     .db     0xC6
DRIVE2: EXPR    ERRU3
        ENDST   SYNT3
        RTN

; =============================================================
; DCMD "S:name"   "R:new=old"   "I"   [,drive]
; =============================================================
CDCMD:  LDI     A,#1
        SJP     BEGIN
        SJP     GETTXT                  ; X = text, UL = length
        CPI     UL,#0
        BZS     11$
        CPI     UL,#41
        BCS     11$
        PSH     Y
        YP      CMDB
        LDA     UL
        STA     (VCN+1)
        DEC     UL
1$:     TIN
        LOP     .+2-1$
        POP     Y
        ENDST   2$
        BCH     3$
2$:     THISCH  0x2C, SYNT3
        SJP     DRIVE2
3$:     PSH     Y
        SJP     FMOUNT
        BCS     10$
        LDA     (CMDB)
        ANI     A,#0xDF
        CPI     A,#0x49                 ; I
        BZS     9$
        PSH     A
        ; skip to the colon
        XP      CMDB
        LDA     (VCN+1)
        STA     UL
4$:     DEC     UL
        BCR     12$
        LIN     X
        CPI     A,#0x3A
        BZR     4$
        POP     A
        CPI     A,#0x53                 ; S
        BZR     5$
        LDI     A,#1
        STA     (VWLD)
        YP      VNAME
        SJP     PARSE
        BCS     10$
        XP      VNAME
        SJP     FDEL
        BCS     10$
        LDA     (VDEL)
        STA     (VSTX)
        LDI     A,#0xFF                 ; result: files deleted
        STA     (VSTAT)
        BCH     9$
5$:     CPI     A,#0x52                 ; R
        BZR     11$
        PSH     X                       ; length up to the =
        LDI     UH,#0
6$:     DEC     UL
        BCR     13$
        LIN     X
        CPI     A,#0x3D
        BZS     7$
        INC     UH
        BCH     6$
7$:     STX     Y
        POP     X
        PSH     Y                       ; the old name
        LDA     UL
        PSH     A
        LDA     UH
        STA     UL
        LDI     A,#0
        STA     (VWLD)
        YP      VNAM2
        SJP     PARSE
        POP     A                       ; keeps C
        POP     X
        STA     UL
        LDA     (VSTAT)                 ; A = the code of a bad name
        BCS     10$
        YP      VNAME
        SJP     PARSE
        BCS     10$
        SJP     FRENAM
        BCS     10$
9$:     JMP     DONE
10$:    JMP     FAIL
12$:    POP     A
        BCH     11$
13$:    POP     X
11$:    LDI     A,#ECMDU
        BCH     10$

; =============================================================
; DIR$ n: text line of a file, as DIR shows it. 0 = volume label,
; number of files + 1 = free space, above that ""
; =============================================================
FDIR:   TOU     0, FERRU
        LDA     UH
        STA     (VCN)
        LDA     UL
        STA     (VCN+1)
        SJP     FBEGIN
        SJP     MOUNTN
        BCS     FFAIL
        LDA     (VCN)
        ORA     (VCN+1)
        BZR     2$
        SJP     FLABEL
        BCS     1$
        LDI     A,#11
        BCH     RETSTR
1$:     CPI     A,#EEOF
        BZR     FFAIL
        XP      TNONAM
        LDI     A,#7
        BCH     RETSTR
2$:     SJP     FLIST
        BCS     FFAIL
3$:     SJP     FNEXT
        BCS     4$
        ADI     (VCN+1),#0xFF
        BCS     5$
        ADI     (VCN),#0xFF
5$:     LDA     (VCN)
        ORA     (VCN+1)
        BZR     3$
        SJP     SDENDE                  ; leave no sector open
        BCS     FFAIL
        SJP     ENTLIN
        BCH     6$
4$:     CPI     A,#EEOF
        BZR     FFAIL
        LDA     (VCN)                   ; one more than the files?
        BZR     7$
        LDA     (VCN+1)
        CPI     A,#1
        BZR     7$
        SJP     FRELIN
6$:     LDI     A,#24
        XP      LINE
        BCH     RETSTR
7$:     LDI     A,#0
        ; falls through

; Return the text at X, length A
RETSTR: VMJ1    0x24                    ; AR-X = pointer and length
        SJP     0xDFA0                  ; copy to the string buffer
        .db     FERRU-.-1
        LDI     UH,#0
FERRU:  RTN

; Function error with FAT code A
FFAIL:  SJP     ERRNUM
        RTN
TNONAM: .ascii  "NO NAME"

SDENDE: SJP     ENTER
        SJP     SDEND
        REC
        RTN

; Mount unless it is done
MOUNTN: LDA     (VMNT)
        BZS     1$
        REC
        RTN
1$:     JMP     FMOUNT

; =============================================================
; DFRE drive: free space in KB, -1 if the card does not say
; =============================================================
FDFRE:  SJP     FBEGIN
        SJP     MOUNTN
        BCS     FFAIL
        SJP     FREEKB
        PSH     A
        SJP     TOBCD
        .db     0xEC                    ; AR-X = 0
        LDI     YH,#0x7A
        LDI     YL,#0x02
        XP      VBCD
        LDI     UL,#4
1$:     TIN
        LOP     .+2-1$
        LDI     A,#9                    ; 10 digits before the point
        STA     (0x7A00)
        LDI     YH,#0x7A
        LDI     XH,#0x7A
        .db     0xE8
        POP     A
        CPI     A,#0
        BZR     2$
        .db     0xEC                    ; -1
        LDI     A,#0x80
        STA     (0x7A01)
        LDI     A,#0x10
        STA     (0x7A02)
2$:     LDI     UH,#0
        RTN

; VNUM = free space in KB, A = 1; A = 0 if it is not known
FREEKB: LDA     (VFREE)
        CPI     A,#0xFF
        BZR     1$
        LDI     A,#0
        RTN
1$:     XP      VNUM+3
        YP      VFREE+3
        SJP     MOV32
        LDA     (VSPC)
        STA     UH
2$:     LDA     UH
        SHR
        BZS     3$
        STA     UH
        XP      VNUM+3
        SJP     SHL32
        BCH     2$
3$:     XP      VNUM
        SJP     SHR32
        LDI     A,#1
        RTN

; =============================================================
; DSTAT$: result of the last command, "nn,text,xx,00". xx = internal code,
; or the number of files deleted
; =============================================================
FDSTAT: YP      LINE
        XP      STABLE
1$:     LIN     X                       ; first entry with a limit above the code
        STA     UL
        LDA     (VSTAT)
        CPA     (X)
        BCS     2$
2$:     LDA     UL
        CPA     (VSTAT)
        BCS     3$                      ; UL >= code
        INC     X                       ; skip number and text
4$:     LIN     X
        BZR     4$
        BCH     1$
3$:     LIN     X
        SJP     PUT2D
5$:     LIN     X
        BZS     6$
        SIN     Y
        BCH     5$
6$:     LDA     (VSTAT)
        CPI     A,#0xFF
        BZR     7$
        LDA     (VSTX)
7$:     SJP     PUT2D
        LDI     A,#0x2C
        SIN     Y
        LDI     A,#0x30
        SIN     Y
        SIN     Y
        LDA     YL
        SEC
        SBI     A,#<(LINE)
        XP      LINE
        JMP     RETSTR

; A (0 to 99) as two digits to (Y). Uses UH.
PUT2D:  LDI     UH,#0x2F
1$:     INC     UH
        SEC
        SBI     A,#10
        BCS     1$
        REC
        ADI     A,#10+0x30
        PSH     A
        LDA     UH
        SIN     Y
        POP     A
        SIN     Y
        RTN

; Highest code, number, text, 0. The numbers are those that the floppy
; drives used.
STABLE: .db     0x00,0
        .asciz  ", OK,"
        .db     ECMD,74
        .asciz  ",DRIVE NOT READY,"
        .db     ECRC,20
        .asciz  ",READ ERROR,"
        .db     EWRITE,25
        .asciz  ",WRITE ERROR,"
        .db     ENOMNT,74
        .asciz  ",DRIVE NOT READY,"
        .db     ENOFIL,62
        .asciz  ",FILE NOT FOUND,"
        .db     EEOF,64
        .asciz  ",FILE TYPE MISMATCH,"
        .db     ECHAIN,71
        .asciz  ",DIR ERROR,"
        .db     EEXIST,63
        .asciz  ",FILE EXISTS,"
        .db     EFULL,72
        .asciz  ",DISK FULL,"
        .db     EROFS,26
        .asciz  ",WRITE PROTECT ON,"
        .db     ECMDU,33
        .asciz  ",SYNTAX ERROR,"
        .db     EMEM,0
        .asciz  ", OK,"
        .db     EVERFY,28
        .asciz  ",VERIFY ERROR,"
        .db     ETYPE,64
        .asciz  ",FILE TYPE MISMATCH,"
        .db     0xFF,1
        .asciz  ",FILES SCRATCHED,"

; =============================================================
; Common parts
; =============================================================

; Start of a command, A = 1 if it writes. DSTAT$ becomes "OK".
BEGIN:  STA     (VOP)
        LDI     A,#0
        STA     (VSTAT)
        STA     (VBEG)
        RTN
FBEGIN: LDI     A,#0
        BCH     BEGIN

; End a command with FAT code A: ERROR 128 to 132. Y is on the stack.
FAIL:   SJP     ERRNUM
        POP     Y
        .db     0xE0

; UH = BASIC error number of code A, and VSTAT = A
ERRNUM: STA     (VSTAT)
        LDI     UH,#132                 ; not ready
        CPI     A,#ECMD+1
        BCR     1$
        CPI     A,#ENOVOL
        BZS     1$
        CPI     A,#ENOMNT
        BZS     1$
        LDI     UH,#129                 ; not enough memory
        CPI     A,#EMEM
        BZS     1$
        LDI     UH,#128                 ; difference, wrong type
        BCS     1$
        LDI     UH,#130                 ; reading
        LDA     (VOP)
        BZS     1$
        LDI     UH,#131                 ; writing
1$:     RTN

; VTYP = 1 if the letter M follows (but not the variable M$)
GETM:   LDI     A,#0
        STA     (VTYP)
        NEXTCH  0x4D, 1$
        LDA     (Y)
        CPI     A,#0x24
        BZS     2$
        LDI     A,#1
        STA     (VTYP)
        RTN
2$:     DEC     Y
        RTN
1$:     .db     0xC6
        RTN

; File name to VNAME. GETNAW allows * and ?.
GETNAW: LDI     A,#1
        BCH     GETNA1
GETNAM: LDI     A,#0
GETNA1: STA     (VWLD)
        SJP     GETTXT
        PSH     Y
        YP      VNAME
        SJP     PARSE
        POP     Y
        BCS     1$
        RTN
1$:     SJP     ERRNUM
        .db     0xE0

; Text expression: X = address, UL = length
GETTXT: EXPR    2$
        LDI     UH,#17
        LDA     (0x7A04)
        CPI     A,#0xC1
        BCR     2$
        .db     0xDC
        RTN
2$:     .db     0xE0

; LINE = free space
FRELIN: SJP     CLRLIN
        SJP     FREEKB
        BZS     1$
        SJP     TOBCD
        YP      LINE
        SJP     PUTNUM
        XP      TKBFRE
        LDI     UL,#7
2$:     TIN
        LOP     .+2-2$
        RTN
1$:     XP      TEND
        YP      LINE
        LDI     UL,#10
3$:     TIN
        LOP     .+2-3$
        RTN
TKBFRE: .ascii  " KB FREE"
TEND:   .ascii  "END OF LIST"
