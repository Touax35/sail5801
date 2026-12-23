/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

#include <stdio.h>
#include <stdlib.h>

#include "ce150.h"
#include "ce150_view.h"

#define WIN_H 600

static const Uint32 COLORS[4] = { 0xFF000000u, 0xFF1030D0u, 0xFF109030u, 0xFFD02020u };

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static SDL_Surface *paper;      /* ARGB8888, grows downward */
static int paper_h;
static size_t drawn;
static int pen_x, pen_y, pen_on;
static int top;                 /* first paper line in the window */

static void grow(int h)
{
    int nh;
    SDL_Surface *n;
    if (paper && h <= paper_h)
        return;
    nh = ((h + 511) / 512) * 512;
    n = SDL_CreateSurface(CE150_PAPER_WIDTH, nh, SDL_PIXELFORMAT_ARGB8888);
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
    if (x < 0 || x >= CE150_PAPER_WIDTH || y < 0)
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
    window = SDL_CreateWindow("CE-150 paper", CE150_PAPER_WIDTH, WIN_H, SDL_WINDOW_RESIZABLE);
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
    grow(WIN_H);
    return 0;
}

SDL_WindowID ce150_view_id(void)
{
    return window ? SDL_GetWindowID(window) : 0;
}

void ce150_view_draw(void)
{
    struct ce150_seg buf[256];
    size_t n;
    int w, h;
    int dirty = 0;
    if (!window)
        return;
    while ((n = ce150_paper_read(drawn, buf, 256, &pen_x, &pen_y, &pen_on)) > 0) {
        for (size_t i = 0; i < n; i++)
            line(buf[i].x0, buf[i].y0, buf[i].x1, buf[i].y1, COLORS[buf[i].color & 3]);
        drawn += n;
        dirty = 1;
    }
    SDL_GetWindowSize(window, &w, &h);
    /* scroll so that the pen is on the window */
    if (pen_y < top)
        top = pen_y;
    if (pen_y > top + h - 20)
        top = pen_y - h + 20;
    if (top < 0)
        top = 0;
    if (dirty && texture) {
        SDL_DestroyTexture(texture);
        texture = NULL;
    }
    if (!texture)
        texture = SDL_CreateTextureFromSurface(renderer, paper);
    SDL_SetRenderDrawColor(renderer, 0xE0, 0xE0, 0xE0, 0xFF);
    SDL_RenderClear(renderer);
    if (texture) {
        SDL_FRect src = { 0, (float)top, CE150_PAPER_WIDTH, (float)h };
        SDL_FRect dst = { 0, 0, CE150_PAPER_WIDTH, (float)h };
        if (src.y + src.h > paper_h) {
            src.h = (float)(paper_h - top);
            dst.h = src.h;
        }
        SDL_RenderTexture(renderer, texture, &src, &dst);
    }
    /* the pen */
    SDL_SetRenderDrawColor(renderer, pen_on ? 0xFF : 0x80, 0x00, 0x00, 0xFF);
    {
        SDL_FRect r = { (float)pen_x - 2, (float)(pen_y - top) - 2, 5, 5 };
        SDL_RenderFillRect(renderer, &r);
    }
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
        c = SDL_CreateSurface(CE150_PAPER_WIDTH, h, SDL_PIXELFORMAT_ARGB8888);
        if (c) {
            SDL_BlitSurface(paper, &(SDL_Rect){ 0, 0, CE150_PAPER_WIDTH, h }, c, NULL);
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
