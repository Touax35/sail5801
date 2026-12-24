/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* The TRAMsoft Parallel/Floppy Interface, built like the CE-150 and the CE-158:
   an LH5811, a ROM, and a glue block. See SPECIFICATION.md of the TRAMsoft folder,
   section 4, and tram5801/docs/phase0.md.

   Address map:
     ME0 8000H-9FFFH  8 KB ROM while the CPU flip-flop PV is clear (decided in the Sail bus)
     ME1 9000H-900FH  LH5811 (the register numbers are the RS numbers), repeated through 97FFH
     ME1 9010H-9013H  TRAMCTL, repeated: 9010H CRA, 9011H CRB, 9012H LVL, 9013H RST
     ME1 9800H-9FFFH  2 KB RAM

   LH5811 here: the ports PA and PB with their direction and output registers, OPC, G, MSK
   and IF. A read of OPA or OPB gives the pin values (as LH5810.vhd does), and the pin
   values of input bits are loaded into the output register. The timer, the serial port and
   the wait control are not modelled.

   TRAMCTL is the CA and CB half of an R65C21, with these differences (section 4.2 of the
   specification). Bit 7 and bit 6 of the control register are the flags of line 1 and line 2.
   Bit 0 (line 1) and bit 3 (line 2 as an input) mean "show the flag", and there is no
   interrupt. The flip-flops follow the edges always. A read or a write of the data register
   clears both flags of the port. The strobe on CA2 follows a read of OPA, and the strobe on
   CB2 follows a write of OPB.

   Far ends: a CENTRONICS printer on port B (--tram-print), a script of pin levels
   (--tram-pins), and two VC 1541 drives on port A (--tram-d64, tram_iec.c): PA0 pulls
   ATN low, PA1 pulls CLK low, PA2 pulls DATA low, a 1 on PA6 or PA7 means that CLK or
   DATA is low. */

#define _XOPEN_SOURCE 600
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cpu_rts.h"
#include "tram.h"
#include "tram_iec.h"

#define ROM_SIZE 0x2000u
#define RAM_SIZE 0x0800u
#define TRAM_ROM_DEFAULT "../tram5801/build/tram.rom"
#define RESET_DELAY 13000u      /* 10 ms of the 1.3 MHz clock (HW-16) */

/* LH5811 registers, the names are the RS numbers. */
enum { R_OPC = 8, R_G = 9, R_MSK = 10, R_IF = 11, R_DDA = 12, R_DDB = 13, R_OPA = 14, R_OPB = 15 };
/* The control lines. */
enum { CA1, CA2, CB1, CB2 };

static unsigned char rom[ROM_SIZE];
static unsigned char ram[RAM_SIZE];
static unsigned char reg[16];

static unsigned char cr[2];             /* control registers A and B, bits 5 to 0 */
static int flag[4];                     /* the flip-flops of CA1, CA2, CB1, CB2 */
static int ext[4];                      /* levels that the outside drives: CA1, CA2, CB1, CB2 */
static int out_lvl[2] = {1, 1};         /* the level that CA2 and CB2 drive as outputs */
static int pulse_end[2];                /* a strobe on CA2 / CB2 ends at the next tick */
static unsigned char ext_pa, ext_pb;    /* levels that the outside drives on the data lines */

static int rom_trace;                   /* TRAM_TRACE_ROM=1 in the environment: trace ROM reads too */
static uint64_t now;
static uint64_t reset_at;
static FILE *trace;
static int tracing;

/* ---- the printer on port B ---- */
static FILE *prn;
static unsigned long prn_busy;
static int prn_ack;
static uint64_t prn_until;              /* the printer is busy until this cycle */
static int prn_on;

/* ---- the drives on port A ---- */
static int iec_on;
static unsigned iec_part;               /* tenths of a CPU cycle: 13 make 1 us at 1.3 MHz */

/* ---- the pin script: "CYCLE NAME LEVEL" for each event ---- */
struct ev { uint64_t at; int pin; int lvl; };
static struct ev *evs;
static size_t nev, iev;
static int relative;                    /* script times count from the first access of the module */
static int origin_set;
static int origin_addr;                 /* with an address: the first write to it starts the script */
static uint64_t origin;

static const char *line_names[4] = {"CA1", "CA2", "CB1", "CB2"};

static int is_input_c2(int port)
{
    return !(cr[port] & 0x20);
}

/* The level of a control line as the pin shows it. */
static int level(int line)
{
    switch (line) {
    case CA1: return ext[CA1];
    case CB1: return prn_on ? (prn_ack ? now >= prn_until : now < prn_until) : ext[CB1];
    case CA2: return is_input_c2(0) ? ext[CA2] : out_lvl[0] && !pulse_end[0];
    default:  return is_input_c2(1) ? ext[CB2] : out_lvl[1] && !pulse_end[1];
    }
}

/* An edge on a line that the outside drives. */
static void edge(int line, int from, int to)
{
    int port = line >> 1;
    int second = line & 1;
    int positive;
    if (from == to)
        return;
    if (second) {
        if (!is_input_c2(port))
            return;
        positive = (cr[port] >> 4) & 1;
    } else {
        positive = (cr[port] >> 1) & 1;
    }
    if ((to && positive) || (!to && !positive))
        flag[line] = 1;
}

static void set_ext(int line, int lvl)
{
    int before = level(line);
    ext[line] = lvl;
    edge(line, before, level(line));
}

static void trace_f(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#include <stdarg.h>
static void trace_f(const char *fmt, ...)
{
    va_list ap;
    if (!tracing)
        return;
    va_start(ap, fmt);
    vfprintf(trace, fmt, ap);
    va_end(ap);
    fflush(trace);
}

/* The flag as software sees it: hidden when the line is disabled (HW-7, C12). */
static int visible(int port, int second)
{
    int line = port * 2 + second;
    if (!second)
        return flag[line] && (cr[port] & 0x01);
    return flag[line] && is_input_c2(port) && (cr[port] & 0x08);
}

static unsigned char ctl_read(int r)
{
    switch (r & 3) {
    case 0:
    case 1: {
        int p = r & 1;
        return (unsigned char)((visible(p, 0) << 7) | (visible(p, 1) << 6) | cr[p]);
    }
    case 2:
        return (unsigned char)(level(CA1) | level(CA2) << 1 | level(CB1) << 2 | level(CB2) << 3);
    default:
        return (unsigned char)(now >= reset_at ? 1 : 0);
    }
}

static void ctl_write(int r, unsigned char v)
{
    int p = r & 1;
    switch (r & 3) {
    case 0:
    case 1:
        cr[p] = v & 0x3F;
        if (cr[p] & 0x20) {
            /* output mode: 111 high, 110 low, 101 and 100 start high */
            out_lvl[p] = ((cr[p] >> 3) & 7) == 6 ? 0 : 1;
            pulse_end[p] = 0;
            flag[p * 2 + 1] = 0;
        }
        break;
    default:
        break;   /* RST: a printer reset pulse, nothing listens */
    }
}

/* A strobe after a read of OPA (CA2) or a write of OPB (CB2). */
static void strobe(int p)
{
    int mode = (cr[p] >> 3) & 7;
    if (!(cr[p] & 0x20))
        return;
    if (mode == 5) {            /* pulse: low for one cycle */
        pulse_end[p] = 1;
    } else if (mode == 4) {     /* handshake: low until the active edge of line 1 */
        out_lvl[p] = 0;
    }
}

/* The CENTRONICS printer takes the byte that port B drives when STROBE (CB2) goes low. */
static void printer_strobe(void)
{
    unsigned char b = (unsigned char)((reg[R_OPB] & reg[R_DDB]) | (ext_pb & ~reg[R_DDB]));
    if (!prn_on)
        return;
    fputc(b, prn);
    fflush(prn);
    prn_until = now + prn_busy;
    trace_f("printer byte %02X\n", b);
}

static unsigned char pin_a(void)
{
    return (unsigned char)((reg[R_OPA] & reg[R_DDA]) | (ext_pa & ~reg[R_DDA]));
}

static unsigned char pin_b(void)
{
    return (unsigned char)((reg[R_OPB] & reg[R_DDB]) | (ext_pb & ~reg[R_DDB]));
}

static void clear_flags(int p)
{
    flag[p * 2] = 0;
    flag[p * 2 + 1] = 0;
}

static unsigned char lh_read(int rs)
{
    unsigned char v;
    switch (rs) {
    case R_MSK: return (unsigned char)((pin_b() & 0x80 ? 0x20 : 0x00) | (reg[R_MSK] & 0x0F));
    case R_IF:  return reg[R_IF] & 0x0F;
    case R_OPA:
        v = pin_a();
        reg[R_OPA] = (unsigned char)((reg[R_OPA] & reg[R_DDA]) | (v & ~reg[R_DDA]));
        clear_flags(0);
        strobe(0);
        return v;
    case R_OPB:
        v = pin_b();
        reg[R_OPB] = (unsigned char)((reg[R_OPB] & reg[R_DDB]) | (v & ~reg[R_DDB]));
        clear_flags(1);
        return v;
    case R_OPC: case R_G: case R_DDA: case R_DDB:
        return reg[rs];
    default:
        return 0;
    }
}

static void lh_write(int rs, unsigned char v)
{
    switch (rs) {
    case R_MSK: reg[R_MSK] = v & 0x0F; break;
    case R_IF:  reg[R_IF] = (unsigned char)((reg[R_IF] & 0x0C) | (v & 0x03)); break;
    case R_OPA:
        reg[R_OPA] = v;
        clear_flags(0);
        break;
    case R_OPB:
        reg[R_OPB] = v;
        clear_flags(1);
        if (cr[1] & 0x20) {
            int low = ((cr[1] >> 3) & 7) == 5 || ((cr[1] >> 3) & 7) == 4;
            strobe(1);
            if (low)
                printer_strobe();
        }
        break;
    default:
        reg[rs] = v;
        break;
    }
}

/* A handshake ends on the active edge of line 1, a pulse ends at the next tick. */
static void handshake_end(int p)
{
    if (((cr[p] >> 3) & 7) == 4 && (cr[p] & 0x20) && flag[p * 2])
        out_lvl[p] = 1;
}

static void first_access(unsigned a, int is_write)
{
    if (origin_addr && !(is_write && a == (unsigned)origin_addr))
        return;
    if (relative && !origin_set) {
        origin_set = 1;
        origin = now;
    }
}

uint64_t tram_read_c(uint64_t me, uint64_t addr)
{
    unsigned a = (unsigned)(addr & 0xFFFF);
    unsigned char v;
    if ((me & 1) == 0) {
        v = rom[a & (ROM_SIZE - 1)];
        if (rom_trace)
            trace_f("M %04X = %02X\n", a, v);
        return v;
    }
    first_access(a, 0);
    if (a >= 0x9800)
        v = ram[a & (RAM_SIZE - 1)];
    else if (a & 0x10)
        v = ctl_read((int)(a & 3));
    else
        v = lh_read((int)(a & 0x0F));
    trace_f("R %04X = %02X\n", a, v);
    return v;
}

unit tram_write_c(uint64_t addr, uint64_t byte)
{
    unsigned a = (unsigned)(addr & 0xFFFF);
    unsigned char v = (unsigned char)byte;
    first_access(a, 1);
    trace_f("W %04X = %02X\n", a, v);
    if (a >= 0x9800)
        ram[a & (RAM_SIZE - 1)] = v;
    else if (a & 0x10)
        ctl_write((int)(a & 3), v);
    else
        lh_write((int)(a & 0x0F), v);
    return UNIT;
}

/* ---- pin script ---- */
static int pin_number(const char *s)
{
    int i;
    for (i = 0; i < 4; i++)
        if (!strcmp(s, line_names[i]))
            return 100 + i;
    if ((s[0] == 'P') && (s[1] == 'A' || s[1] == 'B') && s[2] >= '0' && s[2] <= '7' && !s[3])
        return (s[1] == 'A' ? 0 : 8) + (s[2] - '0');
    return -1;
}

static int load_pins(const char *name)
{
    FILE *f = fopen(name, "r");
    char pin[16];
    unsigned long long at;
    int lvl;
    char line[128];
    if (!f) {
        fprintf(stderr, "Error: cannot open the pin script %s\n", name);
        return -1;
    }
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n')
            continue;
        if (!strncmp(line, "RELATIVE", 8)) {
            relative = 1;
            origin_addr = (int)strtol(line + 8, NULL, 16);   /* no address: the first access */
            continue;
        }
        if (sscanf(line, "%llu %15s %d", &at, pin, &lvl) != 3 || pin_number(pin) < 0) {
            fprintf(stderr, "Error: bad line in the pin script %s: %s", name, line);
            fclose(f);
            return -1;
        }
        evs = realloc(evs, (nev + 1) * sizeof *evs);
        evs[nev].at = at;
        evs[nev].pin = pin_number(pin);
        evs[nev].lvl = lvl ? 1 : 0;
        nev++;
    }
    fclose(f);
    return 0;
}

static void apply_ev(const struct ev *e)
{
    if (e->pin >= 100) {
        set_ext(e->pin - 100, e->lvl);
    } else if (e->pin < 8) {
        ext_pa = (unsigned char)((ext_pa & ~(1 << e->pin)) | (e->lvl << e->pin));
    } else {
        ext_pb = (unsigned char)((ext_pb & ~(1 << (e->pin - 8))) | (e->lvl << (e->pin - 8)));
    }
}

unit tram_tick_c(uint64_t cycles)
{
    int p;
    int cb1_before = level(CB1);
    now += cycles;
    for (p = 0; p < 2; p++)
        if (pulse_end[p])
            pulse_end[p] = 0;
    while (iev < nev && (!relative || origin_set) && evs[iev].at + (relative ? origin : 0) <= now)
        apply_ev(&evs[iev++]);
    if (prn_on)
        edge(CB1, cb1_before, level(CB1));
    handshake_end(0);
    handshake_end(1);
    if (iec_on) {
        unsigned host = (unsigned)(reg[R_OPA] & reg[R_DDA]) & (IEC_ATN | IEC_CLK | IEC_DATA);
        unsigned lines = 7;
        iec_part += (unsigned)cycles * 10;
        if (iec_part < 13)
            return UNIT;
        for (; iec_part >= 13; iec_part -= 13)
            lines = tram_iec_us(host);
        ext_pa = (unsigned char)((ext_pa & 0x3F) | (lines & IEC_CLK ? 0 : 0x40) | (lines & IEC_DATA ? 0 : 0x80));
    }
    return UNIT;
}

unit tram_reset_c(uint64_t u)
{
    (void) u;
    memset(reg, 0, sizeof reg);
    cr[0] = cr[1] = 0;
    memset(flag, 0, sizeof flag);
    origin_set = 0;
    out_lvl[0] = out_lvl[1] = 1;
    pulse_end[0] = pulse_end[1] = 0;
    reset_at = now + RESET_DELAY;
    if (iec_on)
        tram_iec_reset();       /* RS1 is the RESET line of the drives */
    return UNIT;
}

int tram_open(const struct tram_options *opt)
{
    const char *rn = opt->rom ? opt->rom : TRAM_ROM_DEFAULT;
    FILE *f = fopen(rn, "rb");
    if (!f) {
        fprintf(stderr, "Error: cannot open the TRAM ROM %s (make in tram5801)\n", rn);
        return -1;
    }
    if (fread(rom, 1, ROM_SIZE, f) != ROM_SIZE || fgetc(f) != EOF) {
        fprintf(stderr, "Error: the TRAM ROM %s must be %u bytes\n", rn, ROM_SIZE);
        fclose(f);
        return -1;
    }
    fclose(f);
    if (opt->print_file) {
        prn = strcmp(opt->print_file, "-") ? fopen(opt->print_file, "wb") : stdout;
        if (!prn) {
            fprintf(stderr, "Error: cannot write %s\n", opt->print_file);
            return -1;
        }
        prn_on = 1;
        prn_busy = opt->busy ? opt->busy : 2600;
        prn_ack = opt->ack;
        prn_until = 0;
    }
    if (opt->d64[0] || opt->d64[1]) {
        if (tram_iec_open(opt->d64[0], opt->d64[1]) < 0)
            return -1;
        iec_on = 1;
    }
    if (opt->pins_file && load_pins(opt->pins_file) < 0)
        return -1;
    if (opt->trace) {
        trace = strcmp(opt->trace, "-") ? fopen(opt->trace, "w") : stderr;
        tracing = trace != NULL;
        rom_trace = getenv("TRAM_TRACE_ROM") != NULL;
    }
    tram_reset_c(0);
    reset_at = 0;
    return 0;
}

void tram_close(void)
{
    if (iec_on)
        tram_iec_close();
    iec_on = 0;
    if (prn && prn != stdout)
        fclose(prn);
    prn = NULL;
    if (trace && trace != stderr)
        fclose(trace);
    trace = NULL;
    tracing = 0;
    free(evs);
    evs = NULL;
    nev = iev = 0;
}
