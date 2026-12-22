/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* The Sharp CE-158 (RS-232C and printer interface) for the standalone
   PC-1500 emulator. The Sail bus (src/sail/pc1500_bus.sail) calls
   ce158_read_c and ce158_write_c. This file holds the ROM and the serial
   link to the host. */

#ifndef CE158_H
#define CE158_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Serial link of the CE-158 to the host. At most one of pty and out.
   in_file is optional and is read first. NULL means not used. */
struct ce158_options {
    const char *rom;       /* 16 KB ROM image (low bank, then high bank), NULL: use the banks */
    const char *rom_low;   /* 8 KB low bank (PU = 0), NULL: the built-in default */
    const char *rom_high;  /* 8 KB high bank (PU = 1), NULL: the built-in default */
    const char *in_file;   /* bytes the CE-158 receives first */
    const char *out_file;  /* bytes the CE-158 sends, "-" for stdout */
    const char *pty_link;  /* symbolic link to the pseudo-terminal */
    int use_pty;           /* open a pseudo-terminal */
    long baud;             /* receive speed in bits per second, 0 = 1200 */
    unsigned long stop_after; /* exit when the CE-158 has sent this many bytes, 0 = never */
};

/* Loads the ROM and opens the link. Returns 0, or -1 with a message on
   stderr. */
int ce158_open(const struct ce158_options *opt);
/* Holds the --serial-in bytes until ce158_release_in (--type \s). */
void ce158_hold_in(void);
void ce158_release_in(void);
/* Flushes and closes the link. */
void ce158_close(void);

#ifdef __cplusplus
}
#endif

#endif
