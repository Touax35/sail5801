/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

#include <stdio.h>
#include <stdlib.h>

#include "ce150.h"
#include "ce150_view.h"

#include "pc1500_font.h"

/* The window is the top of a CE-150, in the colors of the PC-1500 window.
   The pen stays on one line, at the slot of the printer. The paper moves
   under it: a feed pushes it out of the slot (up), a reverse feed pulls it
   back. Only the carriage moves along the line. Logical units. */
#define VIEW_W   640
#define VIEW_H   600
#define SCALE    2                      /* logical units per plotter step (0.222 mm) */
#define X0       CE150_PAPER_X0         /* carriage X of the left edge of the paper */
#define PAPER_W  CE150_PAPER_STEPS
#define PAPER_X  ((VIEW_W - PAPER_W * SCALE) / 2)
#define SLOT_Y   330                    /* the pen line, where the paper leaves the printer */

static const SDL_Color kBackdrop  = {  36,  36,  36, 255 };
static const SDL_Color kCase      = { 200, 200, 196, 255 };
static const SDL_Color kCaseEdge  = {  64,  64,  62, 255 };
static const SDL_Color kPanel     = { 122, 110,  98, 255 };
static const SDL_Color kPanelTop  = { 184, 168, 140, 255 };
static const SDL_Color kNameText  = { 226, 220, 210, 255 };
static const SDL_Color kDivider   = { 150, 148, 142, 255 };
static const SDL_Color kLegend    = {  34,  34,  34, 255 };
static const SDL_Color kGlass     = { 148, 146, 120, 255 };

static const Uint32 COLORS[4] = { 0xFF000000u, 0xFF1030D0u, 0xFF109030u, 0xFFD02020u };

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static SDL_Surface *paper;      /* ARGB8888, grows downward */
static int paper_h;
static size_t drawn;
static int pen_x, pen_y, pen_on;
static int pen_color;

static void grow(int h)
{
    int nh;
    SDL_Surface *n;
    if (paper && h <= paper_h)
        return;
    nh = ((h + 511) / 512) * 512;
    n = SDL_CreateSurface(PAPER_W, nh, SDL_PIXELFORMAT_ARGB8888);
    if (!n) {
        fprintf(stderr, "CE-150 paper: %s\n", SDL_GetError());
        exit(1);
    }
    SDL_FillSurfaceRect(n, NULL, 0xFFFFFFF0u);
    if (paper) {
        SDL_BlitSurface(paper, NULL, n, NULL);
        SDL_DestroySurface(paper);
    }
    paper = n;
    paper_h = nh;
    if (texture) {
        SDL_DestroyTexture(texture);
        texture = NULL;
    }
}

static void plot(int x, int y, Uint32 c)
{
    x -= X0;
    if (x < 0 || x >= PAPER_W || y < 0)
        return;
    grow(y + 1);
    ((Uint32 *)((Uint8 *)paper->pixels + y * paper->pitch))[x] = c;
}

static void line(int x0, int y0, int x1, int y1, Uint32 c)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (;;) {
        plot(x0, y0, c);
        if (x0 == x1 && y0 == y1)
            break;
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

int ce150_view_open(void)
{
    window = SDL_CreateWindow("CE-150", VIEW_W, VIEW_H, SDL_WINDOW_RESIZABLE);
    if (!window) {
        fprintf(stderr, "CE-150 paper window: %s\n", SDL_GetError());
        return -1;
    }
    renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) {
        fprintf(stderr, "CE-150 paper renderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        window = NULL;
        return -1;
    }
    SDL_SetRenderLogicalPresentation(renderer, VIEW_W, VIEW_H, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    grow(SLOT_Y / SCALE + 1);
    return 0;
}

SDL_WindowID ce150_view_id(void)
{
    return window ? SDL_GetWindowID(window) : 0;
}

static void fill(float x, float y, float w, float h, SDL_Color c)
{
    SDL_FRect r = { x, y, w, h };
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(renderer, &r);
}

static void ink(Uint32 argb)
{
    SDL_SetRenderDrawColor(renderer, (argb >> 16) & 0xFF, (argb >> 8) & 0xFF, argb & 0xFF, 0xFF);
}

/* The housing: a dark panel with the roller window, the cassette window and
   the button, then the silver strip with the name, as on the photo. */
static void housing(void)
{
    SDL_FRect pen_rect;
    float cx = PAPER_X + (pen_x - X0 + 0.5f) * SCALE;
    fill(0, SLOT_Y, VIEW_W, VIEW_H - SLOT_Y, kPanel);
    fill(0, SLOT_Y, VIEW_W, 4, kCaseEdge);
    fill(0, SLOT_Y + 4, VIEW_W, 2, kPanelTop);
    /* roller window: the platen, the rod, the carriage */
    fill(8, SLOT_Y + 14, VIEW_W - 16, 62, kCaseEdge);
    fill(8, SLOT_Y + 20, VIEW_W - 16, 10, kGlass);
    fill(8, SLOT_Y + 44, VIEW_W - 16, 3, kDivider);
    fill(cx - 12, SLOT_Y + 32, 24, 36, kDivider);
    fill(cx - 8, SLOT_Y + 36, 16, 28, kCase);
    /* the pen: its tip is on the pen line */
    ink(COLORS[pen_color & 3]);
    pen_rect = (SDL_FRect){ cx - 2, SLOT_Y + (pen_on ? 0 : 3), 5, 34 };
    SDL_RenderFillRect(renderer, &pen_rect);
    /* cassette window and button */
    fill(PAPER_X, SLOT_Y + 96, 400, 70, kCaseEdge);
    fill(PAPER_X + 4, SLOT_Y + 100, 392, 62, kLegend);
    fill(PAPER_X + 440, SLOT_Y + 96, 70, 70, kPanelTop);
    fill(PAPER_X + 450, SLOT_Y + 106, 50, 50, kCaseEdge);
    font_draw_centred(renderer, FONT_KEY, PAPER_X + 475, SLOT_Y + 131, 14, "FEED", kNameText);
    /* silver strip */
    fill(0, SLOT_Y + 190, VIEW_W, VIEW_H - SLOT_Y - 190, kCase);
    fill(0, SLOT_Y + 190, VIEW_W, 3, kCaseEdge);
    fill(PAPER_X + 20, SLOT_Y + 214, 150, 14, kCaseEdge);
    fill(PAPER_X + 20, SLOT_Y + 214, 70, 14, kLegend);
    font_draw_centred(renderer, FONT_PLAIN, PAPER_X + 95, SLOT_Y + 246, 7, "OPEN", kLegend);
    fill(PAPER_X + 190, SLOT_Y + 208, 36, 24, kDivider);
    fill(PAPER_X + 198, SLOT_Y + 214, 20, 14, kLegend);
    font_draw_centred(renderer, FONT_PLAIN, PAPER_X + 208, SLOT_Y + 246, 7, "REMOTE", kLegend);
    fill(PAPER_X + 250, SLOT_Y + 208, 36, 24, kDivider);
    fill(PAPER_X + 266, SLOT_Y + 214, 14, 14, kLegend);
    font_draw_centred(renderer, FONT_PLAIN, PAPER_X + 268, SLOT_Y + 246, 7, "PRINT", kLegend);
    font_draw(renderer, FONT_BOLD, PAPER_X + PAPER_W * SCALE - 20, SLOT_Y + 208, 11, ALIGN_RIGHT, "CE-150", kLegend);
    font_draw(renderer, FONT_PLAIN, PAPER_X + PAPER_W * SCALE - 20, SLOT_Y + 232, 7, ALIGN_RIGHT,
              "PRINTER AND CASSETTE INTERFACE", kLegend);
}

void ce150_view_draw(void)
{
    struct ce150_seg buf[256];
    size_t n;
    int dirty = 0;
    if (!window)
        return;
    while ((n = ce150_paper_read(drawn, buf, 256, &pen_x, &pen_y, &pen_on)) > 0) {
        for (size_t i = 0; i < n; i++) {
            pen_color = buf[i].color & 3;
            line(buf[i].x0, buf[i].y0, buf[i].x1, buf[i].y1, COLORS[pen_color]);
        }
        drawn += n;
        dirty = 1;
    }
    grow(pen_y + 1);
    if (dirty && texture) {
        SDL_DestroyTexture(texture);
        texture = NULL;
    }
    if (!texture) {
        texture = SDL_CreateTextureFromSurface(renderer, paper);
        if (texture)
            SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    }
    SDL_SetRenderDrawColor(renderer, kBackdrop.r, kBackdrop.g, kBackdrop.b, 0xFF);
    SDL_RenderClear(renderer);
    /* The paper: row pen_y is on the pen line, earlier rows above it. Rows
       below the pen are still inside the printer. */
    if (texture) {
        int rows = SLOT_Y / SCALE;
        int r0 = pen_y + 1 - rows;
        if (r0 < 0)
            r0 = 0;
        SDL_FRect src = { 0, (float)r0, PAPER_W, (float)(pen_y + 1 - r0) };
        SDL_FRect dst = { PAPER_X, SLOT_Y - src.h * SCALE, PAPER_W * SCALE, src.h * SCALE };
        SDL_RenderTexture(renderer, texture, &src, &dst);
    }
    housing();
    SDL_RenderPresent(renderer);
}

void ce150_view_key(const SDL_KeyboardEvent *key)
{
    if (key->key == SDLK_S) {
        int h = pen_y + 16;
        SDL_Surface *c;
        ce150_save_svg("ce150-paper.svg");
        if (h > paper_h)
            h = paper_h;
        c = SDL_CreateSurface(PAPER_W, h, SDL_PIXELFORMAT_ARGB8888);
        if (c) {
            SDL_BlitSurface(paper, &(SDL_Rect){ 0, 0, PAPER_W, h }, c, NULL);
            if (!SDL_SavePNG(c, "ce150-paper.png"))
                fprintf(stderr, "ce150-paper.png: %s\n", SDL_GetError());
            SDL_DestroySurface(c);
        }
        fprintf(stderr, "Info: saved ce150-paper.svg and ce150-paper.png\n");
    }
}

void ce150_view_close(void)
{
    if (texture)
        SDL_DestroyTexture(texture);
    if (paper)
        SDL_DestroySurface(paper);
    if (renderer)
        SDL_DestroyRenderer(renderer);
    if (window)
        SDL_DestroyWindow(window);
    texture = NULL;
    paper = NULL;
    renderer = NULL;
    window = NULL;
}
