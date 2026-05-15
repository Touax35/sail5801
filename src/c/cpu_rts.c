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

unit mem_write_c(uint64_t me, uint64_t addr, uint64_t byte)
{
  uint64_t address = ((me & 1) << 16) | addr;
  write_mem(address, byte);
  return UNIT;
}

uint64_t mem_read_c(uint64_t me, uint64_t addr)
{
  uint64_t address = ((me & 1) << 16) | addr;
  return read_mem(address);
}

extern AppState state;

unit display_write_c(uint64_t addr, uint64_t byte)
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
  return UNIT;
}

/*
PA/IN   0        1       2      3    4        5    6    7
0       "2",     "5",    "8",   "H", "SHIFT", "Y", "N", "UP",
1       ".",     "-",    "OFF", "S", "F1",    "W", "X", "UPDOWN",
2       "1",     "4",    "7",   "J", "F5",    "U", "M", "0",
3       ")",     "L",    "0",   "K", "F6",    "I", "(", "ENTER",
4       "+",     "*",    "/",   "D", "F2",    "E", "C", "RCL",
5       "=",     "LEFT", "P",   "F", "F3",    "R", "V", "^",
6       "RIGHT", "MODE", "CL",  "A", "DEF",   "Q", "Z", "SML",
7       "3",     "6",    "9",   "G", "F4",    "T", "B", "DOWN",
*/
uint64_t key_matrix(uint64_t key, uint64_t PA)
{
  uint64_t row = ~(1<<(key & 0x07));
  uint64_t column = ~(1<<((key & 0x70)>>4));
  uint64_t pa;

  if (key == 0x100)
  {
    // no key pressed
    return 0xFF;
  }
  else if (PA == 0xFF)
  {
    // not in column scan mode
    return 0xFF & ~(1<<(key & 0x07));
  }
  else
  {
    // scan
    switch (PA)
    {
      case 0x01: pa = 0x00; break;
      case 0x02: pa = 0x10; break;
      case 0x04: pa = 0x20; break;
      case 0x08: pa = 0x30; break;
      case 0x10: pa = 0x40; break;
      case 0x20: pa = 0x50; break;
      case 0x40: pa = 0x60; break;
      case 0x80: pa = 0x70; break;
      case 0xFF: pa = 0x70; break;
      default: 
         return 0xFF; break;
    }
    if ((key & 0xF0) == pa)
    {
      return 0xFF & ~(1<<(key & 0x07));
    }
    else
      return 0xFF;
  }
}

uint64_t IN_port_read_c(uint64_t PA)
{
  return key_matrix(state.key_matrix, PA);
}

unit printf_hex_c(const_sail_string str, uint64_t d)
{
  printf(str, (int)d);
  return UNIT;
}
unit sprintf_hex_c(sail_string *out, const_sail_string str, uint64_t d)
{
  sprintf(*out, str, (int)d);
  return UNIT;
}

unit open_json_file(const_sail_string file)
{
    state.json_file = fopen(file, "r");
    state.json = NULL;
    return UNIT;
}

uint64_t read_one_json_line(unit u)
{
    if (state.json != NULL)
    {
        cJSON_Delete(state.json);
    }
    if (fgets(state.line, sizeof(state.line), state.json_file) == NULL)
    {
        fprintf(stderr, "Info: (read_one_json_line) Could not read state.line\n");
        fclose(state.json_file);
        return 255;
    }
    state.json = cJSON_Parse(state.line);
    return 0;
}

unit close_json_file(unit u)
{
    fclose(state.json_file);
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
      int result;
      int n = sscanf(field->valuestring, "%x", &result);
      return (uint64_t)result;
    }
    else
    {
      return -1;
    }
    return UNIT;
}

unit SDL_Delay_c(unit u)
{
    SDL_Delay(0);
    return UNIT;
}
