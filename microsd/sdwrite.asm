; SPDX-License-Identifier: GPL-3.0-or-later
; Copyright (C) 2026 Lionel Tchernatinsky
; =============================================================
; FAT32 writing for the LH5801. Needs sdfat.asm and two 512-byte buffers:
; BUF for the data of the file, FBUF for a sector of the FAT or the folder.
;
; Entry points (SJP), as in sdfat.asm:
;   FNEW    X = 11-character name: create a file and open it for writing
;   FWRITE  write the byte in A
;   FWCLOS  end the file: only now it appears in the folder
;   FWABRT  give up the new file after an error of FWRITE or FWCLOS
;   FDEL    X = 11-character name, ? matches any character: delete the
;           files that match, except read-only ones; VDEL = how many
;   FRENAM  rename the file VNAME to VNAM2
;   FLABEL  X = folder entry of the volume label, EEOF if there is none
;
; Every sector is read back and compared after it is written. The order of
; the writes keeps the volume sound if the power fails: at worst clusters
; stay reserved for a file that does not exist.
; =============================================================

ECMDW   = 0x08          ; write command refused
EWRITE  = 0x09          ; the card did not write, or the data read back differs
EEXIST  = 0x16          ; the name is in use
EFULL   = 0x17          ; no free cluster
EROFS   = 0x18          ; the FATs are not copies of each other

VNEW    = VARS+146      ; 4  cluster
VVAL    = VARS+150      ; 4  value of a FAT entry
VCNT    = VARS+154      ; 4
FBLBA   = VARS+158      ; 4  sector in FBUF
VSAV    = VARS+162      ; 4
VWCL    = VARS+166      ; 4  first cluster of the file
VHINT0  = VARS+170      ; 4  VHINT and VFREE before the file
VFREE0  = VARS+174      ; 4
VWPOS   = VARS+178      ; 2  bytes in BUF
VBP     = VARS+180      ; 1  page of the buffer to write
VDEL    = VARS+181      ; 1
VBYT    = VARS+182      ; 1
VOPOS   = VARS+183      ; 2
VNAM2   = VARS+185      ; 11
; free from VARS+196

; =============================================================
; Entry points
; =============================================================

FNEW:   SJP     CPNAME
        SJP     ENTER
        SJP     DIRINI
        LDI     A,#0x08                 ; a folder may have the name, too
        STA     (VSKIP)
1$:     SJP     NXTENT
        BCS     2$
        SJP     MATCH
        BZR     1$
        LDI     A,#EEXIST
        JMP     THROW
2$:     LDA     (VXFLG)
        ANI     A,#0x80
        BZS     3$
        LDI     A,#EROFS
        JMP     THROW
3$:     XP      VHINT0+3
        YP      VHINT+3
        SJP     MOV32
        XP      VFREE0+3
        YP      VFREE+3
        SJP     MOV32
        LDA     (VSLF)
        BZR     5$
        SJP     ALLOC                   ; the folder is full: one cluster more
        SJP     CLRBUF
        LDI     A,#0
        STA     (VSECN)
4$:     SJP     SECLBA
        LDI     A,#>(BUF)
        SJP     SDWRIT
        LDA     (VSECN)
        BZR     6$
        STA     (VPOS)
        STA     (VPOS+1)
        SJP     NOTEFR
6$:     ADI     (VSECN),#1
        LDA     (VSECN)
        CPA     (VSPC)
        BZR     4$
5$:     XP      VWCL+3
        SJP     ZERO32
        XP      VCLUS+3
        SJP     ZERO32
        XP      VSIZE+3
        SJP     ZERO32
        STA     (VWPOS)                 ; A = 0
        STA     (VWPOS+1)
        LDA     (VSPC)
        STA     (VSECN)
        LDI     A,#3
        STA     (VFST)
        REC
        RTN

CPNAME: YP      VNAME
CPNAMY: LDI     UL,#10
1$:     TIN
        LOP     .+2-1$
        RTN

FWRITE: STA     (VBYT)
        LDA     (VFST)
        CPI     A,#3
        BZR     NOTOPN
        SJP     ENTER
        LDA     (VWPOS+1)
        STA     XL
        LDA     (VWPOS)
        ORI     A,#>(BUF)
        STA     XH
        LDA     (VBYT)
        STA     (X)
        ADI     (VSIZE+3),#1
        BCR     2$
        ADI     (VSIZE+2),#1
        BCR     2$
        ADI     (VSIZE+1),#1
        BCR     2$
        ADI     (VSIZE),#1
2$:     ADI     (VWPOS+1),#1
        BCR     3$
        ADI     (VWPOS),#1
        LDA     (VWPOS)
        CPI     A,#2
        BZR     3$
        SJP     FLUSHD
3$:     REC
        RTN

NOTOPN: LDI     A,#ENOTOP
        SEC
        RTN

FWCLOS: LDA     (VFST)
        CPI     A,#3
        BZR     NOTOPN
        SJP     ENTER
        LDA     (VWPOS)
        ORA     (VWPOS+1)
        BZS     2$
1$:     LDA     (VWPOS+1)               ; zeros up to the end of the sector
        STA     XL
        LDA     (VWPOS)
        ORI     A,#>(BUF)
        STA     XH
        LDI     A,#0
        STA     (X)
        ADI     (VWPOS+1),#1
        BCR     1$
        ADI     (VWPOS),#1
        LDA     (VWPOS)
        CPI     A,#2
        BZR     1$
        SJP     FLUSHD
2$:     SJP     SYNCF
        XP      VLBA+3
        YP      VSLBA+3
        SJP     MOV32
        LDA     (VSOFF)
        STA     (VPOS)
        LDA     (VSOFF+1)
        STA     (VPOS+1)
        SJP     DIRLD
        SJP     PUTNAM
        LDI     A,#0x20                 ; attribute: archive
        SIN     Y
        LDI     UL,#7
        LDI     A,#0
3$:     SIN     Y
        LOP     .+2-3$
        LDA     (VWCL+1)
        SIN     Y
        LDA     (VWCL)
        SIN     Y
        LDI     A,#0                    ; time 0:00, date 1 January 1980
        SIN     Y
        SIN     Y
        LDI     A,#0x21
        SIN     Y
        LDI     A,#0
        SIN     Y
        LDA     (VWCL+3)
        SIN     Y
        LDA     (VWCL+2)
        SIN     Y
        XP      VSIZE+3
        LDI     UL,#3
4$:     LDE     X
        SIN     Y
        LOP     .+2-4$
        LDI     A,#0
        STA     (VFST)
        LDI     A,#>(FBUF)
        SJP     SDWRIT
        SJP     FSUPD
        REC
        RTN

FWABRT: SJP     ENTER
        LDI     A,#0
        STA     (VFST)
        SJP     FREECH
        SJP     SYNCF
        XP      VHINT+3
        YP      VHINT0+3
        SJP     MOV32
        XP      VFREE+3
        YP      VFREE0+3
        SJP     MOV32
        REC
        RTN

FDEL:   SJP     CPNAME
        LDI     A,#0
        STA     (VDEL)
        SJP     ENTER
1$:     SJP     DIRINI
2$:     SJP     NXTENT
        BCS     3$
        SJP     MATCH
        BZR     2$
        LDA     (VENT+11)
        ANI     A,#0x01
        BZR     2$
        LDA     (VENT+21)
        STA     (VWCL)
        LDA     (VENT+20)
        STA     (VWCL+1)
        LDA     (VENT+27)
        STA     (VWCL+2)
        LDA     (VENT+26)
        STA     (VWCL+3)
        SJP     DIRLD
        LDI     A,#0xE5
        STA     (X)
        SJP     KILLFN
        LDI     A,#>(FBUF)
        SJP     SDWRIT
        SJP     FREECH
        ADI     (VDEL),#1
        BCH     1$
3$:     LDA     (VDEL)
        BZS     4$
        SJP     SYNCF
        SJP     FSUPD
4$:     REC
        RTN

FRENAM: SJP     ENTER
        SJP     DIRINI
        LDI     A,#0
        STA     (VFLAG)
        LDI     A,#0x08
        STA     (VSKIP)
1$:     SJP     NXTENT
        BCS     3$
        YP      VNAM2
        SJP     MATCHY
        BZR     2$
        LDI     A,#EEXIST
        JMP     THROW
2$:     SJP     MATCH
        BZR     1$
        LDA     (VENT+11)
        ANI     A,#0x11                 ; a folder or read-only
        BZR     1$
        XP      VWCL+3
        YP      VLBA+3
        SJP     MOV32
        LDA     (VPOS)
        STA     (VOPOS)
        LDA     (VPOS+1)
        STA     (VOPOS+1)
        LDI     A,#1
        STA     (VFLAG)
        BCH     1$
3$:     LDA     (VFLAG)
        BZR     4$
        LDI     A,#ENOFIL
        JMP     THROW
4$:     XP      VLBA+3
        YP      VWCL+3
        SJP     MOV32
        LDA     (VOPOS)
        STA     (VPOS)
        LDA     (VOPOS+1)
        STA     (VPOS+1)
        XP      VNAM2
        SJP     CPNAME
        SJP     DIRLD
        PSH     X
        SJP     KILLFN
        POP     X
        SJP     PUTNAM
        LDI     A,#>(FBUF)
        SJP     SDWRIT
        REC
        RTN

FLABEL: SJP     ENTER
        SJP     DIRINI
        LDI     A,#0
        STA     (VSKIP)
1$:     SJP     NXTENT
        BCR     2$
        LDI     A,#EEOF
        RTN
2$:     LDA     (VENT+11)
        ANI     A,#0x3F
        CPI     A,#0x08
        BZR     1$
        SJP     SDEND
        XP      VENT
        REC
        RTN

; =============================================================
; Folder
; =============================================================

; FBUF = sector VLBA, X = the entry at VPOS
DIRLD:  SJP     LOADF
        LDA     (VPOS+1)
        STA     XL
        LDA     (VPOS)
        ORI     A,#>(FBUF)
        STA     XH
        RTN

; Copy VNAME to (X); Y = the address after it
PUTNAM: STX     Y
        XP      VNAME
        JMP     CPNAMY

; Delete the long name before the entry X, as far as it is in this sector
KILLFN: LDA     XL
        BZR     1$
        LDA     XH
        CPI     A,#>(FBUF)
        BZS     2$
1$:     SEC
        LDA     XL
        SBI     A,#32
        STA     XL
        LDA     XH
        SBI     A,#0
        STA     XH
        STX     Y
        LDI     A,#11
        ADR     Y
        LDA     (Y)
        CPI     A,#0x0F
        BZR     2$
        LDI     A,#0xE5
        STA     (X)
        BCH     KILLFN
2$:     RTN

; =============================================================
; FAT
; =============================================================

; Take a free cluster and link it after VPRV, unless that is 0.
; VCLUS = the new cluster.
ALLOC:  LDA     (VFREE)                 ; known to be full: no search
        ORA     (VFREE+1)
        ORA     (VFREE+2)
        ORA     (VFREE+3)
        BZS     FULL
        XP      VCNT+3
        YP      VMAXCL+3
        SJP     MOV32
        XP      VNEW+3
        YP      VHINT+3
        SJP     MOV32
1$:     YP      VNEW+3
        SJP     INRNG
        BCS     2$
        XP      VNEW+3
        SJP     ZERO32
        LDI     A,#2
        STA     (VNEW+3)
2$:     YP      VNEW+3
        SJP     FATPTR
        LIN     X
        BZR     3$
        LIN     X
        BZR     3$
        LIN     X
        BZR     3$
        LDA     (X)
        ANI     A,#0x0F
        BZS     ALLOC4
3$:     XP      VNEW+3
        SJP     INC32
        XP      VCNT+3
        SJP     DEC32
        LDA     (VCNT)
        ORA     (VCNT+1)
        ORA     (VCNT+2)
        ORA     (VCNT+3)
        BZR     1$
FULL:   LDI     A,#EFULL
        JMP     THROW
ALLOC4: DEC     X
        DEC     X
        DEC     X
        LDI     A,#0xFF                 ; end of the chain
        SIN     X
        SIN     X
        SIN     X
        LDA     (X)
        ORI     A,#0x0F
        STA     (X)
        LDI     A,#1
        STA     (FBD)
        LDA     (VPRV)
        ORA     (VPRV+1)
        ORA     (VPRV+2)
        ORA     (VPRV+3)
        BZS     5$
        YP      VPRV+3
        SJP     FATPTR
        YP      VNEW+3
        LDE     Y
        SIN     X
        LDE     Y
        SIN     X
        LDE     Y
        SIN     X
        LDA     (X)
        ANI     A,#0xF0
        ORA     (Y)
        STA     (X)
        LDI     A,#1
        STA     (FBD)
5$:     XP      VCLUS+3
        YP      VNEW+3
        SJP     MOV32
        XP      VHINT+3
        YP      VNEW+3
        SJP     MOV32
        XP      VHINT+3
        SJP     INC32
        LDA     (VFREE)
        CPI     A,#0xFF
        BZS     6$
        XP      VFREE+3
        SJP     DEC32
6$:     RTN

; Free the chain that starts at VWCL
FREECH: XP      VVAL+3
        YP      VWCL+3
        SJP     MOV32
1$:     YP      VVAL+3
        SJP     INRNG
        BCR     3$
        YP      VVAL+3
        SJP     FATPTR
        PSH     X
        YP      VVAL+3
        LDI     UL,#3
2$:     LIN     X
        SDE     Y
        LOP     .+2-2$
        ANI     (VVAL),#0x0F
        POP     X
        LDI     A,#0
        SIN     X
        SIN     X
        SIN     X
        LDA     (X)
        ANI     A,#0xF0
        STA     (X)
        LDI     A,#1
        STA     (FBD)
        LDA     (VFREE)
        CPI     A,#0xFF
        BZS     1$
        XP      VFREE+3
        SJP     INC32
        BCH     1$
3$:     RTN

; X = the entry of the cluster that Y points to (low byte), in FBUF
FATPTR: SJP     FATLBA
        SJP     LOADF
        LDA     (VTMP+3)
        SHL
        STA     XL
        LDI     A,#0
        ROL
        ORI     A,#>(FBUF)
        STA     XH
        RTN

; FBUF = sector VLBA
LOADF:  LDA     (FBV)
        BZS     2$
        XP      VLBA
        YP      FBLBA
        LDI     UL,#3
1$:     LIN     X
        CPA     (Y)
        BZR     2$
        INC     Y
        LOP     .+2-1$
        RTN
2$:     SJP     SYNCF
        LDI     A,#0
        STA     (FBV)
        SJP     SDREAD
        XP      FBUF
        LDI     UL,#0xFF
3$:     SJP     SDGET
        SIN     X
        LOP     .+2-3$
4$:     SJP     SDGET
        SIN     X
        LOP     .+2-4$
        XP      FBLBA+3
        YP      VLBA+3
        SJP     MOV32
        LDI     A,#1
        STA     (FBV)
        RTN

; Write FBUF to the FATs if it is a changed FAT sector. Keeps VLBA.
SYNCF:  LDA     (FBD)
        BZS     2$
        LDI     A,#0
        STA     (FBD)
        XP      VSAV+3
        YP      VLBA+3
        SJP     MOV32
        XP      VLBA+3
        YP      FBLBA+3
        SJP     MOV32
        LDI     A,#>(FBUF)
        SJP     SDWRIT
        LDA     (VNFAT)
        CPI     A,#2
        BZR     1$
        XP      VLBA+3
        YP      VFATSZ+3
        SJP     ADD32
        LDI     A,#>(FBUF)
        SJP     SDWRIT
1$:     XP      VLBA+3
        YP      VSAV+3
        SJP     MOV32
2$:     RTN

; Free cluster count and next free cluster to the FSInfo sector
FSUPD:  LDA     (VFSI)
        ORA     (VFSI+1)
        ORA     (VFSI+2)
        ORA     (VFSI+3)
        BZS     1$
        XP      VLBA+3
        YP      VFSI+3
        SJP     MOV32
        SJP     LOADF
        XP      FBUF+488
        YP      VFREE+3
        SJP     PUT32
        YP      VHINT+3
        SJP     PUT32
        LDI     A,#>(FBUF)
        SJP     SDWRIT
1$:     RTN

; 32-bit value whose low byte is at (Y) to (X), low byte first
PUT32:  LDI     UL,#3
1$:     LDE     Y
        SIN     X
        LOP     .+2-1$
        RTN

; (X) = (X) + 1 and (X) = (X) - 1, 32-bit, X points to the low byte
INC32:  LDI     A,#1
        JMP     ADDA32
DEC32:  YP      ONE32+3
        JMP     SUB32
ONE32:  .db     0,0,0,1

; =============================================================
; Sectors
; =============================================================

; Write BUF as the next sector of the file
FLUSHD: LDA     (VSECN)
        CPA     (VSPC)
        BZR     2$
        XP      VPRV+3
        YP      VCLUS+3
        SJP     MOV32
        SJP     ALLOC
        LDA     (VWCL)
        ORA     (VWCL+1)
        ORA     (VWCL+2)
        ORA     (VWCL+3)
        BZR     1$
        XP      VWCL+3
        YP      VCLUS+3
        SJP     MOV32
1$:     LDI     A,#0
        STA     (VSECN)
2$:     SJP     SECLBA
        LDI     A,#>(BUF)
        SJP     SDWRIT
        ADI     (VSECN),#1
        LDI     A,#0
        STA     (VWPOS)
        STA     (VWPOS+1)
        RTN

CLRBUF: XP      BUF
        LDI     UL,#0xFF
        LDI     A,#0
1$:     SIN     X
        LOP     .+2-1$
2$:     SIN     X
        LOP     .+2-2$
        RTN

; Write the buffer in page A to sector VLBA, then read it back and compare
SDWRIT: STA     (VBP)
        SJP     SDEND
        SJP     SETARG
        LDI     A,#0x40+24
        SJP     CMD
        CPI     A,#0
        BZS     1$
        LDI     A,#ECMDW
        JMP     THROW
1$:     SJP     RECV
        LDI     A,#0xFE
        SJP     XFER
        SJP     BUFX
2$:     LIN     X
        SJP     XFER
        LOP     .+2-2$
3$:     LIN     X
        SJP     XFER
        LOP     .+2-3$
        SJP     RECV                    ; CRC: the card does not check it
        SJP     RECV
        LDI     UL,#9                   ; answer: accepted?
4$:     SJP     RECV
        CPI     A,#0xFF
        BZR     5$
        LOP     .+2-4$
5$:     ANI     A,#0x1F
        CPI     A,#0x05
        BZR     10$
        LDI     A,#0
        STA     (VTMO)
        STA     (VTMO+1)
6$:     SJP     RECV                    ; busy
        CPI     A,#0xFF
        BZS     7$
        ADI     (VTMO+1),#1
        BCR     6$
        ADI     (VTMO),#1
        BCR     6$
        BCH     10$
7$:     SJP     SDREAD
        SJP     BUFX
8$:     SJP     SDGET
        CPA     (X)
        BZR     10$
        INC     X
        LOP     .+2-8$
9$:     SJP     SDGET
        CPA     (X)
        BZR     10$
        INC     X
        LOP     .+2-9$
        RTN
10$:    LDI     A,#EWRITE
        JMP     THROW

BUFX:   LDA     (VBP)
        STA     XH
        LDI     XL,#0
        LDI     UL,#0xFF
        RTN
