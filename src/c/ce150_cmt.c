/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* The cassette interface of the CE-150, see ce150_cmt.h.

   Transmitter, as in pc1500/components/rtl/LH5810.vhd: a write to L (RS=6)
   starts a byte. A transmit clock edge comes every D ticks, D from G2:G0
   (1, 2, 128, 256, 512, 1024, 2048, 4096 ticks). The first edge gives the
   start bit, the next 8 the data bits (LSB first), then 2 stop bits, then
   one edge sets TD. One tick is one emulated CPU cycle (1.3 MHz).
   With F6 = 1 the output SD0 is FX when the bit is 1 and FY when it is 0.
   FX and FY are square waves of 64, 128, 256, 512 or 1024 ticks (F2:F0 and
   F5:F3).

   Receiver: the ROM reads the cassette on PB2 and measures the pulses. The
   model plays the tape as the same signal that the transmitter makes, while
   the remote relay is on. A byte takes 12 bit times (slots): 1 start bit,
   8 data bits, 2 stop bits and the slot of the TD edge. Between bytes the
   line is idle (a steady 1, the FX tone). The ROM sends a long tone before the
   first byte of a CSAVE (about 8 s) and a shorter one between the blocks, so
   the tape must keep them.

   Tape file (".cmt"): the header "CMT1", G and F (6 bytes), then records of
   3 bytes: the number of idle slots before the byte (16 bit, low byte first)
   and the byte. Time counts only while the motor runs.

   WAV file (ce150_wav.h) is the second level above the tape: --tape-in reads
   a file that starts with RIFF as a sound file, and --tape-out writes a sound
   file when the name ends in .wav. The sound is 8 bit, mono, 11025 Hz unless
   --tape-rate says another rate.

   The G and F registers and the divider belong to this file while a CE-150 is
   plugged in. */

#define _XOPEN_SOURCE 600
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "cpu_rts.h"
#include "ce150_cmt.h"
#include "ce150_wav.h"

static unsigned char g_reg, f_reg;
static uint64_t div_cnt;                /* free-running divider, one per tick */

/* transmitter */
enum { TX_IDLE, TX_START, TX_DATA, TX_STOP1, TX_STOP2, TX_DONE };
static int tx_state = TX_IDLE, tx_bit;
static unsigned char u_reg;

/* tape */
#define SLOTS_PER_BYTE CMT_SLOTS_PER_BYTE
static const char *tape_out_name;
static int tape_out_wav;
static long tape_rate = 11025;
static struct cmt_rec *tape_out_recs;   /* what the ROM has written, for the file at exit */
static size_t tape_out_n, tape_out_cap;
static unsigned char out_g, out_f;      /* G and F at the first byte */
static uint64_t rec_ticks;              /* ticks with the motor on */
static struct cmt_rec *tape_in;         /* start is the slot of the start bit */
static size_t tape_in_len, tape_idx;
static int remote;
static uint64_t play_ticks;             /* ticks with the motor on */
static int trace = -1;

/* tone parameters of the signal that the ROM wants to see on PB2 */
static unsigned char play_f = 0x63, play_g = 0xD7;     /* what the ROM sets for CSAVE */
static int have_params;

static unsigned divisor(unsigned char g)
{
    static const unsigned d[8] = { 1, 2, 128, 256, 512, 1024, 2048, 4096 };
    return d[g & 7];
}

int cmt_open(const struct cmt_options *opt)
{
    if (opt->in_file) {
        FILE *f = fopen(opt->in_file, "rb");
        unsigned char h[6], r[3];
        uint64_t slot = 0;
        size_t cap = 0;
        if (!f) {
            fprintf(stderr, "Error: cannot read %s\n", opt->in_file);
            return -1;
        }
        if (fread(h, 1, 6, f) == 6 && memcmp(h, "RIFF", 4) == 0) {
            struct cmt_signal sig = { play_g, play_f };
            size_t dropped;
            fclose(f);
            if (wav_read(opt->in_file, &sig, &tape_in, &tape_in_len, &dropped) < 0)
                return -1;
            fprintf(stderr, "Info: %s: %zu tape bytes%s\n", opt->in_file, tape_in_len,
                    dropped ? " (some bit groups were not a byte)" : "");
            goto in_done;
        }
        if (memcmp(h, "CMT1", 4) != 0) {
            fprintf(stderr, "Error: %s is not a CE-150 tape file (header CMT1) or a WAV file\n", opt->in_file);
            fclose(f);
            return -1;
        }
        play_g = h[4];
        play_f = h[5];
        have_params = 1;
        while (fread(r, 1, 3, f) == 3) {
            if (tape_in_len == cap) {
                cap = cap ? cap * 2 : 256;
                tape_in = realloc(tape_in, cap * sizeof *tape_in);
                if (!tape_in) {
                    fclose(f);
                    return -1;
                }
            }
            slot += (uint64_t)(r[0] | (r[1] << 8));
            tape_in[tape_in_len++] = (struct cmt_rec){ slot, r[2] };
            slot += SLOTS_PER_BYTE;
        }
        fclose(f);
    }
in_done:
    if (opt->rate > 0)
        tape_rate = opt->rate;
    if (opt->out_file) {
        FILE *t = fopen(opt->out_file, "wb");          /* fail now, not at exit */
        size_t l = strlen(opt->out_file);
        if (!t) {
            fprintf(stderr, "Error: cannot write %s\n", opt->out_file);
            return -1;
        }
        fclose(t);
        tape_out_name = opt->out_file;
        tape_out_wav = l >= 4 && strcasecmp(opt->out_file + l - 4, ".wav") == 0;
    }
    return 0;
}

/* Writes the tape that the ROM has recorded: a .wav sound file or a .cmt tape file. */
void cmt_close(void)
{
    if (!tape_out_name)
        return;
    if (tape_out_wav) {
        struct cmt_signal sig = { out_g, out_f };
        if (!tape_out_n) {
            sig.g = g_reg;
            sig.f = f_reg;
        }
        wav_write(tape_out_name, tape_rate, &sig, tape_out_recs, tape_out_n, 0.5);
    } else {
        FILE *t = fopen(tape_out_name, "wb");
        uint64_t prev_end = 0;
        if (t && tape_out_n) {
            unsigned char h[6] = { 'C', 'M', 'T', '1', out_g, out_f };
            fwrite(h, 1, 6, t);
            for (size_t i = 0; i < tape_out_n; i++) {
                uint64_t gap = tape_out_recs[i].start - prev_end;
                if (gap > 0xFFFF)
                    gap = 0xFFFF;
                fputc((int)(gap & 0xFF), t);
                fputc((int)(gap >> 8), t);
                fputc(tape_out_recs[i].data, t);
                prev_end = tape_out_recs[i].start + SLOTS_PER_BYTE;
            }
        }
        if (t)
            fclose(t);
    }
    tape_out_name = NULL;
}

void cmt_reset(void)
{
    g_reg = f_reg = 0;
    tx_state = TX_IDLE;
    div_cnt = 0;
}

void cmt_set_remote(int on)
{
    if (on != remote && trace > 0)
        fprintf(stderr, "cmt remote %d at tick %llu\n", on, (unsigned long long)div_cnt);
    remote = on;
}

/* One transmit clock edge. Returns 1 when TD is set. */
static int tx_edge(void)
{
    switch (tx_state) {
    case TX_START: tx_state = TX_DATA; tx_bit = 0; break;
    case TX_DATA:
        if (++tx_bit == 8)
            tx_state = TX_STOP1;
        break;
    case TX_STOP1: tx_state = TX_STOP2; break;
    case TX_STOP2: tx_state = TX_DONE; break;
    case TX_DONE: tx_state = TX_IDLE; return 1;
    default: break;
    }
    return 0;
}

uint64_t cmt_tick_c(uint64_t cycles)
{
    unsigned d = divisor(g_reg);
    uint64_t edges;
    int td = 0;
    edges = (div_cnt + cycles) / d - div_cnt / d;
    div_cnt += cycles;
    if (remote) {
        play_ticks += cycles;
        rec_ticks += cycles;
    }
    while (edges--)
        td |= tx_edge();
    return (uint64_t)td;
}

unit cmt_write_c(uint64_t rs, uint64_t data)
{
    if (trace < 0)
        trace = getenv("CE150_TRACE") != NULL;
    if (trace > 0)
        fprintf(stderr, "cmt W %llX = %02llX at tick %llu\n", (unsigned long long)rs, (unsigned long long)data, (unsigned long long)div_cnt);
    switch (rs & 15) {
    case 0x4: div_cnt = 0; break;
    case 0x6:
        tx_state = TX_START;
        if (tape_out_name) {
            unsigned d = divisor(g_reg);
            uint64_t slot = (rec_ticks + d / 2) / d;    /* slot of the start bit */
            if (tape_out_n && slot < tape_out_recs[tape_out_n - 1].start + SLOTS_PER_BYTE)
                slot = tape_out_recs[tape_out_n - 1].start + SLOTS_PER_BYTE;
            if (tape_out_n == tape_out_cap) {
                tape_out_cap = tape_out_cap ? tape_out_cap * 2 : 256;
                tape_out_recs = realloc(tape_out_recs, tape_out_cap * sizeof *tape_out_recs);
                if (!tape_out_recs) {
                    tape_out_name = NULL;
                    return UNIT;
                }
            }
            if (!tape_out_n) {
                out_g = g_reg;
                out_f = f_reg;
            }
            tape_out_recs[tape_out_n++] = (struct cmt_rec){ slot, (unsigned char)(data & 0xFF) };
        }
        if (f_reg & 0x40) {
            play_f = f_reg;
            play_g = g_reg;
            have_params = 1;
        }
        break;
    case 0x7: f_reg = (unsigned char)(data & 0x7F); break;
    case 0x9: g_reg = (unsigned char)data; break;
    default: break;
    }
    return UNIT;
}

uint64_t cmt_read_c(uint64_t rs)
{
    switch (rs & 15) {
    case 0x5: return u_reg;
    case 0x7: return f_reg;
    case 0x9: return g_reg;
    default: return 0;
    }
}

/* CL1, the clock input of the receiver. On the PC-1500 CL1 is tied to CL0, which
   is the serial clock when G3 = 0 and G4 = 1 (LH5810.vhd: toggles every D/2 ticks
   of the divider, which RS4 resets). The CE-150 ROM reads it as MSK bit 7 and times
   the cassette bits with it. */
uint64_t cmt_cl1_c(uint64_t unused)
{
    unsigned d = divisor(g_reg);
    (void)unused;
    if ((g_reg & 0x08) || !(g_reg & 0x10) || d < 2)
        return 0;
    return (div_cnt / (d / 2)) & 1;
}

/* The level of the cassette input PB2. */
uint64_t cmt_pb2_c(uint64_t unused)
{
    struct cmt_signal sig = { play_g, play_f };
    uint64_t slot = play_ticks / cmt_slot_ticks(&sig);
    size_t byte;
    int v = 1, lv;
    (void)unused;
    while (tape_idx < tape_in_len && slot >= tape_in[tape_idx].start + SLOTS_PER_BYTE)
        tape_idx++;
    byte = tape_idx;
    if (byte < tape_in_len && slot >= tape_in[byte].start) {
        unsigned k = (unsigned)(slot - tape_in[byte].start);
        if (k == 0)
            v = 0;
        else if (k <= 8)
            v = (tape_in[byte].data >> (k - 1)) & 1;
    }
    lv = cmt_tone_level(&sig, v, play_ticks);
    return lv < 0 ? 0 : (uint64_t)lv;
}
