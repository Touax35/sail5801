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

void lh5801_set_flat_mem(int on)
{
  flat_mem = on;
}

uint64_t lh5801_flat_mem(uint64_t unit)
{
  (void) unit;
  return flat_mem ? 1 : 0;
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
