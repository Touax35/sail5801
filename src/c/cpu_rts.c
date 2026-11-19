/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

#include "sail.h"
#include "rts.h"
#include "cpu_rts.h"
#include "cJSON.h"
#include <SDL3/SDL.h>
#include "cpu_main.h"
#include "pc1500_keys.h"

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
  return (uint64_t)keys_on() | ((uint64_t)keys_take_reset() << 1);
}

void lh5801_bind_pc1500(void)
{
  lh5801_set_display_hook(pc1500_display_write);
  lh5801_set_in_hook(pc1500_in_read);
}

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

unit SDL_Delay_c(unit u)
{
    SDL_Delay(0);
    return UNIT;
}
