/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

#ifndef LH5801_HOOKS_H
#define LH5801_HOOKS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint64_t (*lh5801_mem_read_fn)(uint64_t me, uint64_t addr);
typedef void (*lh5801_mem_write_fn)(uint64_t me, uint64_t addr, uint64_t byte);
typedef void (*lh5801_display_fn)(uint64_t addr, uint64_t byte);
typedef uint64_t (*lh5801_in_fn)(uint64_t pa);

void lh5801_set_mem_hooks(lh5801_mem_read_fn rd, lh5801_mem_write_fn wr);
void lh5801_set_display_hook(lh5801_display_fn fn);
void lh5801_set_in_hook(lh5801_in_fn fn);
/* No effect, kept for the hosts that call it (uCsim, the test
   runner). The bus is chosen when the model is built: src/sail/lh5801.sail
   is the flat bus (every ME0/ME1 access hits the mem hooks), and
   src/sail/pc1500.sail the PC-1500 address decoder. */
void lh5801_set_flat_mem(int on);
uint64_t lh5801_flat_mem(uint64_t unit);
/* Non-zero: a CE-155 8 KB RAM module is plugged in (RAM at 3800H-3FFFH
   and 4800H-5FFFH). Only used by the PC-1500 decode. Sail calls
   lh5801_ce155(). */
void lh5801_set_ce155(int on);
uint64_t lh5801_ce155(uint64_t unit);
/* Non-zero: extended RAM, a development option that is not a real module:
   RAM in the open-bus ME0 areas 0000H-3FFFH, 4800H-6FFFH and 8000H-BFFFH.
   Only used by the PC-1500 decode. Sail calls lh5801_xram(). */
void lh5801_set_xram(int on);
uint64_t lh5801_xram(uint64_t unit);
/* Non-zero: a CE-158 is plugged in (ROM at 8000H-9FFFH while PV is set,
   LH5811 and UART in ME1 D000H-DFFFH, src/c/ce158.c). Only used by the
   PC-1500 decode. Sail calls lh5801_ce158(). */
void lh5801_set_ce158(int on);
uint64_t lh5801_ce158(uint64_t unit);
/* Non-zero: a CE-150 is plugged in (ROM at A000H-BFFFH while PV is low,
   LH5811 in ME1 B000H-BFFFH, src/c/ce150.c). Only used by the PC-1500
   decode. Sail calls lh5801_ce150(). */
void lh5801_set_ce150(int on);
uint64_t lh5801_ce150(uint64_t unit);
/* Non-zero: the TRAMsoft Parallel/Floppy Interface is plugged in (ROM at 8000H-9FFFH
   while PV is low, LH5811, TRAMCTL and RAM in ME1 9000H-9FFFH, src/c/tram.c). Only used
   by the PC-1500 decode. Sail calls lh5801_tram(). */
void lh5801_set_tram(int on);
uint64_t lh5801_tram(uint64_t unit);
/* IN port value for one key code (uCsim KEY register). */
uint64_t lh5801_key_matrix(uint64_t key, uint64_t pa);

/* Standalone PC-1500 frontend. Not linked into uCsim. */
void lh5801_bind_pc1500(void);

#ifdef __cplusplus
}
#endif

#endif
