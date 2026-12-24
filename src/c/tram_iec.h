/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* Two VC 1541 drives on the serial bus of the TRAMsoft module, on D64 files.
   The drives run the microprogram of the RTL drive (pc1500/devices/vc1541/ucode/dos.uc).
   Requirements: TRAMsoft/TRAMsoft-Parallel-Floppy-Interface/VC1541-SPECIFICATION.md. */

#ifndef TRAM_IEC_H
#define TRAM_IEC_H

/* Bits of the host pulls and of the line levels. */
#define IEC_ATN  1u
#define IEC_CLK  2u
#define IEC_DATA 4u

/* Opens the D64 files of device 8 and 9. NULL: no disk in that drive. Returns 0, or -1
   with a message on stderr. */
int tram_iec_open(const char *d64_8, const char *d64_9);
void tram_iec_close(void);
/* The RESET line of the bus. */
void tram_iec_reset(void);
/* One microsecond. host: the lines that the controller pulls low. Returns the levels of
   the lines, a 1 is a released line. */
unsigned tram_iec_us(unsigned host);
/* The number of times that the controller broke a time limit of the bus (VC-8). */
unsigned long tram_iec_violations(void);

#endif
