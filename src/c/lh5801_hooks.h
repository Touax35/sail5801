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
uint64_t lh5801_key_matrix(uint64_t key, uint64_t pa);

/* Standalone PC-1500 frontend. Not linked into uCsim. */
void lh5801_bind_pc1500(void);

#ifdef __cplusplus
}
#endif

#endif
