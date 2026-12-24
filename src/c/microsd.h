/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* The microSD interface for the standalone PC-1500 emulator. The Sail bus
   (src/sail/pc1500_bus.sail) calls microsd_read_c, microsd_write_c and
   microsd_reset_c. Requirements:
   pc1500/devices/microsd1500/doc/SPECIFICATION.md. */

#ifndef MICROSD_H
#define MICROSD_H

#include <stdint.h>
#include "sail.h"

struct microsd_options {
    const char *rom_low;    /* 8 KB, the bank with PU = 0 */
    const char *rom_high;   /* 8 KB, the bank with PU = 1 */
    const char *card;       /* card image file, NULL: no card */
};

int microsd_open(const struct microsd_options *opt);
void microsd_close(void);

uint64_t microsd_read_c(uint64_t pu, uint64_t me, uint64_t addr);
unit microsd_write_c(uint64_t addr, uint64_t byte);
unit microsd_reset_c(uint64_t u);

#endif
