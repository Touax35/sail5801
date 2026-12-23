/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* WAV files for the CE-150 cassette (ce150_cmt.c). A WAV file is the signal
   of the cassette: the tone FX (2.5 kHz) for a 1 bit and the tone FY
   (1.25 kHz) for a 0 bit, 4096 ticks (3.15 ms) for each bit, as the PC-1500
   writes it. This is the format of the sound files of the Pocket-Tools
   (WAV2BIN, BIN2WAV) and of www.pc1500.com. The WAV layer sits above the
   tape of bytes: wav_read turns a sound file into tape records, wav_write
   turns tape records into a sound file. */

#ifndef CE150_WAV_H
#define CE150_WAV_H

#include <stddef.h>
#include <stdint.h>

/* One byte on the tape. start is the number of the bit slot of its start
   bit, counted from the start of the tape. A byte takes 12 slots. */
struct cmt_rec {
    uint64_t start;
    unsigned char data;
};

#define CMT_SLOTS_PER_BYTE 12

/* The signal: G and F as the ROM sets them for CSAVE. */
struct cmt_signal {
    unsigned char g, f;
};

/* Reads a WAV file (PCM, 8 or 16 bit, any rate from 4000 Hz up, the first
   channel). Returns 0 and a malloc'ed array, or -1 with a message on stderr.
   *dropped is the number of bit groups that were not a good byte. */
int wav_read(const char *file, const struct cmt_signal *sig,
             struct cmt_rec **recs, size_t *n, size_t *dropped);

/* Writes a WAV file (8 bit, mono). tail_s seconds of tone follow the last byte.
   Returns 0, or -1 with a message on stderr. */
int wav_write(const char *file, long rate, const struct cmt_signal *sig,
              const struct cmt_rec *recs, size_t n, double tail_s);

/* Level of the cassette signal at a time (in ticks of 1.3 MHz) for a bit value. The
   same signal as the transmitter makes: square wave, FX when the bit is 1, FY when it is 0.
   Returns -1 for a code that is no tone. */
int cmt_tone_level(const struct cmt_signal *sig, int bit, uint64_t tick);
unsigned cmt_slot_ticks(const struct cmt_signal *sig);

#endif
