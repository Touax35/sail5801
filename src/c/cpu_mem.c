/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

#include "cpu_rts.h"
#include "rts.h"

static lh5801_mem_read_fn mem_read_hook;
static lh5801_mem_write_fn mem_write_hook;
static lh5801_display_fn display_hook;
static lh5801_in_fn in_hook;
static int flat_mem;
static int ce155;
static int xram;
static int ce158;
static int ce150;
static int microsd;

void lh5801_set_flat_mem(int on)
{
  flat_mem = on;
}

uint64_t lh5801_flat_mem(uint64_t unit)
{
  (void) unit;
  return flat_mem ? 1 : 0;
}

void lh5801_set_ce155(int on)
{
  ce155 = on;
}

uint64_t lh5801_ce155(uint64_t unit)
{
  (void) unit;
  return ce155 ? 1 : 0;
}

void lh5801_set_ce158(int on)
{
  ce158 = on;
}

uint64_t lh5801_ce158(uint64_t unit)
{
  (void) unit;
  return ce158 ? 1 : 0;
}

void lh5801_set_ce150(int on)
{
  ce150 = on;
}

uint64_t lh5801_ce150(uint64_t unit)
{
  (void) unit;
  return ce150 ? 1 : 0;
}

void lh5801_set_microsd(int on)
{
  microsd = on;
}

uint64_t lh5801_microsd(uint64_t unit)
{
  (void) unit;
  return microsd ? 1 : 0;
}

void lh5801_set_xram(int on)
{
  xram = on;
}

uint64_t lh5801_xram(uint64_t unit)
{
  (void) unit;
  return xram ? 1 : 0;
}

void lh5801_set_mem_hooks(lh5801_mem_read_fn rd, lh5801_mem_write_fn wr)
{
  mem_read_hook = rd;
  mem_write_hook = wr;
}

void lh5801_set_display_hook(lh5801_display_fn fn)
{
  display_hook = fn;
}

void lh5801_set_in_hook(lh5801_in_fn fn)
{
  in_hook = fn;
}

unit mem_write_c(uint64_t me, uint64_t addr, uint64_t byte)
{
  if (mem_write_hook)
    mem_write_hook(me, addr, byte);
  else
    write_mem(((me & 1) << 16) | addr, byte);
  return UNIT;
}

uint64_t mem_read_c(uint64_t me, uint64_t addr)
{
  if (mem_read_hook)
    return mem_read_hook(me, addr);
  return read_mem(((me & 1) << 16) | addr);
}

unit display_write_c(uint64_t addr, uint64_t byte)
{
  if (display_hook)
    display_hook(addr, byte);
  return UNIT;
}

/* IN port value for one key, for uCsim (its KEY register). key is
   (PA << 4) | IN as in cpu_main.h, 0x100 for no key; PA is the column
   strobe, one bit, or 0xFF for all columns. The standalone emulator uses
   pc1500_keys.c instead, which holds several keys.

   PA/IN   0        1       2      3    4        5    6    7
   0       "2",     "5",    "8",   "H", "SHIFT", "Y", "N", "UP",
   1       ".",     "-",    "OFF", "S", "F1",    "W", "X", "UPDOWN",
   2       "1",     "4",    "7",   "J", "F5",    "U", "M", "0",
   3       ")",     "L",    "O",   "K", "F6",    "I", "(", "ENTER",
   4       "+",     "*",    "/",   "D", "F2",    "E", "C", "RCL",
   5       "=",     "LEFT", "P",   "F", "F3",    "R", "V", "^",
   6       "RIGHT", "MODE", "CL",  "A", "DEF",   "Q", "Z", "SML",
   7       "3",     "6",    "9",   "G", "F4",    "T", "B", "DOWN",
*/
uint64_t lh5801_key_matrix(uint64_t key, uint64_t PA)
{
  uint64_t pa;

  if (key == 0x100)
    return 0xFF;
  else if (PA == 0xFF)
    return 0xFF & ~(1 << (key & 0x07));
  else
    {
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
        default:
          return 0xFF;
        }
      if ((key & 0xF0) == pa)
        return 0xFF & ~(1 << (key & 0x07));
      return 0xFF;
    }
}

uint64_t IN_port_read_c(uint64_t PA)
{
  if (in_hook)
    return in_hook(PA);
  return 0xFF;
}

unit printf_hex_c(const_sail_string str, uint64_t d)
{
  printf(str, (int)d);
  return UNIT;
}

unit sprintf_hex_c(sail_string *out, const_sail_string str, uint64_t d)
{
  /* Sail creates *out as an empty string of 1 byte. */
  int n = snprintf(NULL, 0, str, (int)d);
  if (n < 0)
    return UNIT;
  *out = (sail_string)realloc(*out, (size_t)n + 1);
  snprintf(*out, (size_t)n + 1, str, (int)d);
  return UNIT;
}
