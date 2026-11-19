/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* The emulator window: the PC-1500 display above its keyboard, with the
   host key for each PC-1500 key. */

#ifndef PC1500_VIEW_H
#define PC1500_VIEW_H

#include <stdint.h>
#include <SDL3/SDL.h>

/* Size of the drawing; the renderer's logical size. The window opens
   at VIEW_W x VIEW_H scaled by VIEW_SCALE. */
#define VIEW_W 2000
#define VIEW_H  881
#define VIEW_SCALE 0.7f

/* Draw one frame. display is the display RAM (7600H-764FH at 0x00-0x4F,
   7700H-774FH at 0x50-0x9F). */
void view_draw(SDL_Renderer *renderer, const uint64_t *display);

/* The key under a point in logical units: a PC-1500 key code (as in
   cpu_main.h), VIEW_KEY_ON for ON/BREAK, or VIEW_KEY_NONE. */
#define VIEW_KEY_NONE (-1)
#define VIEW_KEY_ON   (-2)
int view_key_at(float x, float y);

#endif
