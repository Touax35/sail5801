/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

#ifndef LH5801_MODEL_H
#define LH5801_MODEL_H

#include <stdint.h>
#include "lh5801_hooks.h"

#ifdef __cplusplus
extern "C" {
#endif

struct lh5801_regs {
  uint16_t pc, s, x, y, u, v;
  uint16_t tm;
  uint8_t a, t, in, ir;
  uint8_t pu, pv, disp;
};

/* Bring up the Sail runtime and fill ME0 the way the standalone emulator does. */
void lh5801_model_init(void);

/* cpu_init plus a program counter. Does not touch memory. */
void lh5801_reset(uint16_t pc);

/* One instruction. >0 cycles, 0 illegal opcode, <0 Sail exception or failed decode. */
int lh5801_step(void);

void lh5801_get_regs(struct lh5801_regs *r);
void lh5801_set_regs(const struct lh5801_regs *r);

/* Accessor functions to protect against Sail refactors */
uint16_t lh5801_get_pc(void);
void lh5801_set_pc(uint16_t pc);
uint16_t lh5801_get_sp(void);
void lh5801_set_sp(uint16_t sp);
uint8_t lh5801_get_a(void);
void lh5801_set_a(uint8_t a);
uint8_t lh5801_get_t(void);
void lh5801_set_t(uint8_t t);
uint16_t lh5801_get_tm(void);
void lh5801_set_tm(uint16_t tm);
uint8_t lh5801_get_ir(void);
void lh5801_set_ir(uint8_t ir);

#ifdef __cplusplus
}
#endif

#endif
