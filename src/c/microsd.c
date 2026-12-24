/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* An SD card in SPI mode, one byte at a time.

   What is modelled:
     - The commands 0, 8, 13, 16, 17, 24, 55, 58, 59 and the application
       command 41. The card needs a few of them before it is ready. It is a
       high capacity card, so the address is a sector number.
     - The CRC7 of CMD0 and CMD8, and the CRC16 of the blocks that the card
       sends.
     - The answer to a written block, and the busy time after it.
   What is not modelled:
     - The CRC16 of a written block: a card in SPI mode ignores it unless CMD59
       turned it on, and the ROM does not.
     - Multiple block commands, erase, and the CSD and CID registers. The card
       answers "illegal command". */

#define _FILE_OFFSET_BITS 64
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cpu_rts.h"
#include "microsd.h"

#define SECTOR 512u
#define ROM_MAX 0x1A00L
#define ROM_ADDR 0x8000u
#define OUT_MAX (SECTOR + 16u)

#ifndef MICROSD_ROM_DEFAULT
#define MICROSD_ROM_DEFAULT "microsd/microsd1500.rom"
#endif

/* R1 bits */
#define R1_IDLE 0x01
#define R1_ILLEGAL 0x04
#define R1_CRC 0x08
#define R1_ADDRESS 0x20
#define R1_PARAMETER 0x40

static FILE *image;
static int read_only;
static unsigned long sectors;

static int idle = 1;           /* CMD0 was received, not yet started up */
static int spi_mode;
static int app_cmd;            /* the command before was CMD55 */
static int start_polls;        /* ACMD41 answers "idle" this many times more */
static unsigned char cmd[6];
static unsigned cmd_len;
static unsigned char out[OUT_MAX];
static unsigned out_len, out_pos;
static enum { IDLE, WAIT_TOKEN, DATA } write_state;
static unsigned long write_sector;
static unsigned char block[SECTOR + 2];
static unsigned block_len;
static unsigned busy;          /* bytes of busy signal still to send */

static unsigned crc7(const unsigned char *p, unsigned n)
{
    unsigned crc = 0;
    while (n--) {
        unsigned char d = *p++;
        for (int i = 0; i < 8; i++, d <<= 1) {
            crc <<= 1;
            if ((d ^ crc) & 0x80)
                crc ^= 0x09;
        }
    }
    return crc & 0x7F;
}

static unsigned crc16(const unsigned char *p, unsigned n)
{
    unsigned crc = 0;
    while (n--) {
        crc ^= (unsigned)*p++ << 8;
        for (int i = 0; i < 8; i++)
            crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
        crc &= 0xFFFF;
    }
    return crc;
}

static void put(unsigned char c)
{
    if (out_len < OUT_MAX)
        out[out_len++] = c;
}

static void run_command(void)
{
    unsigned n = cmd[0] & 0x3F;
    unsigned long arg = (unsigned long)cmd[1] << 24 | (unsigned long)cmd[2] << 16 |
                        (unsigned long)cmd[3] << 8 | cmd[4];
    unsigned r1 = idle ? R1_IDLE : 0;
    int app = app_cmd;

    app_cmd = 0;
    out_len = out_pos = 0;
    write_state = IDLE;
    if (!spi_mode && n != 0)
        return;                         /* still in SD mode: no answer */
    put(0xFF);                          /* one byte before the answer */
    if ((n == 0 || n == 8) && cmd[5] != (crc7(cmd, 5) << 1 | 1)) {
        put(r1 | R1_CRC);
        return;
    }
    if (app && n == 41) {
        if (start_polls > 0)
            start_polls--;
        else if (arg & 0x40000000)      /* the host knows high capacity cards */
            idle = 0;
        put(idle ? R1_IDLE : 0);
        return;
    }
    switch (n) {
    case 0:
        spi_mode = 1;
        idle = 1;
        start_polls = 3;
        put(R1_IDLE);
        break;
    case 8:
        put(r1);
        put(0); put(0); put(cmd[3] & 0x0F); put(cmd[4]);
        break;
    case 13:
        put(r1); put(0);
        break;
    case 55:
        app_cmd = 1;
        put(r1);
        break;
    case 58:
        put(r1);
        put(idle ? 0x00 : 0xC0); put(0xFF); put(0x80); put(0x00);
        break;
    case 59:
        put(r1);
        break;
    case 16:
        put(r1 | (arg == SECTOR ? 0 : R1_PARAMETER));
        break;
    case 17:
    case 24:
        if (idle) {
            put(r1 | R1_ILLEGAL);
        } else if (arg >= sectors) {
            put(R1_ADDRESS);
        } else if (n == 24) {
            put(0);
            write_sector = arg;
            write_state = WAIT_TOKEN;
        } else {
            unsigned crc;
            put(0);
            put(0xFF);
            if (fseeko(image, (off_t)arg * SECTOR, SEEK_SET) != 0 ||
                fread(out + out_len + 1, 1, SECTOR, image) != SECTOR) {
                put(0x08);              /* error token: out of range */
                break;
            }
            put(0xFE);
            crc = crc16(out + out_len, SECTOR);
            out_len += SECTOR;
            put(crc >> 8);
            put(crc & 0xFF);
        }
        break;
    default:
        put(r1 | R1_ILLEGAL);
    }
}

static void write_block(void)
{
    out_len = out_pos = 0;
    write_state = IDLE;
    if (read_only || fseeko(image, (off_t)write_sector * SECTOR, SEEK_SET) != 0 ||
        fwrite(block, 1, SECTOR, image) != SECTOR || fflush(image) != 0) {
        put(0x0D);                      /* write error */
        return;
    }
    put(0x05);                          /* accepted */
    busy = 20;
}

uint64_t microsd_card_c(uint64_t select, uint64_t byte)
{
    unsigned char in = (unsigned char)byte;
    unsigned char answer = 0xFF;

    if (!image)
        return 0xFF;                    /* no card: pull-up */
    if (!(select & 1)) {
        cmd_len = 0;
        out_len = out_pos = 0;
        write_state = IDLE;
        if (busy)
            busy--;
        return 0xFF;
    }
    if (out_pos < out_len) {
        answer = out[out_pos++];
    } else if (busy) {
        busy--;
        answer = 0x00;
    }

    if (write_state == WAIT_TOKEN && out_pos == out_len) {
        if (in == 0xFE) {
            write_state = DATA;
            block_len = 0;
        }
    } else if (write_state == DATA) {
        block[block_len++] = in;
        if (block_len == sizeof block)
            write_block();
    } else if (cmd_len > 0 || (in & 0xC0) == 0x40) {
        /* A command stops a block that the card is sending. */
        cmd[cmd_len++] = in;
        if (cmd_len == sizeof cmd) {
            cmd_len = 0;
            if (!busy)
                run_command();
        }
    }
    return answer;
}

int microsd_open(const struct microsd_options *opt)
{
    const char *rom = opt->rom ? opt->rom : MICROSD_ROM_DEFAULT;
    FILE *f = fopen(rom, "rb");
    long n;

    if (!f) {
        fprintf(stderr, "Error: cannot open the microSD ROM %s\n", rom);
        return -1;
    }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fclose(f);
    if (n < 1 || n > ROM_MAX) {
        fprintf(stderr, "Error: the microSD ROM %s must be 1 to %ld bytes\n", rom, ROM_MAX);
        return -1;
    }
    if (host_nloads == HOST_MAX_LOADS) {
        fprintf(stderr, "At most %d --load options\n", HOST_MAX_LOADS);
        return -1;
    }
    host_loads[host_nloads].addr = ROM_ADDR;
    host_loads[host_nloads].file = rom;
    host_nloads++;

    read_only = opt->read_only;
    if (opt->image) {
        image = fopen(opt->image, read_only ? "rb" : "r+b");
        if (!image) {
            fprintf(stderr, "Error: cannot open the card image %s\n", opt->image);
            return -1;
        }
        fseeko(image, 0, SEEK_END);
        sectors = (unsigned long)(ftello(image) / SECTOR);
    }
    return 0;
}

void microsd_close(void)
{
    if (image)
        fclose(image);
    image = NULL;
}
