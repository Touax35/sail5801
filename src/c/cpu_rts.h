/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

#ifndef CPU_RTS_H
#define CPU_RTS_H

#include <inttypes.h>
#include <stdlib.h>
#include <stdio.h>

#include "sail.h"
#include "sail_failure.h"
#include "lh5801_hooks.h"

#ifdef __cplusplus
extern "C" {
#endif

unit mem_write_c(uint64_t, uint64_t, uint64_t);
uint64_t mem_read_c(uint64_t, uint64_t);
unit display_write_c(uint64_t, uint64_t);
uint64_t IN_port_read_c(uint64_t PA);

unit printf_hex_c(const_sail_string str, uint64_t d);
unit sprintf_hex_c(sail_string *out, const_sail_string str, uint64_t d);

#ifdef LOG_LEVEL_ALL
/* The PockEmul trace of make LOG_LEVEL_ALL=1 (src/c/cpu_rts.c). */
unit open_json_file(const_sail_string file);
uint64_t read_one_json_line(unit u);
unit close_json_file(unit u);
unit str_json_get_field(const_sail_string *data, const_sail_string item);
uint64_t int_json_get_field(const_sail_string item);
#endif

unit SDL_Delay_c(unit u);
unit host_throttle_c(uint64_t cycles);
/* Option --turbo: host_throttle_c never sleeps. */
extern int host_turbo;
uint64_t host_poll_c(unit u);
unit host_mem_ready_c(unit u);

/* Files written into ME0 after mem_init (option --load ADDR,FILE). */
#define HOST_MAX_LOADS 8
struct host_load { uint64_t addr; const char *file; };
extern struct host_load host_loads[HOST_MAX_LOADS];
extern int host_nloads;

#ifdef __cplusplus
}
#endif

#endif
