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

/* One instruction. A pending interrupt request (IR0, or IR1/IR2 with IE
   set) is served first: T and P are pushed and P jumps through the
   vector, then the instruction at the vector runs. The cycles returned
   are the instruction's only. >0 cycles, 0 illegal opcode, <0 Sail
   exception or failed decode. After HLT the CPU is stopped until an
   interrupt is acknowledged: a step then fetches nothing and returns 1. */
int lh5801_step(void);

void lh5801_get_regs(struct lh5801_regs *r);
void lh5801_set_regs(const struct lh5801_regs *r);

/* The HLT stop state (1 = stopped). Kept out of struct lh5801_regs so that
   a host that fills the struct field by field leaves it untouched. */
int lh5801_get_halt(void);
void lh5801_set_halt(int halt);

#ifdef __cplusplus
}
#endif

#endif
