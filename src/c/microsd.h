/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* The card of the microSD interface for the standalone PC-1500 emulator: an
   SDHC card in SPI mode, with an image file as its contents. The interface
   (LH5810 and SPI port) is src/sail/pc1500_microsd.sail, which calls
   microsd_card_c for each byte. */

#ifndef MICROSD_H
#define MICROSD_H

#ifdef __cplusplus
extern "C" {
#endif

struct microsd_options {
    const char *image;  /* card image, a multiple of 512 bytes. NULL: no card */
    const char *rom;    /* ROM of the interface, at most 6.5 KB. NULL: the built-in default */
    int read_only;      /* the card refuses each write */
};

/* Opens the image and gives the ROM to the --load list. Returns 0, or -1
   with a message on stderr. */
int microsd_open(const struct microsd_options *opt);
void microsd_close(void);

#ifdef __cplusplus
}
#endif

#endif
