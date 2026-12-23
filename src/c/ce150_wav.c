/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* WAV files for the CE-150 cassette, see ce150_wav.h. */

#define _XOPEN_SOURCE 600
#define _DEFAULT_SOURCE
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ce150_wav.h"

#define CPU_HZ 1300000.0

static unsigned slot_ticks_of(unsigned char g)
{
    static const unsigned d[8] = { 1, 2, 128, 256, 512, 1024, 2048, 4096 };
    return d[g & 7];
}

unsigned cmt_slot_ticks(const struct cmt_signal *sig)
{
    return slot_ticks_of(sig->g);
}

int cmt_tone_level(const struct cmt_signal *sig, int bit, uint64_t tick)
{
    int code = bit ? (sig->f & 7) : ((sig->f >> 3) & 7);
    if (code > 4)
        return -1;
    return (int)((tick >> (5 + code)) & 1);
}

/* ---- reading ---- */
static unsigned rd16(const unsigned char *p)
{
    return (unsigned)(p[0] | (p[1] << 8));
}

static unsigned long rd32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) |
           ((unsigned long)p[3] << 24);
}

/* Number of edges e[lo..hi) with a <= e < b, e sorted. */
static size_t count_edges(const double *e, size_t n, double a, double b)
{
    size_t lo = 0, hi = n, x, y;
    while (lo < hi) {
        size_t m = (lo + hi) / 2;
        if (e[m] < a)
            lo = m + 1;
        else
            hi = m;
    }
    x = lo;
    hi = n;
    while (lo < hi) {
        size_t m = (lo + hi) / 2;
        if (e[m] < b)
            lo = m + 1;
        else
            hi = m;
    }
    y = lo;
    return y - x;
}

int wav_read(const char *file, const struct cmt_signal *sig,
             struct cmt_rec **recs, size_t *nrecs, size_t *dropped)
{
    FILE *f = fopen(file, "rb");
    unsigned char *buf = NULL, *data = NULL;
    long len;
    size_t pos, datalen = 0, ns, i;
    unsigned fmt = 0, chans = 0, bits = 0;
    unsigned long rate = 0;
    double *s = NULL, *e = NULL;
    size_t ne = 0, cap = 0, nr = 0, rcap = 0;
    struct cmt_rec *r = NULL;
    double dc = 0, amp = 0, hyst, slot, halfx, thr, t_cross = 0;
    int state = 0, have = 0;
    size_t j;
    uint64_t prev_start = 0;
    int rc = -1;

    *dropped = 0;
    if (!f) {
        fprintf(stderr, "Error: cannot read %s\n", file);
        return -1;
    }
    fseek(f, 0, SEEK_END);
    len = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = malloc(len > 0 ? (size_t)len : 1);
    if (!buf || fread(buf, 1, (size_t)len, f) != (size_t)len) {
        fclose(f);
        free(buf);
        fprintf(stderr, "Error: cannot read %s\n", file);
        return -1;
    }
    fclose(f);
    if (len < 12 || memcmp(buf, "RIFF", 4) || memcmp(buf + 8, "WAVE", 4)) {
        fprintf(stderr, "Error: %s is not a WAV file\n", file);
        goto out;
    }
    for (pos = 12; pos + 8 <= (size_t)len;) {
        unsigned long cl = rd32(buf + pos + 4);
        const unsigned char *c = buf + pos + 8;
        size_t avail = (size_t)len - pos - 8;
        if (!memcmp(buf + pos, "fmt ", 4) && cl >= 16 && avail >= 16) {
            fmt = rd16(c);
            chans = rd16(c + 2);
            rate = rd32(c + 4);
            bits = rd16(c + 14);
        } else if (!memcmp(buf + pos, "data", 4)) {
            data = (unsigned char *)c;
            datalen = cl < avail ? cl : avail;      /* some tools write a wrong size */
            break;
        }
        pos += 8 + cl + (cl & 1);
    }
    if (!data || (fmt != 1 && fmt != 0xFFFE) || chans < 1 || (bits != 8 && bits != 16) || rate < 4000) {
        fprintf(stderr, "Error: %s: need PCM, 8 or 16 bit, at least 4000 Hz\n", file);
        goto out;
    }
    ns = datalen / (chans * (bits / 8));
    s = malloc((ns ? ns : 1) * sizeof *s);
    if (!s)
        goto out;
    for (i = 0; i < ns; i++) {
        const unsigned char *p = data + i * chans * (bits / 8);
        s[i] = bits == 8 ? (double)p[0] : (double)(short)rd16(p);
        dc += s[i];
    }
    dc = ns ? dc / (double)ns : 0;
    for (i = 0; i < ns; i++) {
        s[i] -= dc;
        if (fabs(s[i]) > amp)
            amp = fabs(s[i]);
    }
    hyst = amp * 0.2;

    /* The edges: the zero crossings, after a swing of more than the hysteresis. */
    for (i = 1; i < ns; i++) {
        if ((s[i - 1] <= 0 && s[i] > 0) || (s[i - 1] >= 0 && s[i] < 0)) {
            double d = s[i] - s[i - 1];
            t_cross = (double)(i - 1) + (d != 0 ? -s[i - 1] / d : 0.5);
            have = 1;
        }
        if (state <= 0 && s[i] > hyst) {
            if (state < 0 && have) {
                if (ne == cap) {
                    cap = cap ? cap * 2 : 4096;
                    e = realloc(e, cap * sizeof *e);
                    if (!e)
                        goto out;
                }
                e[ne++] = t_cross;
            }
            state = 1;
        } else if (state >= 0 && s[i] < -hyst) {
            if (state > 0 && have) {
                if (ne == cap) {
                    cap = cap ? cap * 2 : 4096;
                    e = realloc(e, cap * sizeof *e);
                    if (!e)
                        goto out;
                }
                e[ne++] = t_cross;
            }
            state = -1;
        }
    }

    slot = (double)slot_ticks_of(sig->g) * (double)rate / CPU_HZ;
    /* half period of the tone for a 1 bit, in samples */
    {
        int code = sig->f & 7;
        halfx = (double)(1u << (5 + (code > 4 ? 3 : code))) * (double)rate / CPU_HZ;
    }
    thr = 1.5 * halfx;

    for (j = 0; j + 1 < ne;) {
        double t0 = e[j];
        double w_thr;
        int ok = 1, k, bit[11];
        unsigned char byte = 0;
        size_t start_slot;
        if (e[j + 1] - e[j] < thr) {            /* still a 1 tone */
            j++;
            continue;
        }
        /* slot 0 is the start bit (a 0), slots 1 to 8 the data, 9 and 10 the stop bits */
        w_thr = 0.7 * slot * 0.75 / halfx;     /* between the edge counts of a 1 and a 0 bit */
        for (k = 0; k < 11; k++) {
            double a = t0 + ((double)k + 0.15) * slot, b = t0 + ((double)k + 0.85) * slot;
            double n = (double)count_edges(e, ne, a, b);
            bit[k] = n > w_thr;
        }
        if (bit[0] != 0 || bit[9] != 1 || bit[10] != 1)
            ok = 0;
        if (!ok) {
            (*dropped)++;
            j++;
            continue;
        }
        for (k = 0; k < 8; k++)
            byte |= (unsigned char)(bit[1 + k] << k);
        start_slot = (size_t)floor(t0 / slot + 0.5);
        if (nr == rcap) {
            rcap = rcap ? rcap * 2 : 256;
            r = realloc(r, rcap * sizeof *r);
            if (!r)
                goto out;
        }
        r[nr].start = start_slot;
        if (nr && r[nr].start < prev_start + CMT_SLOTS_PER_BYTE)
            r[nr].start = prev_start + CMT_SLOTS_PER_BYTE;
        prev_start = r[nr].start;
        r[nr].data = byte;
        nr++;
        while (j < ne && e[j] < t0 + 10.6 * slot)
            j++;
    }
    *recs = r;
    *nrecs = nr;
    r = NULL;
    rc = 0;
out:
    free(r);
    free(e);
    free(s);
    free(buf);
    return rc;
}

/* ---- writing ---- */
static void put16(unsigned char *p, unsigned v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
}

static void put32(unsigned char *p, unsigned long v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
    p[2] = (unsigned char)(v >> 16);
    p[3] = (unsigned char)(v >> 24);
}

int wav_write(const char *file, long rate, const struct cmt_signal *sig,
              const struct cmt_rec *recs, size_t n, double tail_s)
{
    FILE *f = fopen(file, "wb");
    unsigned char h[44];
    unsigned d = slot_ticks_of(sig->g);
    uint64_t end_slot = n ? recs[n - 1].start + CMT_SLOTS_PER_BYTE : 0;
    uint64_t total_ticks = end_slot * d + (uint64_t)(tail_s * CPU_HZ);
    uint64_t nsamp = total_ticks * (uint64_t)rate / 1300000u;
    uint64_t i;
    size_t idx = 0;
    unsigned char *out;
    const int amp = 100;

    if (!f) {
        fprintf(stderr, "Error: cannot write %s\n", file);
        return -1;
    }
    out = malloc(nsamp ? nsamp : 1);
    if (!out) {
        fclose(f);
        return -1;
    }
    for (i = 0; i < nsamp; i++) {
        uint64_t t = i * 1300000u / (uint64_t)rate;
        uint64_t slot = t / d;
        int bit = 1, lv;
        while (idx < n && slot >= recs[idx].start + CMT_SLOTS_PER_BYTE)
            idx++;
        if (idx < n && slot >= recs[idx].start) {
            unsigned k = (unsigned)(slot - recs[idx].start);
            if (k == 0)
                bit = 0;
            else if (k <= 8)
                bit = (recs[idx].data >> (k - 1)) & 1;
        }
        lv = cmt_tone_level(sig, bit, t);
        out[i] = lv < 0 ? 128 : (unsigned char)(128 + (lv ? amp : -amp));
    }
    memcpy(h, "RIFF", 4);
    put32(h + 4, (unsigned long)(36 + nsamp));
    memcpy(h + 8, "WAVEfmt ", 8);
    put32(h + 16, 16);
    put16(h + 20, 1);
    put16(h + 22, 1);
    put32(h + 24, (unsigned long)rate);
    put32(h + 28, (unsigned long)rate);
    put16(h + 32, 1);
    put16(h + 34, 8);
    memcpy(h + 36, "data", 4);
    put32(h + 40, (unsigned long)nsamp);
    fwrite(h, 1, 44, f);
    fwrite(out, 1, (size_t)nsamp, f);
    fclose(f);
    free(out);
    return 0;
}
