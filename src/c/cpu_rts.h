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
/* The CE-158 (src/c/ce158.c): pu selects the ROM bank, me is 0 for the
   ROM and 1 for the LH5811 and the UART. */
uint64_t ce158_read_c(uint64_t pu, uint64_t me, uint64_t addr);
unit ce158_write_c(uint64_t addr, uint64_t byte);
/* Called after each instruction while a CE-158 is plugged in. */
unit ce158_tick_c(uint64_t cycles);
/* The CE-150 (src/c/ce150.c): me is 0 for the ROM and 1 for the LH5811. */
uint64_t ce150_read_c(uint64_t me, uint64_t addr);
unit ce150_write_c(uint64_t addr, uint64_t byte);
/* Called after each instruction while a CE-150 is plugged in. */
unit ce150_tick_c(uint64_t cycles);
/* The INT output of the LH5811 of the CE-150. It goes to the IRQ input of the
   LH5810 of the PC-1500. */
uint64_t ce150_int_c(uint64_t unused);
/* Cassette (src/c/ce150_cmt.c): the LH5810 serial registers (RS 4 to 7 and 9)
   and the cassette input PB2, while a CE-150 is plugged in. cmt_tick_c
   returns 1 when the transmitter sets TD. */
unit cmt_write_c(uint64_t rs, uint64_t data);
uint64_t cmt_read_c(uint64_t rs);
uint64_t cmt_tick_c(uint64_t cycles);
uint64_t cmt_pb2_c(uint64_t unused);
uint64_t cmt_cl1_c(uint64_t unused);
/* The TRAMsoft Parallel/Floppy Interface (src/c/tram.c): me is 0 for the ROM and 1 for
   the LH5811, TRAMCTL and the RAM. tram_tick_c is called after each instruction. */
uint64_t tram_read_c(uint64_t me, uint64_t addr);
unit tram_write_c(uint64_t addr, uint64_t byte);
unit tram_tick_c(uint64_t cycles);
unit tram_reset_c(uint64_t u);
/* ALL RESET of the PC-1500. */
unit ce150_reset_c(uint64_t u);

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
/* Option --max-cycles: exit after this many cycles, 0 for no limit. */
extern uint64_t host_max_cycles;
/* Option --screen: print the display (160 columns, 8 rows) as text at the end. */
extern int host_screen;
/* Option --dump ADDR,LEN: with --max-cycles, print LEN bytes of ME0 at the end. */
#define HOST_MAX_DUMPS 8
struct host_dump { uint64_t addr, len; };
extern struct host_dump host_dumps[HOST_MAX_DUMPS];
extern int host_ndumps;
/* Option --type: queue the next key of the text (src/c/cpu_main.c). */
void host_type_pump(void);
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
