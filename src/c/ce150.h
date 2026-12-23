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
#include <stdint.h>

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
    uint64_t feed_from, feed_to;   /* the paper feed key is held from cycle feed_from to feed_to, 0: never */
    int hold_key;           /* with feed_from and feed_to: the PC-1500 key code that is held from 1 ms before the feed key to after it, valid if hold_set */
    int hold_set;
    int print_off;          /* the PRINT switch starts on the dot side */
    int remote_off;         /* the REMOTE switch starts OFF */
};

/* One line of the paper. The paper is 1024 steps wide, y grows downward. */
struct ce150_seg {
    int x0, y0, x1, y1;
    unsigned char color;    /* 0 black, 1 blue, 2 green, 3 red */
};

#define CE150_PAPER_WIDTH 1024

/* The real paper (Sharp service manual DPG 1301, section 2) is a 58 mm roll
   with 0.2 mm per step on both axes and a plotting range of 216 steps
   (43.2 mm). The ROM keeps the pen between X 45 and X 261 of the carriage.
   The paper that is shown and saved is the plotting range with a margin of one
   character (12 steps) on each side: 240 steps from carriage X 33.
   Ink outside it is not shown and not saved. */
#define CE150_PAPER_STEPS 240
#define CE150_PAPER_X0    33
/* The printer takes back at most 10 cm of paper (CE-150 manual, GLCURSOR and
   LF): 500 steps. The paper y of the pen can go that far above its first
   position. */
#define CE150_REVERSE_STEPS 500

/* Loads the ROM and opens the outputs. Returns 0, or -1 with a message on
   stderr. */
int ce150_open(const struct ce150_options *opt);
/* Writes the SVG file and the packet file, if asked. Safe to call twice. */
void ce150_close(void);

/* The paper from row ymin, h rows high, as an SVG document of wpx x hpx
   pixels. The caller frees the string. Safe to call from another thread. */
char *ce150_paper_svg(int ymin, int h, int wpx, int hpx);
/* The rows from the first position of the pen that have ink or the pen. */
void ce150_paper_extent(int *ymin, int *ymax);
/* Copies up to max segments, starting at segment number from, to out.
   Returns the number copied. *px, *py and *pen get the pen state. Safe to
   call from another thread. */
size_t ce150_paper_read(size_t from, struct ce150_seg *out, size_t max,
                        int *px, int *py, int *pen);
/* The controls on the case. The window sets them, the emulator reads them.
   The paper feed key (PB7, an interrupt through IRQ of the LH5810), the PRINT
   switch (PA5, 1 in position P) and the REMOTE switch (1 for ON). */
void ce150_set_feed(int down);
int ce150_get_feed(void);
void ce150_set_print(int p);
int ce150_get_print(void);
void ce150_set_remote(int on);
int ce150_get_remote(void);

/* Writes the paper as an SVG file. Returns 0, or -1. */
int ce150_save_svg(const char *file);

#ifdef __cplusplus
}
#endif

#endif
