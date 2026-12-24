/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

#include "sail.h"
#include "rts.h"
#include "cpu_rts.h"
#include <SDL3/SDL.h>
#include "cpu_main.h"
#include "pc1500_keys.h"
#include "ce158.h"
#include "microsd.h"
#include "ce150.h"

extern AppState state;

static void pc1500_display_write(uint64_t addr, uint64_t byte)
{
  if ((addr >= 0x7600) && (addr < 0x7650))
  {
    state.display_buffer[addr - 0x7600] = byte;
  }
  else if ((addr >= 0x7700) && (addr < 0x7750))
  {
    state.display_buffer[addr - 0x7700 + 0x50] = byte;
  }
  else if ((addr >= 0x7400) && (addr < 0x7450))
  {
    state.display_buffer[addr - 0x7400] = byte;
  }
  else if ((addr >= 0x7100) && (addr < 0x7150))
  {
    state.display_buffer[addr - 0x7100 + 0x50] = byte;
  }
}

/* pa is the LH5810 DDA register: a bit set drives that key column. */
static uint64_t pc1500_in_read(uint64_t pa)
{
  return keys_scan(pa);
}

/* bit 0: ON/BREAK key level (LH5810 PB7); bit 1: ALL RESET request. */
uint64_t host_poll_c(unit u)
{
  (void)u;
  host_type_pump();
  return (uint64_t)keys_on() | ((uint64_t)keys_take_reset() << 1);
}

struct host_load host_loads[HOST_MAX_LOADS];
int host_nloads;

/* After mem_init: write each --load file into ME0, byte by byte, in the
   store that mem_read_c reads. */
unit host_mem_ready_c(unit u)
{
  (void)u;
  for (int i = 0; i < host_nloads; i++) {
    FILE *f = fopen(host_loads[i].file, "rb");
    if (!f) {
      fprintf(stderr, "Error: cannot open %s\n", host_loads[i].file);
      exit(1);
    }
    uint64_t a = host_loads[i].addr;
    int c;
    while ((c = fgetc(f)) != EOF) {
      if (a > 0xFFFF) {
        fprintf(stderr, "Error: %s does not fit below 10000H\n", host_loads[i].file);
        exit(1);
      }
      write_mem(a++, (uint64_t)c);
    }
    fclose(f);
    fprintf(stderr, "Info: loaded %" PRIu64 " bytes at %04" PRIX64 "H from %s\n",
            a - host_loads[i].addr, host_loads[i].addr, host_loads[i].file);
  }
  return UNIT;
}

void lh5801_bind_pc1500(void)
{
  lh5801_set_display_hook(pc1500_display_write);
  lh5801_set_in_hook(pc1500_in_read);
}

#ifdef LOG_LEVEL_ALL
/* The PockEmul trace (pockemul.json) that make LOG_LEVEL_ALL=1 compares
   the model with, one JSON record per line. */
unit open_json_file(const_sail_string file)
{
    state.json_file = fopen(file, "r");
    if (!state.json_file) {
        fprintf(stderr, "Warning: Could not open %s\n", file);
    }
    state.json = NULL;
    return UNIT;
}

uint64_t read_one_json_line(unit u)
{
    if (state.json != NULL)
    {
        cJSON_Delete(state.json);
    }
    if (!state.json_file || fgets(state.line, sizeof(state.line), state.json_file) == NULL)
    {
        fprintf(stderr, "Info: (read_one_json_line) Could not read state.line\n");
        if (state.json_file) fclose(state.json_file);
        state.json_file = NULL;
        return 255;
    }
    state.json = cJSON_Parse(state.line);
    return 0;
}

unit close_json_file(unit u)
{
    if (state.json_file) {
        fclose(state.json_file);
        state.json_file = NULL;
    }
    return UNIT;
}

unit str_json_get_field(const_sail_string *data, const_sail_string item)
{
    cJSON *field = cJSON_GetObjectItemCaseSensitive(state.json, item);
    if (cJSON_IsString(field) && field->valuestring != NULL)
    {
        *data = field->valuestring;
    }
    else
    {
        *data = NULL;
    }
    return UNIT;
}
uint64_t int_json_get_field(const_sail_string item)
{
    cJSON *field = cJSON_GetObjectItemCaseSensitive(state.json, item);
    if (cJSON_IsString(field) && field->valuestring != NULL)
    {
      int result = 0;
      if (sscanf(field->valuestring, "%x", &result) == 1) {
          return (uint64_t)result;
      }
    }
    return -1;
    return UNIT;
}
#endif

unit SDL_Delay_c(unit u)
{
    SDL_Delay(0);
    return UNIT;
}

/* Clock of the LH5801 in the PC-1500. */
#define CPU_HZ 1300000u
/* Behind the host clock by more than this (the host was busy, or the
   window was dragged): give up the lost time instead of running flat out
   to catch it up. */
#define THROTTLE_MAX_LAG_NS 100000000u

int host_turbo;
uint64_t host_max_cycles;
int host_screen;
struct host_dump host_dumps[HOST_MAX_DUMPS];
int host_ndumps;

/* Called by cpu_run after each slice of cycles: sleeps until the host
   clock reaches the emulated time. */
unit host_throttle_c(uint64_t cycles)
{
    static Uint64 start_ns;   /* host time of emulated time 0 */
    static Uint64 emu_ns;     /* emulated time */

    static uint64_t total;
    total += cycles;
    if (host_max_cycles && total >= host_max_cycles) {
        if (host_screen) {
            /* Same layout as lcd_dots in pc1500_view.c, in two blocks of 78 columns. */
            char dots[7][157];
            for (int j = 0; j < 78; j++) {
                int base = (j < 39) ? 2 * j : 2 * (j - 39) + 80;
                for (int bit = 0; bit < 8; bit++) {
                    int col = (bit < 4) ? j : j + 78;
                    for (int b = 0; b < 2; b++) {
                        int row = (bit % 4) + 4 * b;
                        if (row < 7)
                            dots[row][col] = (state.display_buffer[base + b] >> bit) & 1 ? '#' : '.';
                    }
                }
            }
            for (int half = 0; half < 2; half++) {
                for (int row = 0; row < 7; row++)
                    fprintf(stderr, "%.78s\n", &dots[row][half * 78]);
                fputc('\n', stderr);
            }
        }
        for (int d = 0; d < host_ndumps; d++) {
            for (uint64_t i = 0; i < host_dumps[d].len; i++) {
                uint64_t a = (host_dumps[d].addr + i) & 0xFFFF;
                if (i % 16 == 0)
                    fprintf(stderr, "%s%04" PRIX64 "H:", i ? "\n" : "", a);
                fprintf(stderr, " %02" PRIX64, mem_read_c(0, a));
            }
            fputc('\n', stderr);
        }
        ce158_close();
        ce150_close();
        microsd_close();
        exit(0);
    }
    if (host_turbo)
        return UNIT;
    Uint64 now = SDL_GetTicksNS();
    if (start_ns == 0)
        start_ns = now;
    emu_ns += cycles * 1000000000u / CPU_HZ;
    Uint64 host_ns = now - start_ns;
    if (emu_ns > host_ns)
        SDL_DelayNS(emu_ns - host_ns);
    else if (host_ns - emu_ns > THROTTLE_MAX_LAG_NS)
        start_ns = now - emu_ns;
    return UNIT;
}
