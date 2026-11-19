/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* PC-1500 keyboard state shared by the SDL thread (producer) and the
   emulator thread (consumer). No SDL here.

   A key code is (PA << 4) | IN, as the PC1500_* constants of
   cpu_main.h. The state is a 64-bit mask, one bit per matrix cell.

   PA/IN   0        1       2      3    4        5    6    7
   0       "2",     "5",    "8",   "H", "SHIFT", "Y", "N", "UP",
   1       ".",     "-",    "OFF", "S", "F1",    "W", "X", "UPDOWN",
   2       "1",     "4",    "7",   "J", "F5",    "U", "M", "0",
   3       ")",     "L",    "O",   "K", "F6",    "I", "(", "ENTER",
   4       "+",     "*",    "/",   "D", "F2",    "E", "C", "RCL",
   5       "=",     "LEFT", "P",   "F", "F3",    "R", "V", "^",
   6       "RIGHT", "MODE", "CL",  "A", "DEF",   "Q", "Z", "SML",
   7       "3",     "6",    "9",   "G", "F4",    "T", "B", "DOWN",

   The ON/BREAK key is not in the matrix: it is a level that the
   emulator reads once per instruction and puts on LH5810 PB7. ALL RESET
   is not in the matrix either: a request that the emulator takes once.

   Two sources are ORed:
   - held keys, pressed and released by the host key events;
   - a tap queue: each entry is pressed until the ROM has strobed its
     column KEYS_PRESS_SCANS times, then released for KEYS_RELEASE_SCANS
     strobes. The queue advances on IN port reads, so it follows the
     emulated speed and waits while the ROM does not scan the keyboard. */

#ifndef PC1500_KEYS_H
#define PC1500_KEYS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KEYS_PRESS_SCANS   24
#define KEYS_RELEASE_SCANS 24
#define KEYS_QUEUE_SIZE    256   /* power of 2 */

/* Matrix bit of a key code. */
#define KEYS_BIT(code) (1ULL << (((((code) >> 4) & 7) << 3) | ((code) & 7)))

void keys_reset(void);

/* Host thread. */
void keys_press(int code);
void keys_release(int code);
/* Queue the codes as taps, in order. Returns 0 if the queue is full
   (then nothing is queued). */
int keys_tap(const int *codes, int n);
void keys_set_on(int level);        /* ON/BREAK key: 1 while down */
void keys_request_reset(void);      /* ALL RESET switch */

/* Emulator thread. */
uint64_t keys_scan(uint64_t strobe);   /* value of the IN port */
int keys_on(void);
uint64_t keys_held(void);           /* held keys, for the window */
int keys_take_reset(void);          /* 1 once per request */

/* IN port value for a key mask and the PA strobe lines. A strobe bit set
   drives that column. Each pressed key of a driven column pulls its IN
   line low. */
uint64_t keys_matrix_value(uint64_t mask, uint64_t strobe);

#ifdef __cplusplus
}
#endif

#endif
