/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* The paper window of the CE-150: the lines that the plotter has drawn. */

#ifndef CE150_VIEW_H
#define CE150_VIEW_H

#include <stdbool.h>
#include <SDL3/SDL.h>

/* Opens the window. Returns 0, or -1 with a message on stderr. */
int ce150_view_open(void);
/* The window id, 0 if there is no window. */
SDL_WindowID ce150_view_id(void);
/* Draw one frame. */
void ce150_view_draw(void);
/* A mouse button in the window: the FEED key is held while the button is down,
   a click on the PRINT or the REMOTE switch moves it. */
void ce150_view_mouse(SDL_Event *event, bool down);
/* A key in the paper window: S saves ce150-paper.svg and ce150-paper.png. */
void ce150_view_key(const SDL_KeyboardEvent *key);
void ce150_view_close(void);

#endif
