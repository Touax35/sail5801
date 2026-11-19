/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* TrueType text for the emulator window (stb_truetype). The fonts are
   the system's: a condensed bold sans for the keys (as the PC-1500 key
   caps), a bold sans for the LCD legends, a plain sans for the case.
   Sizes are cap heights in the renderer's logical units; the text is
   rasterised at the window's real resolution and cached. */

#ifndef PC1500_FONT_H
#define PC1500_FONT_H

#include <stdbool.h>
#include <SDL3/SDL.h>

enum font_face { FONT_KEY, FONT_BOLD, FONT_PLAIN, FONT_COUNT };
enum font_align { ALIGN_LEFT, ALIGN_CENTRE, ALIGN_RIGHT };

/* Load the faces. Returns false when no font file was found; the caller
   then draws its own text. A missing face uses another one. */
bool font_init(void);

/* Text with the top of the capitals at y. Returns false if no font. */
bool font_draw(SDL_Renderer *r, enum font_face face, float x, float y,
               float cap, enum font_align align, const char *utf8,
               SDL_Color colour);

/* Text whose ink (not its capitals) is centred on (cx, cy). */
bool font_draw_centred(SDL_Renderer *r, enum font_face face, float cx,
                       float cy, float cap, const char *utf8,
                       SDL_Color colour);

/* Width of the text in logical units, 0 if no font. */
float font_width(enum font_face face, float cap, const char *utf8);

#endif
