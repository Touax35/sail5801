/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* The microSD interface: an LH5810, the SPI byte port
   (pc1500/devices/microsd1500/rtl/sd_spi_port.vhd), a ROM of two 8 KB banks
   and 2 KB of RAM.

     ME0 8000H-9FFFH  ROM while PV is clear, PU chooses the bank
     ME1 9000H-97FFH  LH5810
     ME1 9800H-9FFFH  RAM

   PB is the byte to send, PA the byte received. PC0 selects the card, each
   change of PC2 transfers one byte, PC3 clears the CRC. IRQ (ready) is always
   1, because a transfer takes no time here. CL1 is 1 while the CRC16 of the
   received bytes is 0.

   The card is an SDHC card in SPI mode on an image file. It is the C twin of
   tb/sd_card_model.vhd, without the fault injection. */

#define _FILE_OFFSET_BITS 64
#include <stdio.h>
#include <string.h>

#include "cpu_rts.h"
#include "microsd.h"

#define ROM_SIZE 0x2000u
#define RAM_SIZE 0x0800u
#define SECTOR 512u

/* LH5810 registers, the names are the RS numbers. */
enum { R_OPC = 8, R_G = 9, R_MSK = 10, R_IF = 11, R_DDA = 12, R_DDB = 13, R_OPA = 14, R_OPB = 15 };
enum { PC_CS = 1, PC_GO = 4, PC_CRC = 8 };

static unsigned char rom[2][ROM_SIZE];
static unsigned char ram[RAM_SIZE];
static unsigned char reg[16];
static unsigned char rx = 0xFF;         /* the shift register of the SPI port */
static unsigned seen;                   /* PC2 of the last transfer */
static unsigned crc;

/* ---- the card ---- */
static FILE *card;
static uint32_t card_sectors;
static int card_ro;

enum mode { M_CMD, M_TOKEN, M_WDATA, M_BUSY };
static enum mode mode;
static unsigned char q[SECTOR + 16];    /* bytes to send */
static unsigned q_n, q_i;
static unsigned char cmd[6];
static unsigned cmd_n;
static unsigned char wbuf[SECTOR + 2];
static unsigned w_n;
static uint32_t w_lba;
static unsigned busy_n;
static int spi_mode, idle, acmd;
static unsigned polls;

static unsigned crc16(unsigned c, unsigned char b)
{
    int i;
    c ^= (unsigned)b << 8;
    for (i = 0; i < 8; i++)
        c = c & 0x8000 ? (c << 1) ^ 0x1021 : c << 1;
    return c & 0xFFFF;
}

static void put(unsigned char b)
{
    q[q_n++] = b;
}

static unsigned char r1(unsigned char extra)
{
    return (unsigned char)(extra | (idle ? 1 : 0));
}

static int sector_read(uint32_t lba, unsigned char *buf)
{
    if (lba >= card_sectors || fseeko(card, (off_t)lba * SECTOR, SEEK_SET))
        return -1;
    return fread(buf, 1, SECTOR, card) == SECTOR ? 0 : -1;
}

static void do_command(void)
{
    unsigned idx = cmd[0] & 0x3F;
    uint32_t arg = (uint32_t)cmd[1] << 24 | (uint32_t)cmd[2] << 16 | (uint32_t)cmd[3] << 8 | cmd[4];
    int was_acmd = acmd;
    unsigned char data[SECTOR];
    unsigned i, c = 0;

    acmd = 0;
    q_n = q_i = 0;
    put(0xFF);
    put(0xFF);
    if (idx == 0) {
        spi_mode = 1;
        idle = 1;
        polls = 0;
        put(0x01);
    } else if (!spi_mode) {
        q_n = 0;
    } else if (idx == 8) {
        put(r1(0)); put(0); put(0); put(1); put(cmd[4]);
    } else if (idx == 55) {
        acmd = 1;
        put(r1(0));
    } else if (idx == 41 && was_acmd) {
        if (++polls > 3)
            idle = 0;
        put(r1(0));
    } else if (idx == 58) {
        put(r1(0)); put(0xC0); put(0xFF); put(0x80); put(0x00);
    } else if (idx == 13) {
        put(r1(0)); put(0x00);
    } else if (idle) {
        put(r1(0x04));
    } else if (idx == 16) {
        put(r1(0));
    } else if (idx == 17) {
        if (sector_read(arg, data) < 0) {
            put(0x40);
        } else {
            put(r1(0)); put(0xFF); put(0xFF); put(0xFF); put(0xFE);
            for (i = 0; i < SECTOR; i++) {
                put(data[i]);
                c = crc16(c, data[i]);
            }
            put((unsigned char)(c >> 8));
            put((unsigned char)c);
        }
    } else if (idx == 24) {
        if (arg >= card_sectors) {
            put(0x40);
        } else {
            put(r1(0));
            w_lba = arg;
            mode = M_TOKEN;
        }
    } else {
        put(r1(0x04));
    }
}

static void got_byte(unsigned char b)
{
    switch (mode) {
    case M_CMD:
        if (cmd_n > 0 || (b & 0xC0) == 0x40) {
            cmd[cmd_n++] = b;
            if (cmd_n == 6) {
                cmd_n = 0;
                do_command();
            }
        }
        break;
    case M_TOKEN:
        if (b == 0xFE) {
            mode = M_WDATA;
            w_n = 0;
        }
        break;
    case M_WDATA:
        wbuf[w_n++] = b;
        if (w_n == SECTOR + 2) {
            q_n = q_i = 0;
            mode = M_CMD;
            if (card_ro || fseeko(card, (off_t)w_lba * SECTOR, SEEK_SET) ||
                fwrite(wbuf, 1, SECTOR, card) != SECTOR || fflush(card)) {
                put(0xED);                      /* write error */
            } else {
                put(0xE5);
                mode = M_BUSY;
                busy_n = 20;
            }
        }
        break;
    case M_BUSY:
        if (q_i >= q_n) {
            if (busy_n == 0)
                mode = M_CMD;
            else
                busy_n--;
        }
        break;
    }
}

static unsigned char next_byte(void)
{
    if (q_i < q_n)
        return q[q_i++];
    return mode == M_BUSY && busy_n > 0 ? 0x00 : 0xFF;
}

static void card_deselect(void)
{
    cmd_n = 0;
    q_n = q_i = 0;
    mode = M_CMD;
}

/* ---- the SPI port ---- */
static void transfer(void)
{
    unsigned char out = (unsigned char)(reg[R_OPB] | ~reg[R_DDB]);
    unsigned char in = 0xFF;
    if (card && (reg[R_OPC] & PC_CS)) {
        in = next_byte();
        got_byte(out);
    }
    rx = in;
    if (!(reg[R_OPC] & PC_CRC))
        crc = crc16(crc, in);
}

static void port_c_changed(unsigned char old)
{
    unsigned go = (reg[R_OPC] & PC_GO) != 0;
    if ((old & PC_CS) && !(reg[R_OPC] & PC_CS))
        card_deselect();
    if (go != seen) {
        seen = go;
        transfer();
    }
    if (reg[R_OPC] & PC_CRC)
        crc = 0;
}

/* ---- the bus ---- */
static unsigned char lh_read(unsigned rs)
{
    unsigned char pb = (unsigned char)((reg[R_OPB] & reg[R_DDB]) | ~reg[R_DDB]);
    switch (rs) {
    /* CL1 = CRC good, SD1 = 1, PB7, IRQ = ready */
    case R_MSK: return (unsigned char)((crc == 0 ? 0x80 : 0) | 0x40 | (pb & 0x80 ? 0x20 : 0) | 0x10 | reg[R_MSK]);
    case R_IF:  return reg[R_IF];
    case R_OPA: return (unsigned char)((reg[R_OPA] & reg[R_DDA]) | (rx & ~reg[R_DDA]));
    case R_OPB: return pb;
    case R_OPC: case R_G: case R_DDA: case R_DDB:
        return reg[rs];
    default:
        return 0;
    }
}

static void lh_write(unsigned rs, unsigned char v)
{
    unsigned char old;
    switch (rs) {
    case R_MSK: reg[R_MSK] = v & 0x0F; break;
    case R_IF:  reg[R_IF] = v & 0x03; break;
    case R_OPC:
        old = reg[R_OPC];
        reg[R_OPC] = v;
        port_c_changed(old);
        break;
    default:    reg[rs] = v; break;
    }
}

uint64_t microsd_read_c(uint64_t pu, uint64_t me, uint64_t addr)
{
    unsigned a = (unsigned)(addr & 0xFFFF);
    if ((me & 1) == 0)
        return rom[pu & 1][a & (ROM_SIZE - 1)];
    if (a >= 0x9800)
        return ram[a & (RAM_SIZE - 1)];
    return lh_read(a & 0x0F);
}

unit microsd_write_c(uint64_t addr, uint64_t byte)
{
    unsigned a = (unsigned)(addr & 0xFFFF);
    if (a >= 0x9800)
        ram[a & (RAM_SIZE - 1)] = (unsigned char)byte;
    else
        lh_write(a & 0x0F, (unsigned char)byte);
    return UNIT;
}

/* RESET clears the LH5810: the card is not selected. */
unit microsd_reset_c(uint64_t u)
{
    (void) u;
    memset(reg, 0, sizeof reg);
    rx = 0xFF;
    seen = 0;
    card_deselect();
    return UNIT;
}

static int load(const char *name, unsigned char *p)
{
    FILE *f = name ? fopen(name, "rb") : NULL;
    if (!f) {
        fprintf(stderr, "Error: cannot open the microSD ROM %s\n", name ? name : "(no file)");
        return -1;
    }
    if (fread(p, 1, ROM_SIZE, f) != ROM_SIZE || fgetc(f) != EOF) {
        fprintf(stderr, "Error: the microSD ROM %s must be %u bytes\n", name, ROM_SIZE);
        fclose(f);
        return -1;
    }
    fclose(f);
    return 0;
}

int microsd_open(const struct microsd_options *opt)
{
    if (load(opt->rom_low, rom[0]) < 0 || load(opt->rom_high, rom[1]) < 0)
        return -1;
    if (opt->card) {
        card = fopen(opt->card, "r+b");
        if (!card) {
            card = fopen(opt->card, "rb");
            card_ro = 1;
        }
        if (!card || fseeko(card, 0, SEEK_END)) {
            fprintf(stderr, "Error: cannot open the card image %s\n", opt->card);
            return -1;
        }
        card_sectors = (uint32_t)(ftello(card) / SECTOR);
    }
    unsigned noise = 1;                 /* a real RAM holds any values at power-on */
    for (size_t i = 0; i < sizeof ram; i++) {
        noise = noise * 1103515245u + 12345u;
        ram[i] = (unsigned char)(noise >> 16);
    }
    microsd_reset_c(0);
    return 0;
}

void microsd_close(void)
{
    if (card)
        fclose(card);
    card = NULL;
}
