/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

#include <stdatomic.h>
#include "pc1500_keys.h"

static _Atomic uint64_t held;
static _Atomic int on_level;
static _Atomic int reset_request;

/* Single producer (host thread), single consumer (emulator thread). */
static uint8_t queue[KEYS_QUEUE_SIZE];
static _Atomic unsigned q_head;   /* written by the consumer */
static _Atomic unsigned q_tail;   /* written by the producer */

/* Consumer state, emulator thread only. */
enum { TAP_IDLE, TAP_PRESS, TAP_RELEASE };
static int tap_phase = TAP_IDLE;
static int tap_code;
static int tap_count;

void keys_reset(void)
{
  atomic_store(&held, 0);
  atomic_store(&on_level, 0);
  atomic_store(&reset_request, 0);
  atomic_store(&q_head, 0);
  atomic_store(&q_tail, 0);
  tap_phase = TAP_IDLE;
  tap_count = 0;
}

void keys_press(int code)
{
  atomic_fetch_or(&held, KEYS_BIT(code));
}

void keys_release(int code)
{
  atomic_fetch_and(&held, ~KEYS_BIT(code));
}

int keys_tap(const int *codes, int n)
{
  unsigned tail = atomic_load_explicit(&q_tail, memory_order_relaxed);
  unsigned head = atomic_load_explicit(&q_head, memory_order_acquire);
  if (n <= 0)
    return 1;
  if ((unsigned)n > KEYS_QUEUE_SIZE - (tail - head))
    return 0;
  for (int i = 0; i < n; i++)
    queue[(tail + i) & (KEYS_QUEUE_SIZE - 1)] = (uint8_t)codes[i];
  atomic_store_explicit(&q_tail, tail + n, memory_order_release);
  return 1;
}

void keys_set_on(int level)
{
  atomic_store(&on_level, level ? 1 : 0);
}

uint64_t keys_held(void)
{
  return atomic_load(&held);
}

int keys_on(void)
{
  return atomic_load(&on_level);
}

void keys_request_reset(void)
{
  atomic_store(&reset_request, 1);
}

int keys_take_reset(void)
{
  return atomic_exchange(&reset_request, 0);
}

uint64_t keys_matrix_value(uint64_t mask, uint64_t strobe)
{
  uint64_t low = 0;
  for (int pa = 0; pa < 8; pa++)
    if (strobe & (1u << pa))
      low |= (mask >> (pa << 3)) & 0xFF;
  return 0xFF & ~low;
}

/* Advance the tap queue by one IN read with these strobe lines. Only a
   read that drives the column of the current key counts, so the ROM has
   seen the key down (and then up) that many times. */
static uint64_t tap_step(uint64_t strobe)
{
  if (tap_phase == TAP_IDLE) {
    unsigned head = atomic_load_explicit(&q_head, memory_order_relaxed);
    unsigned tail = atomic_load_explicit(&q_tail, memory_order_acquire);
    if (head == tail)
      return 0;
    tap_code = queue[head & (KEYS_QUEUE_SIZE - 1)];
    atomic_store_explicit(&q_head, head + 1, memory_order_release);
    tap_phase = TAP_PRESS;
    tap_count = 0;
  }

  int counts = (strobe >> ((tap_code >> 4) & 7)) & 1;
  uint64_t mask = (tap_phase == TAP_PRESS) ? KEYS_BIT(tap_code) : 0;

  if (counts) {
    tap_count++;
    if (tap_phase == TAP_PRESS && tap_count >= KEYS_PRESS_SCANS) {
      tap_phase = TAP_RELEASE;
      tap_count = 0;
    } else if (tap_phase == TAP_RELEASE && tap_count >= KEYS_RELEASE_SCANS) {
      tap_phase = TAP_IDLE;
    }
  }
  return mask;
}

uint64_t keys_scan(uint64_t strobe)
{
  uint64_t mask = atomic_load(&held) | tap_step(strobe);
  return keys_matrix_value(mask, strobe);
}
