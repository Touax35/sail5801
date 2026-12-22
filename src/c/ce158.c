/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* The Sharp CE-158 for the standalone PC-1500 emulator.

   Address map of the CE-158 (Sharp service manual, and
   pc1500/devices/ce158/doc/CE158_connections.md):
     ME0 8000H-9FFFH  8 KB ROM while the CPU flip-flop PV is set. The ROM
                      image has two banks: PU=0 is bytes 0000H-1FFFH of the
                      file, PU=1 is bytes 2000H-3FFFH.
     ME1 D000H-D1FFH  LH5811 (16 registers, mirrored)
     ME1 D200H-D3FFH  CDP1854A UART (4 addresses, mirrored)
     ME1 DE00H        interrupt identification

   What is modelled:
     - The ROM banks.
     - The UART data and status registers. A byte that the CPU writes
       goes to the host at once. A byte that the host sends arrives one
       character time after the one before (--serial-baud, 1200 by
       default), and never before the CPU has read the one before. SETCOM
       does not change that speed.
     - Port A and B of the LH5811 read back their output bits. The
       handshake lines CTS, CD, DSR and low battery read as good and
       the baud select inputs PA6 and PA7 read 1.
   What is not modelled:
     - The LH5811 timer and its serial port, the printer port, and the
       interrupts of the UART. The CE-158 ROM polls, so they are not
       needed for SETCOM, SETDEV, TERMINAL, CLOAD M, CSAVE M and
       PRINT#. */

#define _XOPEN_SOURCE 600
#define _DARWIN_C_SOURCE
#define _DEFAULT_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#include "cpu_rts.h"
#include "ce158.h"

#define ROM_SIZE 0x4000u
#define BANK_SIZE 0x2000u
#define RX_MAX 65536u
#define CE158_CPU_HZ 1300000L

/* The dumps of the two banks of the original ROM. */
#ifndef CE158_ROM_LOW_DEFAULT
#define CE158_ROM_LOW_DEFAULT "../lhconf/rom/ce158/CE-158_ROM_SPV_RPU_LOW.bin"
#endif
#ifndef CE158_ROM_HIGH_DEFAULT
#define CE158_ROM_HIGH_DEFAULT "../lhconf/rom/ce158/CE-158_ROM_SPV_SPU_HIGH.bin"
#endif

static unsigned char rom[ROM_SIZE];
static unsigned char lh5811[16];

/* Bytes for the CE-158 to receive: first the file, then the host link. */
static unsigned char *rx_file;
static size_t rx_file_len, rx_file_pos;
static int rx_file_held;
/* CPU cycles of one received character: 10 bits at 1200 baud by default. */
static long rx_char_cycles = CE158_CPU_HZ * 10 / 1200;
static unsigned char rx_fifo[RX_MAX];
static size_t rx_head, rx_tail;

static int link_fd = -1;       /* pseudo-terminal master, or -1 */
static int slave_fd = -1;      /* kept open so that the master never sees EIO */
static int out_fd = -1;        /* file or stdout, or -1 */
static const char *link_name;
static unsigned long tx_count, tx_stop;

static int load_whole(const char *name, unsigned char **buf, size_t *len)
{
    FILE *f = fopen(name, "rb");
    long n;
    if (!f)
        return -1;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    *buf = malloc(n > 0 ? (size_t)n : 1);
    if (!*buf || fread(*buf, 1, (size_t)n, f) != (size_t)n) {
        fclose(f);
        return -1;
    }
    fclose(f);
    *len = (size_t)n;
    return 0;
}

static int open_pty(const char *link)
{
    struct termios t;
    char *name;

    link_fd = posix_openpt(O_RDWR | O_NOCTTY);
    if (link_fd < 0 || grantpt(link_fd) < 0 || unlockpt(link_fd) < 0)
        return -1;
    name = ptsname(link_fd);
    if (!name)
        return -1;
    slave_fd = open(name, O_RDWR | O_NOCTTY);
    if (slave_fd < 0)
        return -1;
    if (tcgetattr(slave_fd, &t) == 0) {
        cfmakeraw(&t);
        tcsetattr(slave_fd, TCSANOW, &t);
    }
    fcntl(link_fd, F_SETFL, fcntl(link_fd, F_GETFL) | O_NONBLOCK);
    if (link && *link) {
        unlink(link);
        if (symlink(name, link) < 0) {
            fprintf(stderr, "Warning: cannot link %s to %s\n", link, name);
        } else {
            link_name = link;
        }
    }
    fprintf(stderr, "Info: CE-158 serial line on %s%s%s\n", name,
            link_name ? ", also " : "", link_name ? link_name : "");
    return 0;
}

/* Reads exactly size bytes of the file name into dst. The file must have
   that size. Returns 0, or -1 with a message on stderr. */
static int load_rom(const char *name, unsigned char *dst, size_t size)
{
    FILE *f = fopen(name, "rb");
    if (!f) {
        fprintf(stderr, "Error: cannot open the CE-158 ROM %s (see lhconf/rom/fetch.sh)\n", name);
        return -1;
    }
    if (fread(dst, 1, size, f) != size || fgetc(f) != EOF) {
        fprintf(stderr, "Error: the CE-158 ROM %s must be %zu bytes\n", name, size);
        fclose(f);
        return -1;
    }
    fclose(f);
    return 0;
}

int ce158_open(const struct ce158_options *opt)
{
    if (opt->rom) {
        if (opt->rom_low || opt->rom_high) {
            fprintf(stderr, "Error: give either --ce158-rom or the two bank files, not both\n");
            return -1;
        }
        if (load_rom(opt->rom, rom, ROM_SIZE) < 0)
            return -1;
    } else {
        if (load_rom(opt->rom_low ? opt->rom_low : CE158_ROM_LOW_DEFAULT, rom, BANK_SIZE) < 0 ||
            load_rom(opt->rom_high ? opt->rom_high : CE158_ROM_HIGH_DEFAULT, rom + BANK_SIZE,
                     BANK_SIZE) < 0)
            return -1;
    }
    tx_stop = opt->stop_after;
    if (opt->baud > 0)
        rx_char_cycles = CE158_CPU_HZ * 10 / opt->baud;
    if (opt->in_file && load_whole(opt->in_file, &rx_file, &rx_file_len) < 0) {
        fprintf(stderr, "Error: cannot read %s\n", opt->in_file);
        return -1;
    }
    if (opt->out_file) {
        out_fd = strcmp(opt->out_file, "-") == 0
                     ? STDOUT_FILENO
                     : open(opt->out_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (out_fd < 0) {
            fprintf(stderr, "Error: cannot write %s\n", opt->out_file);
            return -1;
        }
    }
    if (opt->use_pty && open_pty(opt->pty_link) < 0) {
        fprintf(stderr, "Error: cannot open a pseudo-terminal\n");
        return -1;
    }
    return 0;
}

void ce158_close(void)
{
    if (out_fd > STDOUT_FILENO)
        close(out_fd);
    out_fd = -1;
    if (link_name) {
        unlink(link_name);
        link_name = NULL;
    }
}

/* True if a received byte is waiting. Takes bytes from the file, then
   from the host link. */
void ce158_hold_in(void)
{
    rx_file_held = 1;
}

void ce158_release_in(void)
{
    rx_file_held = 0;
}

/* True if the host has a byte to send: first the file, then the link. */
static int src_ready(void)
{
    if (rx_head != rx_tail || (!rx_file_held && rx_file_pos < rx_file_len))
        return 1;
    if (link_fd >= 0) {
        ssize_t n = read(link_fd, rx_fifo, sizeof rx_fifo);
        if (n > 0) {
            rx_head = 0;
            rx_tail = (size_t)n;
            return 1;
        }
    }
    return 0;
}

static unsigned char src_take(void)
{
    if (rx_head != rx_tail)
        return rx_fifo[rx_head++];
    return rx_file[rx_file_pos++];
}

/* The UART receive holding register. A byte from the host arrives one
   character time (10 bits) after the one before, and only when the CPU
   has read the one before: the host never overruns the UART. The ROM reads
   the data register while it waits, to drop old bytes, so a byte that is
   there at once would be lost. */
static unsigned char rx_hold;
static int rx_da;
static long rx_wait;            /* CPU cycles before the next byte may arrive */

unit ce158_tick_c(uint64_t cycles)
{
    if (rx_wait > 0)
        rx_wait -= (long)cycles;
    if (!rx_da && rx_wait <= 0 && src_ready()) {
        rx_hold = src_take();
        rx_da = 1;
        rx_wait = rx_char_cycles;
    }
    return UNIT;
}

static void tx_put(unsigned char c)
{
    ssize_t n;
    if (link_fd >= 0) {
        do
            n = write(link_fd, &c, 1);
        while (n < 0 && errno == EAGAIN);
    }
    if (out_fd >= 0)
        n = write(out_fd, &c, 1);
    (void)n;
    if (tx_stop && ++tx_count >= tx_stop) {
        ce158_close();
        exit(0);
    }
}

static uint64_t ce158_read(uint64_t pu, uint64_t me, uint64_t addr);

static int trace = -1;

uint64_t ce158_read_c(uint64_t pu, uint64_t me, uint64_t addr)
{
    uint64_t v = ce158_read(pu, me, addr);
    if (trace < 0)
        trace = getenv("CE158_TRACE") != NULL;
    if (trace && (me & 1))
        fprintf(stderr, "ce158 R %04llX = %02llX\n", (unsigned long long)(addr & 0xFFFF), (unsigned long long)v);
    return v;
}

static uint64_t ce158_read(uint64_t pu, uint64_t me, uint64_t addr)
{
    addr &= 0xFFFF;
    if ((me & 1) == 0)
        return rom[((pu & 1) ? BANK_SIZE : 0) + (addr & (BANK_SIZE - 1))];
    if (addr == 0xDE00)
        return 0x80;                    /* D7 = not INT: no request */
    if (addr < 0xD200) {
        switch (addr & 0x0F) {
        case 0x0B: return 0x00;         /* IF: the ON key is on the PC-1500 */
        /* Port A and B: an output bit reads back its latch, an input bit
           reads 0, except PA6 and PA7, the baud select inputs, which read
           1 (pull-up). That makes CTS, CD, DSR and low battery (bits 2-5)
           read as good. At start the ROM copies PA6 and PA7 to bits 6 and 7
           of SETDEV, which its transmit routine tests. */
        case 0x0E: return (lh5811[0x0E] & lh5811[0x0C]) | (~lh5811[0x0C] & 0xC0);
        case 0x0F: return lh5811[0x0F] & lh5811[0x0D];
        default: return lh5811[addr & 0x0F];
        }
    }
    if (addr < 0xD400) {
        switch (addr & 3) {
        case 2: rx_da = 0; return rx_hold;
        case 3: return 0x80 | (rx_da ? 0x01 : 0x00);
        default: return 0x00;
        }
    }
    return 0xFF;
}

unit ce158_write_c(uint64_t addr, uint64_t byte)
{
    addr &= 0xFFFF;
    if (trace > 0)
        fprintf(stderr, "ce158 W %04llX = %02llX\n", (unsigned long long)addr, (unsigned long long)byte);
    if (addr < 0xD200)
        lh5811[addr & 0x0F] = (unsigned char)byte;
    else if (addr < 0xD400 && (addr & 3) == 0)
        tx_put((unsigned char)byte);
    return UNIT;
}
