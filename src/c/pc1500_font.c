/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "pc1500_font.h"

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"

/* First file found wins. */
static const char *const kPaths[FONT_COUNT][8] = {
    [FONT_KEY] = {
        "/System/Library/Fonts/Supplemental/Arial Narrow Bold.ttf",
        "/Library/Fonts/Arial Narrow Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Bold.ttf",
        "/usr/share/fonts/truetype/liberation2/LiberationSansNarrow-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf",
        "C:/Windows/Fonts/ARIALNB.TTF",
    },
    [FONT_BOLD] = {
        "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
        "/Library/Fonts/Arial Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation2/LiberationSans-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "C:/Windows/Fonts/arialbd.ttf",
    },
    [FONT_PLAIN] = {
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/Library/Fonts/Arial.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "C:/Windows/Fonts/arial.ttf",
    },
};

typedef struct {
    bool ok;
    void *data;
    stbtt_fontinfo info;
    int ascent;          /* font units */
    int cap;             /* cap height, font units */
} Face;

static Face faces[FONT_COUNT];

typedef struct {
    enum font_face face;
    float cap, pxs;
    char text[160];
    SDL_Texture *tex;
    int w, h;            /* texture pixels */
    float caps_top;      /* pixels from the texture top to the caps top */
    float ink_x0, ink_y0, ink_x1, ink_y1;   /* ink box, pixels */
} Entry;

#define CACHE_SIZE 512
static Entry cache[CACHE_SIZE];
static int cache_used;
static float cache_pxs;

static bool load_face(Face *f, const char *path)
{
    size_t size;
    void *data = SDL_LoadFile(path, &size);
    if (!data)
        return false;
    if (!stbtt_InitFont(&f->info, data, stbtt_GetFontOffsetForIndex(data, 0))) {
        SDL_free(data);
        return false;
    }
    int x0, y0, x1, y1, descent, gap;
    stbtt_GetFontVMetrics(&f->info, &f->ascent, &descent, &gap);
    f->cap = stbtt_GetCodepointBox(&f->info, 'H', &x0, &y0, &x1, &y1) ? y1 : f->ascent * 7 / 10;
    f->data = data;
    f->ok = true;
    return true;
}

bool font_init(void)
{
    bool any = false;
    for (int i = 0; i < FONT_COUNT; i++)
        for (int p = 0; p < 8 && kPaths[i][p] && !faces[i].ok; p++)
            any |= load_face(&faces[i], kPaths[i][p]);
    if (!any)
        return false;
    /* A missing face borrows one that loaded. */
    for (int i = 0; i < FONT_COUNT; i++)
        for (int j = 0; !faces[i].ok && j < FONT_COUNT; j++)
            if (faces[j].ok)
                faces[i] = faces[j];
    return true;
}

static const Face *face_of(enum font_face face)
{
    return (face < FONT_COUNT && faces[face].ok) ? &faces[face] : NULL;
}

/* Next code point of a UTF-8 string. */
static unsigned utf8_next(const unsigned char **s)
{
    const unsigned char *p = *s;
    unsigned c = *p++;
    int more = 0;
    if (c >= 0xF0)      { c &= 0x07; more = 3; }
    else if (c >= 0xE0) { c &= 0x0F; more = 2; }
    else if (c >= 0xC0) { c &= 0x1F; more = 1; }
    while (more-- && (*p & 0xC0) == 0x80)
        c = (c << 6) | (*p++ & 0x3F);
    *s = p;
    return c;
}

/* Logical units to output pixels. */
static float output_scale(SDL_Renderer *r)
{
    int lw, lh;
    SDL_RendererLogicalPresentation mode;
    SDL_FRect rect;
    if (SDL_GetRenderLogicalPresentation(r, &lw, &lh, &mode) && lw > 0 &&
        SDL_GetRenderLogicalPresentationRect(r, &rect) && rect.w > 0)
        return rect.w / lw;
    return 1.0f;
}

static Entry *render(SDL_Renderer *r, enum font_face face, float cap,
                     float pxs, const char *text)
{
    const Face *f = face_of(face);
    if (!f || strlen(text) >= sizeof cache[0].text)
        return NULL;

    /* A small change of scale reuses the textures: SDL scales them. Rasterizing all the text
       at every step of a drag resize is too slow. */
    if (cache_pxs > 0 && pxs > cache_pxs * 0.88f && pxs < cache_pxs * 1.14f)
        pxs = cache_pxs;
    if (pxs != cache_pxs) {           /* window resized: start again */
        for (int i = 0; i < cache_used; i++)
            SDL_DestroyTexture(cache[i].tex);
        cache_used = 0;
        cache_pxs = pxs;
    }
    for (int i = 0; i < cache_used; i++)
        if (cache[i].face == face && cache[i].cap == cap &&
            !strcmp(cache[i].text, text))
            return &cache[i];
    if (cache_used == CACHE_SIZE) {
        for (int i = 0; i < cache_used; i++)
            SDL_DestroyTexture(cache[i].tex);
        cache_used = 0;
    }

    float sc = cap * pxs / f->cap;    /* font units to pixels */
    unsigned cps[160];
    int n = 0;
    for (const unsigned char *p = (const unsigned char *)text; *p && n < 160; )
        cps[n++] = utf8_next(&p);

    /* Pen positions and size. */
    float pen[160], x = 2;
    int x_max = 0;
    for (int i = 0; i < n; i++) {
        int adv, lsb, x0, y0, x1, y1;
        pen[i] = x;
        stbtt_GetCodepointHMetrics(&f->info, cps[i], &adv, &lsb);
        stbtt_GetCodepointBitmapBox(&f->info, cps[i], sc, sc, &x0, &y0, &x1, &y1);
        if ((int)x + x1 > x_max)
            x_max = (int)x + x1;
        x += adv * sc;
        if (i + 1 < n)
            x += stbtt_GetCodepointKernAdvance(&f->info, cps[i], cps[i + 1]) * sc;
    }
    int ascent, descent, gap;
    stbtt_GetFontVMetrics(&f->info, &ascent, &descent, &gap);
    int base = (int)ceilf(ascent * sc) + 1;
    int w = (int)ceilf(fmaxf(x, (float)x_max)) + 3;
    int h = base + (int)ceilf(-descent * sc) + 2;

    unsigned char *alpha = calloc((size_t)w * h, 1);
    if (!alpha)
        return NULL;
    for (int i = 0; i < n; i++) {
        int x0, y0, x1, y1;
        float shift = pen[i] - floorf(pen[i]);
        stbtt_GetCodepointBitmapBoxSubpixel(&f->info, cps[i], sc, sc, shift, 0,
                                            &x0, &y0, &x1, &y1);
        int gw = x1 - x0, gh = y1 - y0;
        if (gw <= 0 || gh <= 0)
            continue;
        unsigned char *g = calloc((size_t)gw * gh, 1);
        if (!g)
            continue;
        stbtt_MakeCodepointBitmapSubpixel(&f->info, g, gw, gh, gw, sc, sc,
                                          shift, 0, cps[i]);
        for (int yy = 0; yy < gh; yy++)
            for (int xx = 0; xx < gw; xx++) {
                int px = (int)floorf(pen[i]) + x0 + xx, py = base + y0 + yy;
                if (px < 0 || py < 0 || px >= w || py >= h)
                    continue;
                unsigned char *d = &alpha[py * w + px];
                if (g[yy * gw + xx] > *d)
                    *d = g[yy * gw + xx];
            }
        free(g);
    }

    SDL_Surface *s = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32);
    Entry *e = NULL;
    if (s) {
        int ix0 = w, iy0 = h, ix1 = 0, iy1 = 0;
        for (int yy = 0; yy < h; yy++) {
            Uint8 *row = (Uint8 *)s->pixels + yy * s->pitch;
            for (int xx = 0; xx < w; xx++) {
                Uint8 a = alpha[yy * w + xx];
                row[4 * xx + 0] = 255;
                row[4 * xx + 1] = 255;
                row[4 * xx + 2] = 255;
                row[4 * xx + 3] = a;
                if (a > 64) {
                    if (xx < ix0) ix0 = xx;
                    if (xx > ix1) ix1 = xx;
                    if (yy < iy0) iy0 = yy;
                    if (yy > iy1) iy1 = yy;
                }
            }
        }
        SDL_Texture *t = SDL_CreateTextureFromSurface(r, s);
        if (t) {
            SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
            SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
            e = &cache[cache_used++];
            e->face = face;
            e->cap = cap;
            e->pxs = pxs;
            strcpy(e->text, text);
            e->tex = t;
            e->w = w;
            e->h = h;
            e->caps_top = base - f->cap * sc;
            if (ix1 < ix0) { ix0 = ix1 = w / 2; iy0 = iy1 = h / 2; }
            e->ink_x0 = (float)ix0;
            e->ink_y0 = (float)iy0;
            e->ink_x1 = ix1 + 1.0f;
            e->ink_y1 = iy1 + 1.0f;
        }
        SDL_DestroySurface(s);
    }
    free(alpha);
    return e;
}

static void blit(SDL_Renderer *r, const Entry *e, float x, float y,
                 float pxs, SDL_Color c)
{
    SDL_FRect dst = { x, y, e->w / pxs, e->h / pxs };
    SDL_SetTextureColorMod(e->tex, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(e->tex, c.a);
    SDL_RenderTexture(r, e->tex, NULL, &dst);
}

bool font_draw(SDL_Renderer *r, enum font_face face, float x, float y,
               float cap, enum font_align align, const char *utf8,
               SDL_Color colour)
{
    float pxs = output_scale(r);
    const Entry *e = render(r, face, cap, pxs, utf8);
    if (!e)
        return false;
    pxs = e->pxs;
    float ox;                          /* left edge of the texture */
    if (align == ALIGN_LEFT)
        ox = x - 2 / pxs;                  /* pen origin at x */
    else if (align == ALIGN_CENTRE)
        ox = x - (e->ink_x0 + e->ink_x1) / 2 / pxs;
    else
        ox = x - e->ink_x1 / pxs;
    blit(r, e, ox, y - e->caps_top / pxs, pxs, colour);
    return true;
}

bool font_draw_centred(SDL_Renderer *r, enum font_face face, float cx,
                       float cy, float cap, const char *utf8,
                       SDL_Color colour)
{
    float pxs = output_scale(r);
    const Entry *e = render(r, face, cap, pxs, utf8);
    if (!e)
        return false;
    pxs = e->pxs;
    float ix = (e->ink_x0 + e->ink_x1) / 2 / pxs;
    float iy = (e->ink_y0 + e->ink_y1) / 2 / pxs;
    blit(r, e, cx - ix, cy - iy, pxs, colour);
    return true;
}

float font_width(enum font_face face, float cap, const char *utf8)
{
    const Face *f = face_of(face);
    if (!f)
        return 0;
    float sc = cap / f->cap, x = 0;
    unsigned prev = 0;
    for (const unsigned char *p = (const unsigned char *)utf8; *p; ) {
        unsigned c = utf8_next(&p);
        int adv, lsb;
        if (prev)
            x += stbtt_GetCodepointKernAdvance(&f->info, prev, c) * sc;
        stbtt_GetCodepointHMetrics(&f->info, c, &adv, &lsb);
        x += adv * sc;
        prev = c;
    }
    return x;
}
