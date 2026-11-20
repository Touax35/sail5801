/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* Host functions of the standalone emulator: JSON log, SDL delay, throttle and
   the host poll (ON/BREAK key, ALL RESET). The uCsim build and the test
   runners step the model themselves and do not link SDL; the poll
   returns 0, so no key is down and no reset is requested. */

#include "cpu_rts.h"

unit open_json_file(const_sail_string file)
{
  (void)file;
  return UNIT;
}

uint64_t read_one_json_line(unit u)
{
  (void)u;
  return 255;
}

unit close_json_file(unit u)
{
  (void)u;
  return UNIT;
}

unit str_json_get_field(const_sail_string *data, const_sail_string item)
{
  (void)item;
  if (data)
    *data = NULL;
  return UNIT;
}

uint64_t int_json_get_field(const_sail_string item)
{
  (void)item;
  return 0;
}

unit SDL_Delay_c(unit u)
{
  (void)u;
  return UNIT;
}

unit host_throttle_c(uint64_t cycles)
{
  (void)cycles;
  return UNIT;
}

uint64_t host_poll_c(unit u)
{
  (void)u;
  return 0;
}

unit host_mem_ready_c(unit u)
{
  (void)u;
  return UNIT;
}
