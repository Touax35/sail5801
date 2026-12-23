/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* The Sharp CE-150 (color graphic printer) for the standalone PC-1500
   emulator. The Sail bus (src/sail/pc1500_bus.sail) calls ce150_read_c,
   ce150_write_c, ce150_tick_c and ce150_reset_c. This file holds the ROM, the
   LH5811, the plotter model and the paper log. */

#ifndef CE150_H
#define CE150_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

struct ce150_options {
    const char *rom;        /* 8 KB ROM image, NULL: the built-in default */
    const char *svg_file;   /* written at exit, NULL: none */
    const char *tape_in;    /* bytes that CLOAD reads, NULL: none */
    const char *tape_out;   /* bytes that CSAVE writes, NULL: none */
    long tape_rate;         /* sample rate of a .wav tape output, 0 = 11025 */
    const char *out_file;   /* plotter packets (pc1500/devices/ce150/doc/CE150_link.md), NULL: none */
};

/* One line of the paper. The paper is 1024 steps wide, y grows downward. */
struct ce150_seg {
    int x0, y0, x1, y1;
    unsigned char color;    /* 0 black, 1 blue, 2 green, 3 red */
};

#define CE150_PAPER_WIDTH 1024

/* The real paper is a 58 mm roll and the plotter prints 48 mm. The ROM
   limits the pen to 216 steps (X 45 to 261 of the carriage, 18 characters of
   12 steps), so a step is 48/216 = 0.222 mm and the paper is 261 steps wide.
   The print area is centered: 22 or 23 steps of blank paper on each side.
   CE150_PAPER_X0 is the carriage X of the left edge of the paper. Ink outside
   the paper is not shown and not saved. */
#define CE150_PAPER_STEPS 261
#define CE150_PAPER_X0    23

/* Loads the ROM and opens the outputs. Returns 0, or -1 with a message on
   stderr. */
int ce150_open(const struct ce150_options *opt);
/* Writes the SVG file and the packet file, if asked. Safe to call twice. */
void ce150_close(void);

/* Copies up to max segments, starting at segment number from, to out.
   Returns the number copied. *px, *py and *pen get the pen state. Safe to
   call from another thread. */
size_t ce150_paper_read(size_t from, struct ce150_seg *out, size_t max,
                        int *px, int *py, int *pen);
/* Writes the paper as an SVG file. Returns 0, or -1. */
int ce150_save_svg(const char *file);

#ifdef __cplusplus
}
#endif

#endif
