/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* The cassette interface of the CE-150: the serial transmitter of the
   PC-1500 LH5810 (registers G, F, L, U at F004H-F009H) and its modulated
   output SD0, and the cassette input on PB2. The Sail LH5810
   (src/sail/pc1500_lh5810.sail) calls these functions while a CE-150 is
   plugged in. The tape is a file of bytes: the bytes that the ROM writes
   to L when it does CSAVE, and the bytes that it reads when it does CLOAD. */

#ifndef CE150_CMT_H
#define CE150_CMT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct cmt_options {
    const char *in_file;    /* bytes that CLOAD reads, NULL: none */
    const char *out_file;   /* bytes that CSAVE writes, NULL: none. A name ending in .wav is a sound file */
    long rate;              /* sample rate of a .wav output, 0 = 11025 */
};

int cmt_open(const struct cmt_options *opt);
void cmt_close(void);
/* The remote relay: 1 when the tape motor runs. Called by ce150.c. */
void cmt_set_remote(int on);
/* ALL RESET: G, F and the transmitter. */
void cmt_reset(void);

#ifdef __cplusplus
}
#endif

#endif
