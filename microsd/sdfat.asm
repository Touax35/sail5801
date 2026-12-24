; SPDX-License-Identifier: GPL-3.0-or-later
; Copyright (C) 2026 Lionel Tchernatinsky
; =============================================================
; microSD and FAT32 routines for the LH5801: card, volume and reading.
; Needs sdcard.asm. Writing is in sdwrite.asm.
;
; Hardware: sd_spi_port.vhd behind an LH5810. PB = byte to send, PA = byte
; received, PC0 = card selected, PC1 = high speed, PC2 = start (every change),
; IRQ = ready, PC3 = clear the CRC, CL1 = CRC good.
;
; Root folder only, 8.3 names, one open file. Reading takes each sector as a
; stream and needs only the variables at VARS.
;
; Entry points (SJP). C = 0: done. C = 1: error code in A. A, X, Y and U are
; not preserved.
;   FINIT   clear the state; call once after power-on
;   FMOUNT  start the card and find the FAT32 volume
;   FOPEN   X = 11-character name, upper case, padded with spaces, no dot;
;           then VSIZE holds the size (4 bytes, high byte first)
;   FREAD   next byte of the file in A
;   FCLOSE  close the file
;   FLIST   start a listing of the root folder; closes the file
;   FNEXT   next file: X = its folder entry (name first), size in VSIZE
;
; The CRC of every sector is checked when its last byte is read. After an error
; FREAD closes the file: bytes already given from that sector may be wrong.
; =============================================================

; Error codes
ENOCRD  = 0x01          ; no card
EBADCD  = 0x02          ; card cannot be used
EINITO  = 0x03          ; card start-up timeout
ECMD    = 0x04          ; read command refused
ETOKTO  = 0x05          ; no data from the card
ETOKEN  = 0x06          ; card reported a read error
ECRC    = 0x07          ; data CRC wrong
ENOVOL  = 0x10          ; no FAT32 volume
ENOMNT  = 0x11          ; not mounted
ENOFIL  = 0x12          ; file not found
ENOTOP  = 0x13          ; no open file, or no listing
EEOF    = 0x14          ; end of file or listing
ECHAIN  = 0x15          ; damaged cluster chain

; LH5810 registers (ME1)
IOPC    = IO+0x08
IOMSK   = IO+0x0A
IODDA   = IO+0x0C
IODDB   = IO+0x0D
IOPA    = IO+0x0E
IOPB    = IO+0x0F

; Variables. 32-bit values have the high byte first.
VARG    = VARS+0        ; 4  command argument
VLBA    = VARS+4        ; 4  sector number
VPART   = VARS+8        ; 4  first sector of the volume
VFAT    = VARS+12       ; 4  first sector of the FAT
VDATA   = VARS+16       ; 4  sector where cluster 0 would be
VROOT   = VARS+20       ; 4  first cluster of the root folder
VMAXCL  = VARS+24       ; 4  last cluster of the volume
VCLUS   = VARS+28       ; 4  current cluster
VSIZE   = VARS+32       ; 4  file size
VLEFT   = VARS+36       ; 4  bytes left in the file, negated
VTMP    = VARS+40       ; 4
VREM    = VARS+44       ; 2  bytes left in the sector, negated; 0 = none open
VTMO    = VARS+46       ; 2  timeout counter
VDCNT   = VARS+48       ; 2  folder sectors left, negated
VSP     = VARS+50       ; 2  S to restore on an error
VSPC    = VARS+52       ; 1  sectors per cluster
VSECN   = VARS+53       ; 1  next sector in the cluster
VCMD    = VARS+54       ; 1
VHC     = VARS+55       ; 1  40 = card addressed in sectors, 00 = in bytes
VV2     = VARS+56       ; 1  40 = version 2 card, 00 = version 1
VMNT    = VARS+57       ; 1  1 = mounted
VFST    = VARS+58       ; 1  0 = no file, 1 = open, 2 = at the end
VLST    = VARS+59       ; 1  1 = listing started
VERR    = VARS+60       ; 1
VFLAG   = VARS+61       ; 1
VOFF    = VARS+62       ; 1
VNAME   = VARS+64       ; 11
VENT    = VARS+80       ; 32 folder entry
VPRV    = VARS+112      ; 4  cluster before VCLUS
VFATSZ  = VARS+116      ; 4  sectors in one FAT
VHINT   = VARS+120      ; 4  where the search for a free cluster starts
VFREE   = VARS+124      ; 4  free clusters, FFFFFFFF = not known
VFSI    = VARS+128      ; 4  FSInfo sector, 0 = none
VSLBA   = VARS+132      ; 4  sector of the first free folder entry
VPOS    = VARS+136      ; 2  place of the entry in VENT in its sector (VLBA)
VSOFF   = VARS+138      ; 2  place of the first free folder entry
VNFAT   = VARS+140      ; 1  number of FATs
VXFLG   = VARS+141      ; 1  bit 7 = the FATs are not copies of each other
VSLF    = VARS+142      ; 1  1 = VSLBA and VSOFF are set
VSKIP   = VARS+143      ; 1  attributes of the entries that NXTENT skips
FBV     = VARS+144      ; 1  1 = FBUF holds sector FBLBA
FBD     = VARS+145      ; 1  1 = FBUF is a changed FAT sector, not yet written

        .macro  XP      where           ; X = address
        LDI     XH,#>(where)
        LDI     XL,#<(where)
        .endm
        .macro  YP      where           ; Y = address
        LDI     YH,#>(where)
        LDI     YL,#<(where)
        .endm

; =============================================================
; Entry points
; =============================================================

FINIT:  LDI     A,#0
        STA     (VMNT)
        STA     (VFST)
        STA     (VLST)
        STA     (VREM)
        STA     (VREM+1)
        STA     (FBV)
        STA     (FBD)
        REC
        RTN

FMOUNT: SJP     ENTER
        SJP     FINIT
        SJP     SDINIT
        XP      VPART+3
        SJP     ZERO32
        XP      VLBA+3
        SJP     ZERO32
        SJP     SDREAD
        ; Sector 0: a boot sector starts with a jump and has "FAT32" at 82
        LDI     A,#0
        STA     (VFLAG)
        SJP     SDGET
        CPI     A,#0xEB
        BZS     1$
        CPI     A,#0xE9
        BZR     2$
1$:     LDI     A,#1
        STA     (VFLAG)
2$:     LDI     A,#81
        SJP     SDSKIP
        YP      TFAT32
        LDI     UL,#4
3$:     SJP     SDGET
        CPA     (Y)
        BZS     4$
        LDI     A,#0
        STA     (VFLAG)
4$:     INC     Y
        LOP     .+2-3$
        ; Otherwise it is a partition table: take the first 0B or 0C entry
        LDI     A,#255
        SJP     SDSKIP
        LDI     A,#104
        SJP     SDSKIP
        LDI     UH,#4
5$:     LDI     A,#4
        SJP     SDSKIP
        SJP     SDGET
        CPI     A,#0x0B
        BZS     6$
        CPI     A,#0x0C
        BZS     6$
7$:     LDI     A,#11
        SJP     SDSKIP
        BCH     8$
6$:     LDA     (VFLAG)
        BZR     7$                      ; boot sector, or one already found
        LDI     A,#3
        SJP     SDSKIP
        XP      VPART+3
        SJP     GET32
        LDI     A,#2
        STA     (VFLAG)
        LDI     A,#4
        SJP     SDSKIP
8$:     DEC     UH
        BZR     5$
        SJP     GETSIG
        LDA     (VFLAG)
        BZS     NOVOL
        ; Boot sector of the volume
        XP      VLBA+3
        YP      VPART+3
        SJP     MOV32
        SJP     SDREAD
        LDI     A,#11
        SJP     SDSKIP
        SJP     GETZ                    ; bytes per sector: 512
        SJP     SDGET
        CPI     A,#2
        BZR     NOVOL
        SJP     SDGET                   ; sectors per cluster: a power of 2
        STA     (VSPC)
        CPI     A,#0
        BZS     NOVOL
        DEC     A
        AND     (VSPC)
        BZR     NOVOL
        XP      VFAT+3                  ; reserved sectors
        SJP     ZERO32
        SJP     SDGET
        STA     (VFAT+3)
        SJP     SDGET
        STA     (VFAT+2)
        ORA     (VFAT+3)
        BZS     NOVOL
        SJP     SDGET                   ; number of FATs: 1 or 2
        STA     (VFLAG)
        STA     (VNFAT)
        CPI     A,#1
        BZS     FMNT2
        CPI     A,#2
        BZS     FMNT2
NOVOL:  LDI     A,#ENOVOL
        JMP     THROW
FMNT2:  SJP     GETZ                    ; root entries: 0 on FAT32 only
        SJP     GETZ
        LDI     A,#3
        SJP     SDSKIP
        SJP     GETZ                    ; 16-bit FAT size: 0 on FAT32 only
        SJP     GETZ
        LDI     A,#8
        SJP     SDSKIP
        XP      VMAXCL+3                ; sectors in the volume
        SJP     GET32
        XP      VFATSZ+3
        SJP     GET32
        SJP     SDGET
        STA     (VXFLG)
        LDI     A,#3
        SJP     SDSKIP
        XP      VROOT+3
        SJP     GET32
        XP      VFSI+3
        SJP     ZERO32
        SJP     SDGET
        STA     (VFSI+3)
        SJP     SDGET
        STA     (VFSI+2)
        LDI     A,#255
        SJP     SDSKIP
        LDI     A,#205
        SJP     SDSKIP
        SJP     GETSIG
        LDA     (VFATSZ)
        ORA     (VFATSZ+1)
        ORA     (VFATSZ+2)
        ORA     (VFATSZ+3)
        BZS     NOVOL
        ; VFAT = VPART + reserved, VDATA = VFAT + FATs * size
        XP      VFAT+3
        YP      VPART+3
        SJP     ADD32
        XP      VDATA+3
        YP      VFAT+3
        SJP     MOV32
10$:    XP      VDATA+3
        YP      VFATSZ+3
        SJP     ADD32
        LDA     (VFLAG)
        DEC     A
        STA     (VFLAG)
        BZR     10$
        ; VMAXCL = (VPART + sectors - VDATA) / VSPC + 1
        XP      VMAXCL+3
        YP      VPART+3
        SJP     ADD32
        XP      VMAXCL+3
        YP      VDATA+3
        SJP     SUB32
        BCR     NOVOL
        LDA     (VSPC)
        STA     UH
11$:    LDA     UH
        SHR
        BZS     12$
        STA     UH
        XP      VMAXCL
        SJP     SHR32
        BCH     11$
12$:    LDA     (VMAXCL)
        ORA     (VMAXCL+1)
        ORA     (VMAXCL+2)
        ORA     (VMAXCL+3)
        BZR     13$
        JMP     NOVOL
13$:    LDI     A,#1
        XP      VMAXCL+3
        SJP     ADDA32
        ; VDATA = VDATA - 2 * VSPC, because clusters start at 2
        XP      VTMP+3
        SJP     ZERO32
        LDA     (VSPC)
        SHL
        STA     (VTMP+3)
        LDI     A,#0
        ROL
        STA     (VTMP+2)
        XP      VDATA+3
        YP      VTMP+3
        SJP     SUB32
        SJP     GETFSI
        LDI     A,#1
        STA     (VMNT)
        REC
        RTN

; Free cluster count and first free cluster from the FSInfo sector
GETFSI: XP      VFREE+3                 ; not known
        LDI     UL,#3
        LDI     A,#0xFF
1$:     SDE     X
        LOP     .+2-1$
        XP      VHINT+3
        SJP     ZERO32
        LDI     A,#2
        STA     (VHINT+3)
        LDA     (VFSI+2)
        ORA     (VFSI+3)
        BZR     2$
        RTN                             ; no such sector
2$:     LDA     (VFSI+2)
        AND     (VFSI+3)
        CPI     A,#0xFF
        BZR     3$
        XP      VFSI+3
        JMP     ZERO32
3$:     XP      VFSI+3
        YP      VPART+3
        SJP     ADD32
        XP      VLBA+3
        YP      VFSI+3
        SJP     MOV32
        SJP     SDREAD
        LDI     A,#255
        SJP     SDSKIP
        LDI     A,#229
        SJP     SDSKIP
        YP      TFSI                    ; its mark at 484
        LDI     UL,#3
        LDI     UH,#0
4$:     SJP     SDGET
        CPA     (Y)
        BZS     5$
        LDI     UH,#1
5$:     INC     Y
        LOP     .+2-4$
        CPI     UH,#0
        BZS     6$
        SJP     SDEND
        XP      VFSI+3
        JMP     ZERO32
6$:     XP      VFREE+3
        SJP     GET32
        XP      VHINT+3
        SJP     GET32
        SJP     SDEND
        XP      VMAXCL+3                ; a count above the maximum is not used
        YP      VFREE+3
        SJP     CMP32
        BCS     7$
        LDI     A,#0xFF
        STA     (VFREE)
7$:     RTN
TFSI:   .ascii  "rrAa"

TFAT32: .ascii  "FAT32"

FOPEN:  LDI     YH,#>(VNAME)
        LDI     YL,#<(VNAME)
        LDI     UL,#10
1$:     LIN     X
        SIN     Y
        LOP     .+2-1$
        SJP     ENTER
        SJP     DIRINI
2$:     SJP     NXTENT
        BCR     3$
        LDI     A,#ENOFIL
        JMP     THROW
3$:     SJP     MATCH
        BZR     2$
        SJP     SDEND
        LDA     (VENT+21)
        STA     (VCLUS)
        LDA     (VENT+20)
        STA     (VCLUS+1)
        LDA     (VENT+27)
        STA     (VCLUS+2)
        LDA     (VENT+26)
        STA     (VCLUS+3)
        SJP     GETSIZ
        XP      VLEFT+3
        SJP     ZERO32
        STA     (VSECN)                 ; A = 0
        XP      VLEFT+3
        YP      VSIZE+3
        SJP     SUB32                   ; no borrow only if the size is 0
        LDI     A,#1
        BCR     5$
        LDI     A,#2
5$:     STA     (VFST)
        REC
        RTN

; Z = 1 if the name in VENT matches VNAME; ? matches any character
MATCH:  YP      VNAME
MATCHY: XP      VENT
        LDI     UL,#10
1$:     LIN     Y
        CPI     A,#0x3F
        BZS     2$
        CPA     (X)
        BZR     3$
2$:     INC     X
        LOP     .+2-1$
        LDI     A,#0
3$:     RTN

FREAD:  LDA     (VFST)
        CPI     A,#1
        BZS     1$
        CPI     A,#2
        BZR     2$
        LDI     A,#EEOF
        BCH     3$
2$:     LDI     A,#ENOTOP
3$:     SEC
        RTN
1$:     SJP     ENTER
        LDA     (VREM)
        BZR     5$
        LDA     (VSECN)                 ; next sector
        CPA     (VSPC)
        BZR     4$
        SJP     NXTCL
        LDI     A,#0
        STA     (VSECN)
4$:     SJP     SECLBA                  ; reports the end of the chain
        SJP     SDREAD
        ADI     (VSECN),#1
5$:     SJP     SDGET
        ADI     (VLEFT+3),#1
        BCR     6$
        ADI     (VLEFT+2),#1
        BCR     6$
        ADI     (VLEFT+1),#1
        BCR     6$
        ADI     (VLEFT),#1
        BCR     6$
        PSH     A
        LDI     A,#2
        STA     (VFST)
        POP     A
6$:     REC
        RTN

FCLOSE: LDA     (VFST)
        BZS     1$
        SJP     ENTER
        LDI     A,#0
        STA     (VFST)
        SJP     SDEND
        REC
        RTN
1$:     LDI     A,#ENOTOP
        SEC
        RTN

FLIST:  SJP     ENTER
        SJP     DIRINI
        LDI     A,#1
        STA     (VLST)
        REC
        RTN

FNEXT:  SJP     ENTER
        LDA     (VLST)
        BZR     1$
        LDI     A,#ENOTOP
        JMP     THROW
1$:     LDI     A,#0                    ; an error ends the listing
        STA     (VLST)
2$:     SJP     NXTENT
        BCR     3$
        LDI     A,#EEOF
        JMP     THROW
3$:     LDA     (VENT+11)               ; leave out hidden and system files
        ANI     A,#0x06
        BZR     2$
        SJP     GETSIZ
        LDI     A,#1
        STA     (VLST)
        XP      VENT
        REC
        RTN

; =============================================================
; Errors: any routine may JMP THROW with the code in A. It returns to the
; caller of the entry point that called ENTER, and closes the file.
; =============================================================

ENTER:  LDX     S
        INC     X
        INC     X
        LDA     XH
        STA     (VSP)
        LDA     XL
        STA     (VSP+1)
        RTN

THROW:  STA     (VERR)
        LDI     A,#0
        STA     (VFST)
        STA     (VREM)
        STA     (VREM+1)
        STA     (FBV)                   ; drops a change that is not written
        STA     (FBD)
        LDA     (VERR)
        CPI     A,#ETOKEN               ; lost the card: mount it again
        BCS     1$
        LDI     A,#0
        STA     (VMNT)
1$:     SJP     DESEL
        LDA     (VSP)
        STA     XH
        LDA     (VSP+1)
        STA     XL
        STX     S
        LDA     (VERR)
        SEC
        RTN

; =============================================================
; FAT32
; =============================================================

; Start at the first entry of the root folder. Closes the file.
DIRINI: LDI     A,#0
        STA     (VFST)
        STA     (VLST)
        STA     (VSECN)
        STA     (VSLF)
        LDI     A,#0x18                 ; folders, volume label, long names
        STA     (VSKIP)
        LDA     (VMNT)
        BZR     1$
        LDI     A,#ENOMNT
        JMP     THROW
1$:     SJP     SDEND
        LDI     A,#>(DIRMAX)
        STA     (VDCNT)
        LDI     A,#<(DIRMAX)
        STA     (VDCNT+1)
        XP      VCLUS+3
        YP      VROOT+3
        JMP     MOV32

; Next file entry in VENT, C = 1 at the end of the folder. Skips deleted
; entries and those with an attribute of VSKIP. The entry is at VPOS in
; sector VLBA. Notes the first free entry.
NXTENT: LDA     (VREM)
        BZR     4$
        LDA     (VSECN)
        CPA     (VSPC)
        BZR     2$
        SJP     NXTCL
        LDA     (VCLUS)                 ; end mark: 0FFFFFF8 and up
        CPI     A,#0x0F
        BZR     1$
        LDA     (VCLUS+1)
        AND     (VCLUS+2)
        CPI     A,#0xFF
        BZR     1$
        LDA     (VCLUS+3)
        CPI     A,#0xF8
        BCS     9$
1$:     LDI     A,#0
        STA     (VSECN)
2$:     ADI     (VDCNT+1),#1
        BCR     3$
        ADI     (VDCNT),#1
        BCR     3$
        BCH     BADCH                   ; too long: a loop in the chain
3$:     SJP     SECLBA
        SJP     SDREAD
        ADI     (VSECN),#1
4$:     XP      VENT
        LDI     UL,#31
5$:     SJP     SDGET
        SIN     X
        LOP     .+2-5$
        REC                             ; place = VREM + 512 - 32, modulo 512
        LDA     (VREM+1)
        ADI     A,#0xE0
        STA     (VPOS+1)
        LDA     (VREM)
        ADI     A,#0x01
        ANI     A,#0x01
        STA     (VPOS)
        LDA     (VENT)
        BZS     8$
        CPI     A,#0xE5
        BZR     7$
        SJP     NOTEFR
6$:     JMP     NXTENT
7$:     LDA     (VENT+11)
        AND     (VSKIP)
        BZR     6$
        REC
        RTN
8$:     SJP     NOTEFR
9$:     SJP     SDEND
        SEC
        RTN

NOTEFR: LDA     (VSLF)
        BZR     1$
        LDI     A,#1
        STA     (VSLF)
        LDA     (VPOS)
        STA     (VSOFF)
        LDA     (VPOS+1)
        STA     (VSOFF+1)
        XP      VSLBA+3
        YP      VLBA+3
        SJP     MOV32
1$:     RTN

; VSIZE = size in VENT
GETSIZ: XP      VENT+28
        YP      VSIZE+3
        LDI     UL,#3
1$:     LIN     X
        SDE     Y
        LOP     .+2-1$
        RTN

; C = 1 if 2 <= (Y) <= VMAXCL, a 32-bit value; Y points to its low byte
INRNG:  LDA     (Y)
        CPI     A,#2
        BCS     1$
        PSH     Y
        DEC     Y
        LDE     Y
        ORA     (Y)
        DEC     Y
        ORA     (Y)
        POP     Y
        BZR     1$
        REC
        RTN
1$:     XP      VMAXCL+3
        ; falls through

; C = 1 if (X) >= (Y), 32-bit values; X and Y point to the low bytes
CMP32:  SEC
        LDI     UL,#3
1$:     LDE     X
        SBC     (Y)
        DEC     Y
        LOP     .+2-1$
        RTN

; Error unless VCLUS is a cluster of the volume
CHKCL:  YP      VCLUS+3
        SJP     INRNG
        BCR     BADCH
        RTN
BADCH:  LDI     A,#ECHAIN
        JMP     THROW

; VLBA = FAT sector of the cluster that Y points to (low byte), and half of
; the place of its entry in VTMP+3
FATLBA: XP      VTMP+3                  ; VTMP = 2 * cluster: the high three
        SJP     MOV32                   ; bytes are the FAT sector, the low
        XP      VTMP+3                  ; byte half of the place in it
        SJP     SHL32
        LDI     A,#0
        STA     (VLBA)
        LDA     (VTMP)
        STA     (VLBA+1)
        LDA     (VTMP+1)
        STA     (VLBA+2)
        LDA     (VTMP+2)
        STA     (VLBA+3)
        XP      VLBA+3
        YP      VFAT+3
        JMP     ADD32

; VCLUS = the cluster after VCLUS, VPRV = the old VCLUS
NXTCL:  SJP     CHKCL
        XP      VPRV+3
        YP      VCLUS+3
        SJP     MOV32
        YP      VCLUS+3
        SJP     FATLBA
        SJP     SDREAD
        LDA     (VTMP+3)
        SJP     SDSKIP
        LDA     (VTMP+3)
        SJP     SDSKIP
        XP      VCLUS+3
        SJP     GET32
        ANI     (VCLUS),#0x0F
        JMP     SDEND

; VLBA = sector VSECN of cluster VCLUS
SECLBA: SJP     CHKCL
        XP      VLBA+3
        YP      VCLUS+3
        SJP     MOV32
        LDA     (VSPC)
        STA     UH
1$:     LDA     UH
        SHR
        BZS     2$
        STA     UH
        XP      VLBA+3
        SJP     SHL32
        BCH     1$
2$:     XP      VLBA+3
        YP      VDATA+3
        SJP     ADD32
        XP      VLBA+3
        LDA     (VSECN)
        ; falls through

; =============================================================
; 32-bit arithmetic. X and Y point to the low (last) bytes. Uses A and UL.
; =============================================================

; (X) = (X) + A
ADDA32: REC
        LDI     UL,#3
1$:     ADC     (X)
        SDE     X
        LDI     A,#0
        LOP     .+2-1$
        RTN

; (X) = (X) + (Y)
ADD32:  REC
        LDI     UL,#3
1$:     LDA     (X)
        ADC     (Y)
        SDE     X
        DEC     Y
        LOP     .+2-1$
        RTN

; (X) = (X) - (Y); C = 0 if it is negative
SUB32:  SEC
        LDI     UL,#3
1$:     LDA     (X)
        SBC     (Y)
        SDE     X
        DEC     Y
        LOP     .+2-1$
        RTN

; (X) = (Y)
MOV32:  LDI     UL,#3
1$:     LDE     Y
        SDE     X
        LOP     .+2-1$
        RTN

; (X) = 0, A = 0
ZERO32: LDI     UL,#3
        LDI     A,#0
1$:     SDE     X
        LOP     .+2-1$
        RTN

; (X) = 2 * (X)
SHL32:  REC
        LDI     UL,#3
1$:     LDA     (X)
        ROL
        SDE     X
        LOP     .+2-1$
        RTN

; (X) = (X) / 2; X points to the high (first) byte
SHR32:  REC
        LDI     UL,#3
1$:     LDA     (X)
        ROR
        SIN     X
        LOP     .+2-1$
        RTN

; =============================================================
; Bytes of the open sector. SDGET keeps X, Y and U.
; =============================================================

; Next byte in A. After the last one, checks the CRC and closes the sector.
SDGET:  SJP     GO
        ADI     (VREM+1),#1
        BCR     1$
        ADI     (VREM),#1
        BCR     1$
        PSH     A
        SJP     GO
        SJP     GO
        BII     #(IOMSK),#0x80
        BZS     2$
        SJP     DESEL
        POP     A
1$:     RTN
2$:     LDI     A,#ECRC
        JMP     THROW

; Skip A bytes
SDSKIP: STA     UL
        CPI     A,#0
        BZS     2$
        DEC     UL
1$:     SJP     SDGET
        LOP     .+2-1$
2$:     RTN

; Read the rest of the sector, if one is open
SDEND:  LDA     (VREM)
        BZS     1$
        SJP     SDGET
        BCH     SDEND
1$:     RTN

; Four bytes, low byte first, to the 32-bit value whose low byte X points to
GET32:  LDI     UL,#3
1$:     SJP     SDGET
        SDE     X
        LOP     .+2-1$
        RTN

; A byte that must be 0
GETZ:   SJP     SDGET
        CPI     A,#0
        BZR     1$
        RTN
1$:     JMP     NOVOL

; The mark 55 AA at the end of a boot sector
GETSIG: SJP     SDGET
        CPI     A,#0x55
        BZR     1$
        SJP     SDGET
        CPI     A,#0xAA
        BZR     1$
        RTN
1$:     JMP     NOVOL
