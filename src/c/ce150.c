/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* The Sharp CE-150 for the standalone PC-1500 emulator. It is a port of the
   VHDL in pc1500/devices/ce150 (CE150.vhd, CE150_plotter.vhd, CE150_link.vhd).
   The facts and their status are in pc1500/devices/ce150/doc/CE150_connections.md.

   Address map:
     ME0 A000H-BFFFH  8 KB ROM while the CPU flip-flop PV is low
     ME1 B000H-BFFFH  LH5811 (16 registers, mirrored). The ROM uses
                      B008H OPC, B009H G, B00AH MSK, B00BH IF, B00CH DDA,
                      B00DH DDB, B00EH OPA, B00FH OPB

   What is modelled:
     - The ROM and the LH5811 registers.
     - The plotter: OPC drives two 4-phase stepper rings (PC0-PC3 the carriage
       X, PC4-PC7 the paper Y). PB2 is the home sensor of the carriage. The
       pen goes down on a pulse of PB1 and up on a pulse of PB0. The color
       comes from a revolver model: a round trip of 25 to 35 steps out of the
       home zone is half a step of the ratchet.
     - PB6 reads 0 (battery good). PB7 is the paper feed key: it reads 0
       when the key is released and 1 when it is pressed (10K pull-down, the
       key to the supply: Sharp service manual, circuit diagram). A rising
       edge of PB7 sets IF1 of the LH5811. INT = IF and MSK, and it goes to
       the IRQ input of the LH5810 of the PC-1500 (ce150_int_c).
     - The PRINT switch (PA5: 1 in position P) and the REMOTE switch (off:
       the relay of the tape recorder is not under the program control, so
       the tape runs for the data as if the user played it by hand).
     - The paper log (segments), an SVG file, and the packet stream of the
       nano link (--printer-out).
     - The cassette (CSAVE, CLOAD): the relay on PA1 and PA2 here, the rest in
       ce150_cmt.c (LH5810 serial transmitter, FX and FY tones, CL1 clock,
       cassette input PB2) and ce150_wav.c (WAV files).
   What is not modelled:
     - The mechanics of the pen change and the paper feed (the ROM drives the
       motors), the battery and the charger. */

#define _XOPEN_SOURCE 600
#define _DEFAULT_SOURCE
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cpu_rts.h"
#include "ce150.h"
#include "ce150_cmt.h"
#include "pc1500_keys.h"

#define ROM_SIZE 0x2000u
#ifndef CE150_ROM_DEFAULT
#define CE150_ROM_DEFAULT "../lhconf/rom/ce150/CE-150.ROM"
#endif

#define HOME_ZONE 4
#define WIGGLE_MIN 25
#define WIGGLE_MAX 35
/* Packet flush: 10 ms of the 1.3 MHz CPU, and the step sum limit. */
#define FLUSH_CYCLES 13000
#define FLUSH_STEPS 60

static unsigned char rom[ROM_SIZE];

/* LH5811 registers, the names are the RS numbers. */
enum { R_OPC = 8, R_G = 9, R_MSK = 10, R_IF = 11, R_DDA = 12, R_DDB = 13, R_OPA = 14, R_OPB = 15 };
static unsigned char reg[16];

static int trace = -1;
static const char *svg_name;
static FILE *pkt;

/* ---- the plotter ---- */
static int ax, by;                      /* X cannot go below 0 */
static int la, lb;                      /* last phase of each ring */
static int known_a, known_b;
static unsigned char pc_q;
static int outside, peak, half, seen_first;
static int pen_down;
static unsigned char pa_pin_q;          /* PA pins before the last write */
static int remote0;                     /* the relay of the tape motor */
/* The controls on the case. They are set by the window or by the options, so
   they are volatile: the emulator thread reads them. */
static volatile int key_feed;           /* paper feed key pressed */
static volatile int sw_print = 1;       /* PRINT switch in position P */
static volatile int sw_remote = 1;      /* REMOTE switch ON */
static int key_feed_q;                  /* the key at the last tick, for the edge */
static uint64_t feed_from, feed_to;     /* option --ce150-feed: cycles of a held key */
static int hold_key, hold_set, hold_down;   /* option --ce150-hold: a PC-1500 key held around it */
static unsigned char pb_pin_q;          /* PB0 and PB1 pins before the last write */

/* ---- the paper ---- */
static pthread_mutex_t paper_lock = PTHREAD_MUTEX_INITIALIZER;
static struct ce150_seg *segs;
static size_t nseg, capseg;
static int px, py;                      /* pen position on the paper */
/* The segment being drawn: its start and its direction (a step is on one axis). */
static int open_seg, sx, sy, sdx, sdy, scolor;

/* ---- packets ---- */
static uint64_t now_cycles;
static uint64_t first_cycles;
static int pend_dx, pend_dy, pend_n;
static int pend_pen, pend_color;

static int color(void)
{
    return (half >> 1) & 3;
}

static int ring(unsigned n)
{
    switch (n & 0x0F) {
    case 0x3: return 0;
    case 0x9: return 1;
    case 0xC: return 2;
    case 0x6: return 3;
    default: return 4;
    }
}

static int load_rom(const char *name)
{
    FILE *f = fopen(name, "rb");
    if (!f) {
        fprintf(stderr, "Error: cannot open the CE-150 ROM %s (see lhconf/rom/fetch.sh)\n", name);
        return -1;
    }
    if (fread(rom, 1, ROM_SIZE, f) != ROM_SIZE || fgetc(f) != EOF) {
        fprintf(stderr, "Error: the CE-150 ROM %s must be %u bytes\n", name, ROM_SIZE);
        fclose(f);
        return -1;
    }
    fclose(f);
    return 0;
}

static void close_seg(void)
{
    if (!open_seg)
        return;
    open_seg = 0;
    if (nseg == capseg) {
        capseg = capseg ? capseg * 2 : 4096;
        segs = realloc(segs, capseg * sizeof *segs);
        if (!segs) {
            fprintf(stderr, "Error: out of memory for the CE-150 paper\n");
            exit(1);
        }
    }
    segs[nseg++] = (struct ce150_seg){ sx, sy, px, py, (unsigned char)scolor };
}

/* ---- packets of pc1500/devices/ce150/doc/CE150_link.md ---- */
static int sat7(int v)
{
    return v > 63 ? 63 : v < -64 ? -64 : v;
}

static void pkt_flush(void)
{
    if (!pend_n)
        return;
    if (pkt) {
        unsigned char b[3];
        b[0] = (unsigned char)(0x80 | (pend_color << 5) | (pend_pen << 4));
        b[1] = (unsigned char)(sat7(pend_dx) & 0x7F);
        b[2] = (unsigned char)(sat7(pend_dy) & 0x7F);
        fwrite(b, 1, 3, pkt);
    }
    pend_dx = pend_dy = pend_n = 0;
}

static void pkt_step(int dx, int dy)
{
    if (!pkt)
        return;
    if (pend_n && now_cycles - first_cycles >= FLUSH_CYCLES)
        pkt_flush();
    if (!pend_n) {
        first_cycles = now_cycles;
        pend_pen = pen_down;
        pend_color = color();
    }
    pend_dx += dx;
    pend_dy += dy;
    pend_n = 1;
    if (pend_dx >= FLUSH_STEPS || pend_dx <= -FLUSH_STEPS ||
        pend_dy >= FLUSH_STEPS || pend_dy <= -FLUSH_STEPS)
        pkt_flush();
}

/* ---- the paper ---- */
/* One step of the plotter: dx for the carriage, dy for the paper motor. A count
   up of motor B moves the paper back, so the pen moves up on the paper:
   the paper y changes by -dy, as in nano_paper. */
static void paper_step(int dx, int dy)
{
    int nx = px + dx, ny = py - dy;
    if (nx < 0)
        nx = 0;
    if (nx >= CE150_PAPER_WIDTH)
        nx = CE150_PAPER_WIDTH - 1;
    if (ny < -CE150_REVERSE_STEPS)
        ny = -CE150_REVERSE_STEPS;
    pthread_mutex_lock(&paper_lock);
    if (pen_down && (nx != px || ny != py)) {
        int ddx = nx - px, ddy = ny - py;
        if (open_seg && (ddx != sdx || ddy != sdy || color() != scolor))
            close_seg();
        if (!open_seg) {
            open_seg = 1;
            sx = px;
            sy = py;
            sdx = ddx;
            sdy = ddy;
            scolor = color();
        }
        px = nx;
        py = ny;
    } else {
        close_seg();
        px = nx;
        py = ny;
    }
    pthread_mutex_unlock(&paper_lock);
}

static void pen_change(int down)
{
    if (down == pen_down)
        return;
    pkt_flush();
    pthread_mutex_lock(&paper_lock);
    close_seg();
    pthread_mutex_unlock(&paper_lock);
    pen_down = down;
}

/* The revolver: one round trip out of the home zone. Runs after each X step. */
static void revolver(void)
{
    if (ax < HOME_ZONE) {
        if (outside) {
            outside = 0;
            if (peak >= WIGGLE_MIN && peak <= WIGGLE_MAX) {
                if (!seen_first)
                    seen_first = 1;
                else {
                    int c = color();
                    half++;
                    if (color() != c) {
                        pkt_flush();
                        pthread_mutex_lock(&paper_lock);
                        close_seg();
                        pthread_mutex_unlock(&paper_lock);
                    }
                }
            }
        }
        peak = 0;
    } else {
        outside = 1;
        if (ax > peak)
            peak = ax;
    }
}

static void write_opc(unsigned char v)
{
    unsigned char old = pc_q;
    pc_q = v;
    if ((v & 0x0F) != (old & 0x0F)) {
        int ia = ring(v);
        if (ia < 4) {
            if (known_a) {
                if (ia == (la + 1) % 4) {
                    ax++;
                    pkt_step(1, 0);
                    paper_step(1, 0);
                } else if ((ia + 1) % 4 == la && ax > 0) {
                    ax--;
                    pkt_step(-1, 0);
                    paper_step(-1, 0);
                }
            }
            la = ia;
            known_a = 1;
        }
        revolver();
    }
    if ((v >> 4) != (old >> 4)) {
        int ib = ring(v >> 4);
        if (ib < 4) {
            if (known_b) {
                if (ib == (lb + 1) % 4) {
                    by++;
                    pkt_step(0, 1);
                    paper_step(0, 1);
                } else if ((ib + 1) % 4 == lb) {
                    by--;
                    pkt_step(0, -1);
                    paper_step(0, -1);
                }
            }
            lb = ib;
            known_b = 1;
        }
    }
}

/* ---- the LH5811 pins ---- */
static unsigned char pa_pin(void)
{
    /* PA5 is the PRINT switch (1 in position P), the other inputs are pulled up */
    unsigned char in = (unsigned char)(sw_print ? 0xFF : 0xDF);
    return (reg[R_OPA] & reg[R_DDA]) | (in & ~reg[R_DDA]);
}

static unsigned char pb_pin(void)
{
    /* PB2 home sensor, PB6 battery good (0), PB7 the feed key (1 when pressed),
       the other inputs 1 */
    unsigned char in = (unsigned char)(0x3B | (ax < HOME_ZONE ? 0x04 : 0x00) | (key_feed ? 0x80 : 0x00));
    return (reg[R_OPB] & reg[R_DDB]) | (in & ~reg[R_DDB]);
}

/* The ROM pulses PB1 to lower the pen and PB0 to raise it (AB14H). */
static void pen_pins(void)
{
    unsigned char p = pb_pin();
    if ((p & 2) && !(pb_pin_q & 2))
        pen_change(1);
    else if ((p & 1) && !(pb_pin_q & 1))
        pen_change(0);
    pb_pin_q = p & 3;
}

static void plotter_reset(void)
{
    pkt_flush();
    pthread_mutex_lock(&paper_lock);
    close_seg();
    pthread_mutex_unlock(&paper_lock);
    ax = by = 0;
    known_a = known_b = 0;
    pc_q = 0;
    outside = peak = half = seen_first = 0;
    pen_down = 0;
    memset(reg, 0, sizeof reg);
    pb_pin_q = pb_pin() & 3;
    pa_pin_q = pa_pin();
    remote0 = 0;
}

/* ---- public ---- */
int ce150_open(const struct ce150_options *opt)
{
    if (load_rom(opt->rom ? opt->rom : CE150_ROM_DEFAULT) < 0)
        return -1;
    if (opt->svg_file)
        svg_name = opt->svg_file;
    if (opt->out_file) {
        pkt = strcmp(opt->out_file, "-") == 0 ? stdout : fopen(opt->out_file, "wb");
        if (!pkt) {
            fprintf(stderr, "Error: cannot write %s\n", opt->out_file);
            return -1;
        }
    }
    {
        struct cmt_options co = { opt->tape_in, opt->tape_out, opt->tape_rate };
        if (cmt_open(&co) < 0)
            return -1;
    }
    feed_from = opt->feed_from;
    feed_to = opt->feed_to;
    hold_key = opt->hold_key;
    hold_set = opt->hold_set;
    sw_print = opt->print_off ? 0 : 1;
    sw_remote = opt->remote_off ? 0 : 1;
    plotter_reset();
    return 0;
}

/* The ink of the ball pens on paper, lighter and grayer than the pure colors,
   and the width of a line in steps (0.24 mm): as on printouts of a CE-150.
   nano_paper of the nano board has the same values. */
static const char *const INK[4] = { "#34343e", "#3a4c8c", "#2c7358", "#ae4652" };
#define PAPER_COLOR "#efeeea"
#define LINE_W      1.2

typedef struct { char *s; size_t n, cap; } str_t;

static void add(str_t *t, const char *fmt, ...)
{
    for (;;) {
        va_list ap;
        va_start(ap, fmt);
        int k = vsnprintf(t->s + t->n, t->cap - t->n, fmt, ap);
        va_end(ap);
        if ((size_t)k < t->cap - t->n) {
            t->n += k;
            return;
        }
        t->cap = t->cap * 2 + k + 1;
        t->s = realloc(t->s, t->cap);
        if (!t->s) {
            fprintf(stderr, "Error: out of memory for the CE-150 paper\n");
            exit(1);
        }
    }
}

void ce150_paper_extent(int *ymin, int *ymax)
{
    pthread_mutex_lock(&paper_lock);
    close_seg();
    *ymin = 0;
    *ymax = py;
    if (py < *ymin)
        *ymin = py;
    for (size_t i = 0; i < nseg; i++) {
        int lo = segs[i].y0 < segs[i].y1 ? segs[i].y0 : segs[i].y1;
        int hi = segs[i].y0 < segs[i].y1 ? segs[i].y1 : segs[i].y0;
        if (lo < *ymin)
            *ymin = lo;
        if (hi > *ymax)
            *ymax = hi;
    }
    pthread_mutex_unlock(&paper_lock);
}

char *ce150_paper_svg(int ymin, int h, int wpx, int hpx)
{
    str_t t = { NULL, 0, 0 };
    add(&t, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" viewBox=\"%d %d %d %d\" preserveAspectRatio=\"none\">\n"
            "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" fill=\"%s\"/>\n",
        wpx, hpx, CE150_PAPER_X0, ymin, CE150_PAPER_STEPS, h,
        CE150_PAPER_X0, ymin, CE150_PAPER_STEPS, h, PAPER_COLOR);
    pthread_mutex_lock(&paper_lock);
    close_seg();
    add(&t, "<!-- pen %d %d, %s -->\n", px, py, pen_down ? "down" : "up");
    for (int c = 0; c < 4; c++) {
        int any = 0, ex = 0, ey = 0;        /* ex, ey: end of the last line */
        for (size_t i = 0; i < nseg; i++) {
            struct ce150_seg g = segs[i];
            if (g.color != c || (g.y0 < ymin - 2 && g.y1 < ymin - 2)
                || (g.y0 > ymin + h + 2 && g.y1 > ymin + h + 2))
                continue;
            if (!any)
                add(&t, "<path fill=\"none\" stroke=\"%s\" stroke-width=\"%g\" stroke-linecap=\"round\" "
                        "stroke-linejoin=\"round\" d=\"", INK[c], LINE_W);
            if (!any || g.x0 != ex || g.y0 != ey)
                add(&t, "M%d %d", g.x0, g.y0);
            add(&t, "L%d %d", g.x1, g.y1);
            any = 1;
            ex = g.x1;
            ey = g.y1;
        }
        if (any)
            add(&t, "\"/>\n");
    }
    pthread_mutex_unlock(&paper_lock);
    add(&t, "</svg>\n");
    return t.s;
}

int ce150_save_svg(const char *file)
{
    FILE *o = fopen(file, "w");
    int ymin, ymax, h;
    char *s;
    if (!o) {
        fprintf(stderr, "Error: cannot write %s\n", file);
        return -1;
    }
    /* the sheet covers all the ink and the pen */
    ce150_paper_extent(&ymin, &ymax);
    h = ymax + 16 - ymin;
    s = ce150_paper_svg(ymin, h, CE150_PAPER_STEPS * 4, h * 4);
    fputs(s, o);
    free(s);
    fclose(o);
    return 0;
}

void ce150_close(void)
{
    cmt_close();
    pkt_flush();
    if (pkt) {
        fflush(pkt);
        if (pkt != stdout)
            fclose(pkt);
        pkt = NULL;
    }
    if (svg_name) {
        ce150_save_svg(svg_name);
        svg_name = NULL;
    }
}

size_t ce150_paper_read(size_t from, struct ce150_seg *out, size_t max, int *ppx, int *ppy, int *ppen)
{
    size_t n = 0;
    pthread_mutex_lock(&paper_lock);
    /* A segment that is still open is shown up to the pen. */
    close_seg();
    while (from + n < nseg && n < max) {
        out[n] = segs[from + n];
        n++;
    }
    *ppx = px;
    *ppy = py;
    *ppen = pen_down;
    pthread_mutex_unlock(&paper_lock);
    return n;
}

/* The INT output of the LH5811: IF and MSK. The IF flags are set by hardware
   events and reset by the program. */
uint64_t ce150_int_c(uint64_t unused)
{
    (void)unused;
    return (reg[R_IF] & reg[R_MSK] & 0x0F) ? 1 : 0;
}

unit ce150_tick_c(uint64_t cycles)
{
    int k;
    now_cycles += cycles;
    if (feed_to > feed_from)
        key_feed = now_cycles >= feed_from && now_cycles < feed_to;
    if (hold_set && feed_to > feed_from) {
        int want = now_cycles + 2000000 >= feed_from && now_cycles < feed_to + 2000000;
        if (want && !hold_down)
            keys_press(hold_key);
        else if (!want && hold_down)
            keys_release(hold_key);
        hold_down = want;
    }
    k = key_feed;
    /* PB7 is an input (DDB7 = 0): a rising edge sets IF1 */
    if (k && !key_feed_q && !(reg[R_DDB] & 0x80))
        reg[R_IF] |= 0x02;
    key_feed_q = k;
    return UNIT;
}

void ce150_set_feed(int down)
{
    key_feed = down ? 1 : 0;
}

int ce150_get_feed(void)
{
    return key_feed;
}

void ce150_set_print(int p)
{
    sw_print = p ? 1 : 0;
}

int ce150_get_print(void)
{
    return sw_print;
}

void ce150_set_remote(int on)
{
    sw_remote = on ? 1 : 0;
    cmt_set_remote(sw_remote ? remote0 : 1);
}

int ce150_get_remote(void)
{
    return sw_remote;
}

unit ce150_reset_c(uint64_t u)
{
    (void)u;
    plotter_reset();
    cmt_reset();
    return UNIT;
}

static uint64_t ce150_read(uint64_t me, uint64_t addr)
{
    int rs = (int)(addr & 0x0F);
    unsigned char v = 0;
    addr &= 0xFFFF;
    if ((me & 1) == 0)
        return rom[addr & (ROM_SIZE - 1)];
    switch (rs) {
    case R_MSK: return (unsigned char)((pb_pin() & 0x80 ? 0x20 : 0x00) | (reg[R_MSK] & 0x0F));
    case R_IF:  return reg[R_IF] & 0x0F;
    case R_OPA:
        v = pa_pin();
        reg[R_OPA] = (unsigned char)((reg[R_OPA] & reg[R_DDA]) | (v & ~reg[R_DDA]));
        return v;
    case R_OPB:
        v = pb_pin();
        reg[R_OPB] = (unsigned char)((reg[R_OPB] & reg[R_DDB]) | (v & ~reg[R_DDB]));
        return v;
    default: return reg[rs];
    }
}

uint64_t ce150_read_c(uint64_t me, uint64_t addr)
{
    uint64_t v = ce150_read(me, addr);
    if (trace < 0)
        trace = getenv("CE150_TRACE") != NULL;
    if (trace && (me & 1))
        fprintf(stderr, "ce150 R %04llX = %02llX\n", (unsigned long long)(addr & 0xFFFF), (unsigned long long)v);
    return v;
}

unit ce150_write_c(uint64_t addr, uint64_t byte)
{
    int rs = (int)(addr & 0x0F);
    unsigned char v = (unsigned char)byte;
    if (trace < 0)
        trace = getenv("CE150_TRACE") != NULL;
    if (trace > 0)
        fprintf(stderr, "ce150 W %04llX = %02X\n", (unsigned long long)(addr & 0xFFFF), v);
    switch (rs) {
    case R_OPC:
        reg[R_OPC] = v;
        write_opc(v);
        break;
    case R_MSK:
        reg[R_MSK] = v & 0x0F;
        break;
    case R_IF:
        reg[R_IF] = (unsigned char)((reg[R_IF] & 0x0C) | (v & 0x03));
        break;
    case R_DDA: case R_OPA:
    case R_DDB: case R_OPB:
        reg[rs] = v;
        pen_pins();
        /* The relay is a latching one: a pulse on PA1 starts the tape motor and a pulse
           on PA2 stops it (OPA = 03H then 01H starts it, 05H then 01H stops it). */
        {
            unsigned char a = pa_pin();
            if ((a & 0x02) && !(pa_pin_q & 0x02))
                remote0 = 1;
            else if ((a & 0x04) && !(pa_pin_q & 0x04))
                remote0 = 0;
            pa_pin_q = a;
            cmt_set_remote(sw_remote ? remote0 : 1);
        }
        break;
    default:
        reg[rs] = v;
        break;
    }
    return UNIT;
}
