/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* The TRAMsoft Parallel/Floppy Interface for the standalone PC-1500 emulator.
   The Sail bus (src/sail/pc1500_bus.sail) calls tram_read_c, tram_write_c,
   tram_tick_c and tram_reset_c. This file set holds the ROM, the LH5811, the
   glue block TRAMCTL, the RAM, and the far ends of the ports.
   Requirements: TRAMsoft/TRAMsoft-Parallel-Floppy-Interface/SPECIFICATION.md. */

#ifndef TRAM_H
#define TRAM_H

#ifdef __cplusplus
extern "C" {
#endif

struct tram_options {
    const char *rom;        /* 8 KB ROM image, NULL: ../tram5801/build/tram.rom */
    const char *print_file; /* bytes that a CENTRONICS printer on port B receives, NULL: no printer */
    unsigned long busy;     /* printer busy time after a byte, in CPU cycles */
    int ack;                /* the printer gives ACKNOWLEDGE (rising edge) and not BUSY (falling edge) */
    const char *pins_file;  /* script of pin events (see tram.c), NULL: none */
    const char *d64[2];     /* disk images of device 8 and 9 on the serial bus of port A, NULL: none */
    const char *trace;      /* NULL: no trace. "-" is stderr. A line for each bus cycle of the module */
};

/* Loads the ROM and the scripts. Returns 0, or -1 with a message on stderr. */
int tram_open(const struct tram_options *opt);
void tram_close(void);

#ifdef __cplusplus
}
#endif

#endif
