/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cairo.h>
#include <librsvg/rsvg.h>

#include "ce150.h"
#include "ce150_view.h"

#include "pc1500_font.h"

/* The window is the top of a CE-150, in the colors of the PC-1500 window.
   The pen stays on one line, at the slot of the printer. The paper moves
   under it: a feed pushes it out of the slot (up), a reverse feed pulls it
   back. Only the carriage moves along the line. Logical units. The paper is an
   SVG drawing (ce150_paper_svg) that librsvg renders at the pixel size of the
   window. */
#define VIEW_W   640
#define VIEW_H   600
#define PAPER_PX 576                    /* width of the paper */
#define X0       CE150_PAPER_X0         /* carriage X of the left edge of the paper */
#define PAPER_W  CE150_PAPER_STEPS
#define SCALE    ((float)PAPER_PX / PAPER_W)   /* logical units per plotter step (0.2 mm) */
#define PAPER_X  ((VIEW_W - PAPER_PX) / 2)
#define SLOT_Y   330                    /* the pen line, where the paper leaves the printer */
/* the controls on the case (logical units) */
#define FEED_X     (PAPER_X + 440)
#define FEED_Y     (SLOT_Y + 96)
#define FEED_S     70
#define SW_Y       (SLOT_Y + 208)
#define SW_W       36
#define SW_H       24
#define SW_REMOTE_X (PAPER_X + 190)
#define SW_PRINT_X  (PAPER_X + 250)

static const SDL_Color kBackdrop  = {  36,  36,  36, 255 };
static const SDL_Color kCase      = { 200, 200, 196, 255 };
static const SDL_Color kCaseEdge  = {  64,  64,  62, 255 };
static const SDL_Color kPanel     = { 122, 110,  98, 255 };
static const SDL_Color kPanelTop  = { 184, 168, 140, 255 };
static const SDL_Color kNameText  = { 226, 220, 210, 255 };
static const SDL_Color kDivider   = { 150, 148, 142, 255 };
static const SDL_Color kLegend    = {  34,  34,  34, 255 };
static const SDL_Color kGlass     = { 148, 146, 120, 255 };

/* the pens, the ink colors of ce150_paper_svg */
static const Uint32 COLORS[4] = { 0x34343E, 0x3A4C8C, 0x2C7358, 0xAE4652 };

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;    /* the paper that the window shows */
static float shown_zoom;        /* output pixels per logical unit of texture */
static int shown_y;
static size_t drawn;
static int pen_x, pen_y, pen_on;
static int pen_color;

/* librsvg draws the rows ymin to ymin + h into a new cairo surface. */
static cairo_surface_t *render_paper(int ymin, int h, int wpx, int hpx)
{
    char *s = ce150_paper_svg(ymin, h, wpx, hpx);
    GError *err = NULL;
    RsvgHandle *svg = rsvg_handle_new_from_data((const guint8 *)s, strlen(s), &err);
    cairo_surface_t *out;
    cairo_t *cr;
    RsvgRectangle all = { 0, 0, wpx, hpx };
    free(s);
    if (!svg) {
        fprintf(stderr, "CE-150 paper: %s\n", err->message);
        g_error_free(err);
        return NULL;
    }
    out = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, wpx, hpx);
    cr = cairo_create(out);
    if (!rsvg_handle_render_document(svg, cr, &all, &err)) {
        fprintf(stderr, "CE-150 paper: %s\n", err->message);
        g_error_free(err);
    }
    cairo_destroy(cr);
    g_object_unref(svg);
    cairo_surface_flush(out);
    return out;
}

/* The row of the pen is on the pen line, the rows that were fed before are
   above it. */
static SDL_Texture *paper_texture(float zoom)
{
    int wpx = (int)(PAPER_PX * zoom + 0.5f), hpx = (int)(SLOT_Y * zoom + 0.5f);
    int h = (int)(SLOT_Y / SCALE) + 1;          /* whole rows: keep the lower part */
    int full = (int)(h * SCALE * zoom + 0.5f);
    cairo_surface_t *c = render_paper(pen_y + 2 - h, h, wpx, full);
    SDL_Texture *t;
    if (!c)
        return NULL;
    t = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, wpx, hpx);
    if (t) {
        int stride = cairo_image_surface_get_stride(c);
        SDL_UpdateTexture(t, NULL, cairo_image_surface_get_data(c) + (size_t)(full - hpx) * stride, stride);
    }
    cairo_surface_destroy(c);
    return t;
}

int ce150_view_open(void)
{
    window = SDL_CreateWindow("CE-150", VIEW_W, VIEW_H, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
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
    float cx = PAPER_X + (pen_x - X0) * SCALE;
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
    /* cassette window and the paper feed key */
    fill(PAPER_X, SLOT_Y + 96, 400, 70, kCaseEdge);
    fill(PAPER_X + 4, SLOT_Y + 100, 392, 62, kLegend);
    fill(FEED_X, FEED_Y, FEED_S, FEED_S, kPanelTop);
    fill(FEED_X + 10, FEED_Y + 10, FEED_S - 20, FEED_S - 20, kCaseEdge);
    if (ce150_get_feed())
        fill(FEED_X + 14, FEED_Y + 14, FEED_S - 28, FEED_S - 28, kPanel);
    font_draw_centred(renderer, FONT_KEY, FEED_X + FEED_S / 2, FEED_Y + FEED_S / 2, 14, "FEED", kNameText);
    /* silver strip */
    fill(0, SLOT_Y + 190, VIEW_W, VIEW_H - SLOT_Y - 190, kCase);
    fill(0, SLOT_Y + 190, VIEW_W, 3, kCaseEdge);
    fill(PAPER_X + 20, SLOT_Y + 214, 150, 14, kCaseEdge);
    fill(PAPER_X + 20, SLOT_Y + 214, 70, 14, kLegend);
    font_draw_centred(renderer, FONT_PLAIN, PAPER_X + 95, SLOT_Y + 246, 7, "OPEN", kLegend);
    /* the two slide switches, as on the photo: the knob is left or right */
    fill(SW_REMOTE_X, SW_Y, SW_W, SW_H, kDivider);
    fill(SW_REMOTE_X + (ce150_get_remote() ? SW_W - 20 : 2), SW_Y + 4, 18, SW_H - 8, kLegend);
    font_draw_centred(renderer, FONT_PLAIN, SW_REMOTE_X + 8, SW_Y - 7, 6, "OFF", kLegend);
    font_draw_centred(renderer, FONT_PLAIN, SW_REMOTE_X + SW_W - 8, SW_Y - 7, 6, "ON", kLegend);
    font_draw_centred(renderer, FONT_PLAIN, SW_REMOTE_X + SW_W / 2, SW_Y + SW_H + 14, 7, "REMOTE", kLegend);
    fill(SW_PRINT_X, SW_Y, SW_W, SW_H, kDivider);
    fill(SW_PRINT_X + (ce150_get_print() ? SW_W - 20 : 2), SW_Y + 4, 18, SW_H - 8, kLegend);
    font_draw_centred(renderer, FONT_PLAIN, SW_PRINT_X + 8, SW_Y - 7, 6, ".", kLegend);
    font_draw_centred(renderer, FONT_PLAIN, SW_PRINT_X + SW_W - 8, SW_Y - 7, 6, "P", kLegend);
    font_draw_centred(renderer, FONT_PLAIN, SW_PRINT_X + SW_W / 2, SW_Y + SW_H + 14, 7, "PRINT", kLegend);
    font_draw(renderer, FONT_BOLD, PAPER_X + PAPER_PX - 20, SLOT_Y + 208, 11, ALIGN_RIGHT, "CE-150", kLegend);
    font_draw(renderer, FONT_PLAIN, PAPER_X + PAPER_PX - 20, SLOT_Y + 232, 7, ALIGN_RIGHT,
              "PRINTER AND CASSETTE INTERFACE", kLegend);
}

void ce150_view_draw(void)
{
    struct ce150_seg buf[256];
    size_t n;
    int dirty = 0, ow = VIEW_W, oh = VIEW_H;
    float zoom;
    if (!window)
        return;
    while ((n = ce150_paper_read(drawn, buf, 256, &pen_x, &pen_y, &pen_on)) > 0) {
        pen_color = buf[n - 1].color & 3;
        drawn += n;
        dirty = 1;
    }
    SDL_GetRenderOutputSize(renderer, &ow, &oh);
    zoom = SDL_min((float)ow / VIEW_W, (float)oh / VIEW_H);
    if (!texture || dirty || pen_y != shown_y || zoom != shown_zoom) {
        if (texture)
            SDL_DestroyTexture(texture);
        texture = paper_texture(zoom);
        shown_y = pen_y;
        shown_zoom = zoom;
    }
    SDL_SetRenderDrawColor(renderer, kBackdrop.r, kBackdrop.g, kBackdrop.b, 0xFF);
    SDL_RenderClear(renderer);
    if (texture) {
        SDL_FRect dst = { PAPER_X, 0, PAPER_PX, SLOT_Y };
        SDL_RenderTexture(renderer, texture, NULL, &dst);
    }
    housing();
    SDL_RenderPresent(renderer);
}

static bool inside(float x, float y, float rx, float ry, float rw, float rh)
{
    return x >= rx && x < rx + rw && y >= ry && y < ry + rh;
}

void ce150_view_mouse(SDL_Event *event, bool down)
{
    if (!renderer || event->button.button != SDL_BUTTON_LEFT)
        return;
    if (!down) {
        ce150_set_feed(0);
        return;
    }
    SDL_ConvertEventToRenderCoordinates(renderer, event);
    {
        float x = event->button.x, y = event->button.y;
        if (inside(x, y, FEED_X, FEED_Y, FEED_S, FEED_S))
            ce150_set_feed(1);
        else if (inside(x, y, SW_REMOTE_X, SW_Y, SW_W, SW_H))
            ce150_set_remote(!ce150_get_remote());
        else if (inside(x, y, SW_PRINT_X, SW_Y, SW_W, SW_H))
            ce150_set_print(!ce150_get_print());
    }
}

void ce150_view_key(const SDL_KeyboardEvent *key)
{
    if (key->key == SDLK_S) {
        int ymin, ymax, h, k = 4;               /* 4 pixels for each step */
        cairo_surface_t *c;
        ce150_save_svg("ce150-paper.svg");
        ce150_paper_extent(&ymin, &ymax);
        h = ymax - ymin + 24;
        c = render_paper(ymin - 8, h, PAPER_W * k, h * k);
        if (c) {
            if (cairo_surface_write_to_png(c, "ce150-paper.png") != CAIRO_STATUS_SUCCESS)
                fprintf(stderr, "ce150-paper.png: cannot write\n");
            cairo_surface_destroy(c);
        }
        fprintf(stderr, "Info: saved ce150-paper.svg and ce150-paper.png\n");
    }
}

void ce150_view_close(void)
{
    if (texture)
        SDL_DestroyTexture(texture);
    if (renderer)
        SDL_DestroyRenderer(renderer);
    if (window)
        SDL_DestroyWindow(window);
    texture = NULL;
    renderer = NULL;
    window = NULL;
}
