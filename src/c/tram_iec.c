/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* Two VC 1541 drives for the TRAMsoft module of the emulator. This is the C twin of
   pc1500/devices/vc1541:
     seq_step()  rtl/vc_seq.vhd (and tools/vcsim.py), runs ucode/dos.uc
     iec_us()    rtl/vc_iec.vhd, the drive side of the serial bus
     card        the SD card of VC-64, kept in memory and written back to the D64 files
   The timing checks of VC-62 look at what the controller does while a drive listens. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tram_iec.h"
#include "vc_ucode.h"

#define SEQ_PER_US 13            /* 27 MHz, two clocks for each instruction */
#define CARD_BLOCK 512u
#define IMG_FIRST 2048u          /* card block of image 0 */
#define IMG_STEP 512u
#define D64_SIZE 174848u
#define CARD_SIZE ((IMG_FIRST + 2u * IMG_STEP) * CARD_BLOCK)

/* ---- the card ---- */
static unsigned char *card;
static FILE *img[2];
static unsigned lba[3];
static int card_busy, card_err;

/* ---- the sequencer ---- */
static struct {
    unsigned pc, a, p, q, c, z, n;
    unsigned stack[16], sp;
    unsigned char ram[4096], buf[512];
    unsigned drv;
} s;

/* ---- the bus ---- */
enum { IDLE, IGNORE, L_SYNC, L_ARM, L_RDY, L_EOI, L_HI, L_LO, DECODE,
       T_TURN, T_HOLD, T_IDLE, T_RDY, T_EOI1, T_EOI2, T_GAP, T_SET, T_VALID, T_ACK };
static struct {
    int st, in_atn, role, armed, eoi, rx_v, rx_e, rx_a, tx_f, tx_e, tx_d, fast, n;
    unsigned char sh, tsh;
    unsigned long t;             /* microseconds in this state */
    int atn, ck, dt;             /* the line levels as the drive sees them */
} b;

static unsigned long long now_us, atn_released_at;
static int atn_seen_released, got_byte;
static unsigned long violations;

static void violation(const char *what, unsigned long us)
{
    if (violations++ < 20)
        fprintf(stderr, "tram_iec: bus time (VC-8): %s, %lu us\n", what, us);
}

static void card_access(int write)
{
    unsigned long long o = (unsigned long long)CARD_BLOCK * (lba[0] | lba[1] << 8 | (unsigned)lba[2] << 16);
    card_busy = 1;
    card_err = 0;
    if (o + CARD_BLOCK > CARD_SIZE) {
        card_err = 1;
        return;
    }
    if (!write) {
        memcpy(s.buf, card + o, CARD_BLOCK);
        return;
    }
    memcpy(card + o, s.buf, CARD_BLOCK);
    if (o >= (unsigned long long)IMG_FIRST * CARD_BLOCK) {
        unsigned long long rel = o - (unsigned long long)IMG_FIRST * CARD_BLOCK;
        unsigned d = (unsigned)(rel / (IMG_STEP * CARD_BLOCK));
        unsigned long at = (unsigned long)(rel % (IMG_STEP * CARD_BLOCK));
        if (d < 2 && img[d] && at < D64_SIZE) {
            size_t len = D64_SIZE - at < CARD_BLOCK ? D64_SIZE - at : CARD_BLOCK;
            if (fseek(img[d], (long)at, SEEK_SET) || fwrite(s.buf, 1, len, img[d]) != len || fflush(img[d]))
                card_err = 1;
        }
    }
}

/* ---- the ports of the sequencer ---- */
static unsigned seq_in(unsigned port)
{
    unsigned v;
    int talking = b.st == T_IDLE || b.st == T_RDY || b.st == T_EOI1 || b.st == T_EOI2
               || b.st == T_GAP || b.st == T_SET || b.st == T_VALID || b.st == T_ACK;
    switch (port) {
    case 0:
        return (unsigned)(b.rx_v | b.rx_e << 1 | b.rx_a << 2 | b.tx_f << 3 | !b.atn << 4
                          | b.tx_d << 5 | talking << 6);
    case 1: return b.sh;
    case 2:
        v = (unsigned)card_busy | (unsigned)card_err << 1;
        card_busy = 0;
        return v;
    case 4:
    case 5: return 0xFF;
    default: return 0;           /* 3: no new image choice */
    }
}

static void seq_out(unsigned port, unsigned v)
{
    switch (port) {
    case 0:
        b.role = v & 3;
        if (v & 4)
            b.armed = 1;
        if (v & 8)
            b.rx_v = 0;
        break;
    case 1:
    case 2:
        b.tsh = (unsigned char)v;
        b.tx_e = port == 2;
        b.tx_f = 1;
        b.tx_d = 0;
        break;
    case 3: card_access(v != 1); break;
    case 4: case 5: case 6: lba[port - 4] = v; break;
    case 7:
        s.drv = v & 1;
        b.fast = (v >> 1) & 1;
        break;
    default: break;              /* 8: lamps, 9: image choice used */
    }
}

static unsigned char *loc(unsigned x)
{
    x &= 0x1FFF;
    if (x & 0x1000)
        return &s.buf[x & 511];
    return &s.ram[(x & 0x7FF) | (x & 0x800 ? 0 : s.drv << 11)];
}

static unsigned char *direct(unsigned d)
{
    return loc(d < 128 ? 0xF00 + d : 0x600 + d - 128);
}

static void seq_step(void)
{
    unsigned ir = s.pc % 8192 < VC_UCODE_WORDS ? vc_ucode[s.pc % 8192] : 0x4000;
    unsigned t = ir >> 13, d = ir & 255, a;
    int set_a = 0;
    s.pc = (s.pc + 1) & 0x1FFF;
    if (t < 2) {
        unsigned f = ir >> 10 & 15, m = ir >> 8 & 3, v = d;
        unsigned char *mem = NULL;
        if (m) {
            mem = m == 1 ? direct(d) : loc((m == 2 ? s.p : s.q) + d);
            v = *mem;
        }
        a = s.a;
        switch (f) {
        case 0: a = v; break;
        case 1: case 2:
            a += v + (f == 2 ? s.c : 0);
            s.c = a >> 8 & 1;
            a &= 255;
            break;
        case 3: case 4: case 5:
            a += (v ^ 255) + (f == 4 ? s.c : 1);
            s.c = a >> 8 & 1;
            a &= 255;
            break;
        case 6: case 9: a &= v; break;
        case 7: a |= v; break;
        case 8: a ^= v; break;
        case 10: if (mem) *mem = (unsigned char)a; return;
        case 11: if (mem) *mem = 0; return;
        case 12: case 13:
            v = (v + (f == 12 ? 1 : 255)) & 255;
            if (mem) *mem = (unsigned char)v;
            s.z = v == 0;
            s.n = v >> 7;
            return;
        default: return;
        }
        s.z = a == 0;
        s.n = a >> 7;
        if (f != 5 && f != 9)
            s.a = a;
    } else if (t == 6) {
        unsigned k = ir >> 11 & 3, flag = k == 0 ? s.z : k == 1 ? s.c : s.n;
        if (flag != (ir >> 10 & 1))
            s.pc = (s.pc + ((ir & 1023) ^ 512) - 512) & 0x1FFF;
    } else if (t == 3) {
        s.p = ir & 0x1FFF;
    } else if (t == 4) {
        s.pc = ir & 0x1FFF;
    } else if (t == 5) {
        s.stack[s.sp++ & 15] = s.pc;
        s.pc = ir & 0x1FFF;
    } else {
        unsigned op = ir >> 8 & 31;
        int sd = d > 127 ? (int)d - 256 : (int)d;
        unsigned char *m, *j;
        unsigned v;
        a = 0;
        switch (op) {
        case 0: s.pc = s.stack[--s.sp & 15]; break;
        case 1: s.p = (s.p + (unsigned)sd) & 0x1FFF; break;
        case 2: s.q = (s.q + (unsigned)sd) & 0x1FFF; break;
        case 3: case 4: case 5: case 6:
            m = direct(d);
            j = direct(d | 1);
            if (op == 3)
                s.p = *m | (*j & 31u) << 8;
            else if (op == 4)
                s.q = *m | (*j & 31u) << 8;
            else {
                v = op == 5 ? s.p : s.q;
                *m = (unsigned char)v;
                *j = (unsigned char)(v >> 8);
            }
            break;
        case 7: s.p = (d & 31) << 8 | s.a; break;
        case 8: s.q = (d & 31) << 8 | s.a; break;
        case 9: s.q = s.p; break;
        case 10: v = s.p; s.p = s.q; s.q = v; break;
        case 11:
            a = s.p % 8192 < VC_UCODE_WORDS ? vc_ucode[s.p % 8192] & 255 : 0;
            s.p = (s.p + 1) & 0x1FFF;
            set_a = 1;
            break;
        case 12: s.pc = s.p; break;
        case 13: s.p = (s.p % 8192 < VC_UCODE_WORDS ? vc_ucode[s.p % 8192] : 0x4000) & 0x1FFF; break;
        case 14: a = s.a << 1 | s.c; s.c = a >> 8 & 1; a &= 255; set_a = 1; break;
        case 15: a = s.a >> 1 | s.c << 7; s.c = s.a & 1; set_a = 1; break;
        case 16: s.c = s.a >> 7; a = s.a << 1 & 255; set_a = 1; break;
        case 17: a = s.a >> 1; s.c = s.a & 1; set_a = 1; break;
        case 18: a = (s.a << 4 & 255) | s.a >> 4; set_a = 1; break;
        case 19: a = seq_in(d & 15); set_a = 1; break;
        case 20: seq_out(d & 15, s.a); break;
        case 21: s.c = 1; break;
        case 22: s.c = 0; break;
        case 23: a = s.p & 255; set_a = 1; break;
        case 24: a = s.q & 255; set_a = 1; break;
        case 25: s.p = (s.p + s.a) & 0x1FFF; break;
        case 26: s.q = (s.q + s.a) & 0x1FFF; break;
        case 27: s.sp = 0; break;
        default: break;
        }
        if (set_a) {
            s.a = a;
            s.z = a == 0;
            s.n = a >> 7;
        }
    }
}

/* One microsecond of vc_iec.vhd, with the line levels of this microsecond. */
static void iec_us(int atn, int ck, int dt)
{
    int nx = b.st;
    unsigned long bit_t = b.fast ? 30 : 74;
    unsigned long t = b.t;
    int ck_edge = ck != b.ck;

    b.atn = atn;
    b.ck = ck;
    b.dt = dt;
    switch (b.st) {
    case L_SYNC:
        if (!ck) nx = L_ARM;
        break;
    case L_ARM:
        b.eoi = 0;
        b.n = 0;
        if (b.in_atn && !b.rx_v && b.role == 3 && t >= 60) {
            nx = IGNORE;
        } else if (!b.in_atn && !b.rx_v && b.role != 1) {
            nx = IDLE;
        } else {
            if (ck && ck_edge && got_byte && t < 100)
                violation("less than 100 us between two bytes (Tbb)", t);
            if (ck && b.armed && !b.rx_v) nx = L_RDY;
        }
        break;
    case L_RDY:
        if (!ck) nx = L_HI;
        else if (t == 256 && !b.eoi) nx = L_EOI;
        break;
    case L_EOI:
        b.eoi = 1;
        if (t == 61) nx = L_RDY;
        break;
    case L_HI:
        if (ck) {
            if (t < 20) violation("bit set-up under 20 us (Ts)", t);
            b.sh = (unsigned char)((dt << 7) | b.sh >> 1);
            nx = L_LO;
        }
        break;
    case L_LO:
        if (!ck) {
            if (t < 20) violation("bit valid under 20 us (Tv)", t);
            b.n++;
            nx = L_HI;
            if (b.n == 8) {
                nx = L_ARM;
                b.rx_v = 1;
                b.rx_e = b.eoi;
                b.rx_a = b.in_atn;
                b.armed = 0;
                got_byte = 1;
            }
        }
        break;
    case DECODE:
        if (!b.rx_v)
            nx = b.role == 1 ? L_SYNC : b.role == 2 ? T_TURN : IDLE;
        break;
    case T_TURN:
        if (ck) nx = T_HOLD;
        break;
    case T_HOLD:
        if (t == 81) nx = T_IDLE;
        break;
    case T_IDLE:
        b.n = 0;
        if (b.role != 2) nx = IDLE;
        else if (b.tx_f && t >= 101) nx = T_RDY;
        break;
    case T_RDY:
        if (dt && t >= 2) nx = b.tx_e ? T_EOI1 : T_GAP;
        break;
    case T_EOI1:
        if (!dt) nx = T_EOI2;
        break;
    case T_EOI2:
        if (dt) nx = T_GAP;
        break;
    case T_GAP:
        if (t == 41) nx = T_SET;
        break;
    case T_SET:
        if (t == bit_t) nx = T_VALID;
        break;
    case T_VALID:
        if (t == bit_t) {
            b.tsh >>= 1;
            if (++b.n == 8) nx = T_ACK;
            else nx = T_SET;
        }
        break;
    case T_ACK:
        if (t >= 4 && !dt) {
            b.tx_f = 0;
            nx = T_IDLE;
        }
        if (t == 1001) violation("no confirmation of a byte within 1000 us (Tf)", t);
        break;
    default:
        break;
    }

    /* ATN has priority over all states */
    if (!atn && !b.in_atn) {
        if (atn_seen_released && now_us - atn_released_at < 50)
            violation("ATN low again within 50 us (VC-66)", (unsigned long)(now_us - atn_released_at));
        b.in_atn = 1;
        nx = L_SYNC;
        b.eoi = 0;
        b.n = 0;
        got_byte = 0;
        if (b.role == 3) b.role = 0;
        if (b.tx_f) { b.tx_f = 0; b.tx_d = 1; }
    } else if (b.in_atn && b.tx_f) {
        b.tx_f = 0;
        b.tx_d = 1;
    }
    if (atn && b.in_atn) {
        b.in_atn = 0;
        atn_released_at = now_us;
        atn_seen_released = 1;
        got_byte = 0;
        nx = b.st == IGNORE ? IDLE : DECODE;
    }

    if (nx != b.st) b.t = 0;
    else if (b.t < 100000) b.t++;
    b.st = nx;
}

/* The drive pulls of this state. */
static unsigned pulls(int atn)
{
    unsigned v = 0;
    if (b.st == L_SYNC || b.st == L_ARM || b.st == L_EOI || b.st == DECODE || b.st == T_TURN
        || ((b.st == T_SET || b.st == T_VALID) && !(b.tsh & 1))
        || (!atn && !b.in_atn))          /* the gate of VC-5 */
        v |= IEC_DATA;
    if (b.st == T_HOLD || b.st == T_IDLE || b.st == T_SET || b.st == T_ACK)
        v |= IEC_CLK;
    return v;
}

unsigned tram_iec_us(unsigned host)
{
    int i, atn = !(host & IEC_ATN);
    unsigned low = host | pulls(atn);
    if (!card)
        return (host & (IEC_ATN | IEC_CLK | IEC_DATA)) ^ 7u;
    now_us++;
    for (i = 0; i < SEQ_PER_US; i++)
        seq_step();
    iec_us(atn, !(low & IEC_CLK), !(low & IEC_DATA));
    low = host | pulls(atn);
    return (low & 7u) ^ 7u;
}

unsigned long tram_iec_violations(void)
{
    return violations;
}

void tram_iec_reset(void)
{
    memset(&b, 0, sizeof b);
    b.atn = b.ck = b.dt = 1;
    s.pc = s.a = s.p = s.q = s.c = s.z = s.n = s.sp = s.drv = 0;
    card_busy = card_err = 0;
    atn_seen_released = got_byte = 0;
}

static int load_image(int d, const char *name)
{
    img[d] = fopen(name, "r+b");
    if (!img[d]) {
        fprintf(stderr, "Error: cannot open the disk image %s\n", name);
        return -1;
    }
    if (fread(card + (IMG_FIRST + (unsigned)d * IMG_STEP) * (size_t)CARD_BLOCK, 1, D64_SIZE, img[d]) != D64_SIZE
        || fgetc(img[d]) != EOF) {
        fprintf(stderr, "Error: %s must be a D64 image of %u bytes\n", name, D64_SIZE);
        return -1;
    }
    return 0;
}

int tram_iec_open(const char *d64_8, const char *d64_9)
{
    if (!VC_UCODE_WORDS) {
        fprintf(stderr, "Error: this emulator has no drive microprogram (build with ../pc1500 present)\n");
        return -1;
    }
    card = calloc(1, CARD_SIZE);
    if (!card)
        return -1;
    memcpy(card, "VC1541SD", 8);
    card[8] = 1;
    card[9] = 2;                          /* images */
    card[10] = d64_8 ? 0 : 0xFF;
    card[11] = d64_9 ? 1 : 0xFF;
    card[256] = d64_8 ? 1 : 0;
    card[257] = d64_9 ? 1 : 0;
    if ((d64_8 && load_image(0, d64_8) < 0) || (d64_9 && load_image(1, d64_9) < 0))
        return -1;
    memset(s.ram, 0, sizeof s.ram);
    tram_iec_reset();
    violations = 0;
    return 0;
}

void tram_iec_close(void)
{
    int d;
    for (d = 0; d < 2; d++)
        if (img[d]) {
            fclose(img[d]);
            img[d] = NULL;
        }
    free(card);
    card = NULL;
}
