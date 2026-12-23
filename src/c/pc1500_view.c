/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

#include <stdio.h>
#include <string.h>
#include "pc1500_view.h"
#include "pc1500_keys.h"
#include "pc1500_font.h"
#include "cpu_main.h"

/* LCD drawing, laid out after photos of a real PC-1500 display.

   Coordinates are in "LCD units": the photo's pixels, with the whole
   frame (bezel and glass) LCD_W x LCD_H. lcd_fill places this frame
   in the window of the calculator. */

#define LCD_W  2196
#define LCD_H   270
#define GLASS_X    44
#define GLASS_Y    32
#define GLASS_W  2108
#define GLASS_H   202

/* Dot matrix: 156 columns x 7 rows. Positions are dot centres. */
#define DOT_X0   (GLASS_X + 114.0f)
#define DOT_Y0   (GLASS_Y +  85.0f)
#define DOT_DX    12.4f
#define DOT_DY    13.3f
#define DOT_W      9.2f
#define DOT_H      9.8f

/* Legends: a 5x7 font, letters 26 units high on a 24-unit advance. */
#define LEGEND_Y   (GLASS_Y + 42.0f)
#define LEGEND_PX   3.9f
#define LEGEND_PY   3.7f
#define LEGEND_ADV 24.0f

static const SDL_Color kBezel = { 190, 191, 176, 255 };
static const SDL_Color kGlass = { 148, 146, 120, 255 };
static const SDL_Color kInk   = {  66,  68,  60, 255 };

static void set_color(SDL_Renderer *r, SDL_Color c)
{
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

/* Where the LCD frame sits in the window: origin and scale. */
static float lcd_ox, lcd_oy, lcd_k = 1.0f;

static void lcd_fill(SDL_Renderer *r, float x, float y, float w, float h)
{
    SDL_FRect rect = { lcd_ox + x * lcd_k, lcd_oy + y * lcd_k, w * lcd_k, h * lcd_k };
    SDL_RenderFillRect(r, &rect);
}

static void lcd_frame(SDL_Renderer *renderer)
{
    set_color(renderer, kBezel);
    lcd_fill(renderer, 0, 0, LCD_W, LCD_H);
    set_color(renderer, kGlass);
    lcd_fill(renderer, GLASS_X, GLASS_Y, GLASS_W, GLASS_H);

    /* Shadow of the bezel on the glass, along the top and left edges. */
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < 24; i++) {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, (Uint8)(110 - i * 110 / 24));
        lcd_fill(renderer, GLASS_X, GLASS_Y + i, GLASS_W, 1);
        lcd_fill(renderer, GLASS_X + i, GLASS_Y + i + 1, 1, GLASS_H - i - 1);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

/* The distance of two dots in pixels: the whole number if it is within 2%. */
static float lcd_pitch(float exact)
{
    float whole = SDL_roundf(exact);
    return whole >= 1 && SDL_fabsf(whole - exact) <= 0.02f * exact ? whole : exact;
}

/* The display RAM holds the 156 columns in two halves of 78. Column j of
   a half uses two bytes: the low nibbles give rows 0-3 of the left half,
   the high nibbles give rows 0-3 of the right half; the second byte gives
   rows 4-7. Row 7 is not on the glass. */
static void lcd_dots(SDL_Renderer *renderer, const uint64_t *display)
{
    /* Dots on whole output pixels, drawn in output pixels with the logical
       presentation off. When the photo's pitch is near a whole number, one
       pitch for the whole matrix makes every gap the same. Else the pitch
       keeps its fraction, so that the matrix keeps its size and stays on
       the glass in a small window. The matrix keeps its centre. */
    int lw, lh;
    SDL_RendererLogicalPresentation mode;
    SDL_FRect area;
    float pxs = 1.0f, ax = 0, ay = 0;
    if (SDL_GetRenderLogicalPresentation(renderer, &lw, &lh, &mode) && lw > 0 &&
        SDL_GetRenderLogicalPresentationRect(renderer, &area) && area.w > 0) {
        pxs = area.w / lw;
        ax = area.x;
        ay = area.y;
    }
    float k = lcd_k * pxs;                     /* LCD units to pixels */
    float pitch_x = lcd_pitch(DOT_DX * k);
    float pitch_y = lcd_pitch(DOT_DY * k);
    int dot_w = SDL_max(1, (int)SDL_lroundf(DOT_W * k));
    int dot_h = SDL_max(1, (int)SDL_lroundf(DOT_H * k));
    if (pitch_x >= 2) dot_w = SDL_min(dot_w, (int)pitch_x - 1);
    if (pitch_y >= 2) dot_h = SDL_min(dot_h, (int)pitch_y - 1);

    /* Centre of the matrix: between columns 0 and 155, on row 3. */
    float cx = ax + (lcd_ox + (DOT_X0 + 155 * DOT_DX / 2) * lcd_k) * pxs;
    float cy = ay + (lcd_oy + (DOT_Y0 + 3 * DOT_DY) * lcd_k) * pxs;
    int x0 = (int)SDL_lroundf(cx - 155 * pitch_x / 2.0f - dot_w / 2.0f);
    int y0 = (int)SDL_lroundf(cy - 3 * pitch_y - dot_h / 2.0f);

    if (lw > 0)
        SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
    set_color(renderer, kInk);
    for (int j = 0; j < 78; j++) {
        int base = (j < 39) ? 2 * j : 2 * (j - 39) + 80;
        for (int bit = 0; bit < 8; bit++) {
            int col = (bit < 4) ? j : j + 78;
            for (int b = 0; b < 2; b++) {
                int row = (bit % 4) + 4 * b;
                if (row == 7 || !((display[base + b] >> bit) & 1))
                    continue;
                SDL_FRect dot = { (float)(x0 + SDL_lroundf(col * pitch_x)),
                                  (float)(y0 + SDL_lroundf(row * pitch_y)),
                                  (float)dot_w, (float)dot_h };
                SDL_RenderFillRect(renderer, &dot);
            }
        }
    }
    if (lw > 0)
        SDL_SetRenderLogicalPresentation(renderer, lw, lh, mode);
}

/* The letters the legends use, 5x7, one byte per row, bit 4 on the left. */
static const struct { char c; Uint8 rows[7]; } kFont[] = {
    { 'A', { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
    { 'B', { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E } },
    { 'D', { 0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E } },
    { 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } },
    { 'F', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 } },
    { 'G', { 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F } },
    { 'H', { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
    { 'I', { 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { 'L', { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F } },
    { 'M', { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 } },
    { 'N', { 0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11 } },
    { 'O', { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'P', { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 } },
    { 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } },
    { 'S', { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } },
    { 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } },
    { 'U', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'V', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04 } },
    { 'Y', { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 } },
};

static void legend_text(SDL_Renderer *r, float x, const char *s)
{
    if (font_draw(r, FONT_BOLD, lcd_ox + (GLASS_X + x) * lcd_k,
                  lcd_oy + LEGEND_Y * lcd_k, 26 * lcd_k, ALIGN_LEFT, s, kInk))
        return;
    for (; *s; s++, x += LEGEND_ADV)
        for (size_t f = 0; f < sizeof kFont / sizeof kFont[0]; f++) {
            if (kFont[f].c != *s)
                continue;
            for (int y = 0; y < 7; y++)
                for (int b = 0; b < 5; b++)
                    if (kFont[f].rows[y] & (0x10 >> b))
                        lcd_fill(r, GLASS_X + x + b * LEGEND_PX,
                             LEGEND_Y + y * LEGEND_PY, LEGEND_PX, LEGEND_PY);
            break;
        }
}

/* 8x7 bitmaps, one byte per row, MSB on the left. */
static const Uint8 kKa[7] = { 0x20, 0xFC, 0x24, 0x24, 0x44, 0x44, 0x9C };
static const Uint8 kNa[7] = { 0x10, 0xFE, 0x10, 0x10, 0x20, 0x40, 0x80 };

static void legend_glyph(SDL_Renderer *r, float x, const Uint8 *rows)
{
    for (int y = 0; y < 7; y++)
        for (int b = 0; b < 8; b++)
            if (rows[y] & (0x80 >> b))
                lcd_fill(r, GLASS_X + x + b * 2.75f, LEGEND_Y + y * LEGEND_PY,
                     2.75f, LEGEND_PY);
}

/* Roman numeral with n strokes and serif bars, as on the glass. */
static void legend_roman(SDL_Renderer *r, float x, int n)
{
    const float stroke = 4, gap = 5, bar = 3, h = 26;
    float w = n * stroke + (n - 1) * gap + 6;
    lcd_fill(r, GLASS_X + x, LEGEND_Y, w, bar);
    lcd_fill(r, GLASS_X + x, LEGEND_Y + h - bar, w, bar);
    for (int i = 0; i < n; i++)
        lcd_fill(r, GLASS_X + x + 3 + i * (stroke + gap), LEGEND_Y, stroke, h);
}

/* Annunciators, 764EH and 764FH. x is from the left edge of the glass.
   SHIFT to III are where the photos show them; BUSY and DEF were not lit
   in the photos and sit in the gaps the Service Manual's order leaves. */
static void lcd_legends(SDL_Renderer *renderer, const uint64_t *display)
{
    Uint8 s1 = display[0x4E];
    Uint8 s2 = display[0x4F];

    set_color(renderer, kInk);
    if (s1 & 0x01) legend_text(renderer,  140, "BUSY");
    if (s1 & 0x02) legend_text(renderer,  286, "SHIFT");
    if (s1 & 0x04) { legend_glyph(renderer, 445, kKa);
                     legend_glyph(renderer, 467, kNa); }
    if (s1 & 0x08) legend_text(renderer,  540, "SMALL");
    if (s2 & 0x01) legend_text(renderer,  779, "DE");
    if (s2 & 0x02) legend_text(renderer,  829, "G");
    if (s2 & 0x04) legend_text(renderer,  854, "RAD");
    if (s2 & 0x40) legend_text(renderer, 1074, "RUN");
    if (s2 & 0x20) legend_text(renderer, 1223, "PRO");
    if (s2 & 0x10) legend_text(renderer, 1373, "RESERVE");
    if (s1 & 0x80) legend_text(renderer, 1630, "DEF");
    if (s1 & 0x40) legend_roman(renderer, 1788, 1);
    if (s1 & 0x20) legend_roman(renderer, 1804, 2);
    if (s1 & 0x10) legend_roman(renderer, 1832, 3);
}


/* Calculator and keyboard, laid out after a photo of a PC-1500 (view
   units, VIEW_W x VIEW_H). The look is simplified: flat colours, plain
   rounded keys. The host key of a PC-1500 key is in a blue badge under
   it. */

enum key_style { K_DARK, K_LIGHT, K_ORANGE, K_RED };

enum symbol {
    S_NONE, S_LEFT, S_RIGHT, S_UP, S_DOWN, S_UPDOWN,
};

typedef struct {
    float x, y, w, h;
    enum key_style style;
    const char *cap;       /* text on the key (UTF-8) */
    enum symbol symbol;    /* or a symbol on the key */
    const char *above;     /* legend above the key (UTF-8) */
    bool above_red;
    const char *host;      /* host key, when it is not the legend */
    int code;              /* PC-1500 key code, or VIEW_KEY_ON */
} KeyCap;

#define KEY_W 86
#define KEY_H 56

#define LETTER(x, y, c, code) { x, y, KEY_W, KEY_H, K_DARK, c, S_NONE, NULL, false, NULL, code }
#define PAD(x, y, c, above, code) { x, y, KEY_W, KEY_H, K_LIGHT, c, S_NONE, above, false, NULL, code }
#define FKEY(x, above, host, code) { x - 43, 350, KEY_W, 45, K_LIGHT, NULL, S_NONE, above, false, host, code }

static const KeyCap kKeys[] = {
    { 103, 348, 84, 46, K_LIGHT, "DEF", S_NONE, NULL, false, "F9", PC1500_DEF },
    FKEY( 401, "!",  "F1", PC1500_F1),
    FKEY( 565, "\"", "F2", PC1500_F2),
    FKEY( 729, "#",  "F3", PC1500_F3),
    FKEY( 891, "$",  "F4", PC1500_F4),
    FKEY(1053, "%",  "F5", PC1500_F5),
    FKEY(1215, "&",  "F6", PC1500_F6),
    { 1450, 352, 86, 46, K_ORANGE, "SHIFT", S_NONE, NULL, false, "Tab", PC1500_SHIFT },
    { 1700, 353, 86, 47, K_DARK, "OFF", S_NONE, NULL, false, "Shift+F12", PC1500_OFF },
    { 1825, 353, 86, 47, K_DARK, "ON", S_NONE, "BREAK", false, "F12", VIEW_KEY_ON },

    LETTER( 100, 457, "Q", PC1500_Q), LETTER( 222, 457, "W", PC1500_W),
    LETTER( 346, 457, "E", PC1500_E), LETTER( 470, 457, "R", PC1500_R),
    LETTER( 593, 457, "T", PC1500_T), LETTER( 716, 457, "Y", PC1500_Y),
    LETTER( 838, 457, "U", PC1500_U), LETTER( 960, 457, "I", PC1500_I),
    LETTER(1082, 457, "O", PC1500_O), LETTER(1203, 457, "P", PC1500_P),

    LETTER( 128, 556, "A", PC1500_A), LETTER( 250, 556, "S", PC1500_S),
    LETTER( 375, 556, "D", PC1500_D), LETTER( 498, 556, "F", PC1500_F),
    LETTER( 622, 556, "G", PC1500_G), LETTER( 745, 556, "H", PC1500_H),
    LETTER( 868, 556, "J", PC1500_J), LETTER( 990, 556, "K", PC1500_K),
    LETTER(1112, 556, "L", PC1500_L),

    LETTER( 187, 654, "Z", PC1500_Z), LETTER( 310, 654, "X", PC1500_X),
    LETTER( 434, 654, "C", PC1500_C), LETTER( 558, 654, "V", PC1500_V),
    LETTER( 683, 654, "B", PC1500_B), LETTER( 806, 654, "N", PC1500_N),
    LETTER( 928, 654, "M", PC1500_M),
    { 1050, 654, KEY_W, KEY_H, K_DARK, "(", S_NONE, "<", false, NULL, PC1500_LEFTPAREN },
    { 1173, 654, KEY_W, KEY_H, K_DARK, ")", S_NONE, ">", false, NULL, PC1500_RIGHTPAREN },

    { 183, 753, 87, KEY_H, K_LIGHT, "SML", S_NONE, NULL, false, "F10", PC1500_SML },
    { 307, 753, KEY_W, KEY_H, K_LIGHT, NULL, S_UPDOWN, NULL, false, "Shift+F10", PC1500_UPDOWN },
    { 431, 753, KEY_W, KEY_H, K_LIGHT, "RCL", S_NONE, NULL, false, "F11", PC1500_RCL },
    { 557, 753, 210, KEY_H, K_DARK, "SPACE", S_NONE, "^", false, "Space", PC1500_SPACE },
    { 805, 753, KEY_W, KEY_H, K_LIGHT, NULL, S_DOWN, "\xCF\x80", false, "\xE2\x86\x93", PC1500_DOWN },
    { 928, 753, KEY_W, KEY_H, K_LIGHT, NULL, S_UP, "\xE2\x88\x9A", false, "\xE2\x86\x91", PC1500_UP },
    { 1050, 753, 210, KEY_H, K_LIGHT, "ENTER", S_NONE, NULL, false, "Return", PC1500_ENTER },

    PAD(1328, 460, "7", NULL, PC1500_7), PAD(1452, 460, "8", NULL, PC1500_8),
    PAD(1577, 460, "9", NULL, PC1500_9), PAD(1702, 460, "/", "?", PC1500_SLASH),
    { 1828, 460, KEY_W, KEY_H, K_RED, "CL", S_NONE, "CA", true, "F7", PC1500_CL },
    PAD(1328, 560, "4", NULL, PC1500_4), PAD(1452, 560, "5", NULL, PC1500_5),
    PAD(1577, 560, "6", NULL, PC1500_6), PAD(1702, 560, "*", ":", PC1500_ASTERISK),
    { 1828, 560, KEY_W, KEY_H, K_LIGHT, "MODE", S_NONE, NULL, false, "F8", PC1500_MODE },
    PAD(1328, 660, "1", NULL, PC1500_1), PAD(1452, 660, "2", NULL, PC1500_2),
    PAD(1577, 660, "3", NULL, PC1500_3), PAD(1702, 660, "\xE2\x88\x92", ",", PC1500_MINUS),
    { 1828, 660, KEY_W, KEY_H, K_LIGHT, NULL, S_LEFT, "DEL", true, "\xE2\x86\x90", PC1500_LEFT },
    PAD(1328, 760, "0", NULL, PC1500_0), PAD(1452, 760, "\xE2\x80\xA2", NULL, PC1500_PERIOD),
    PAD(1577, 760, "=", "@", PC1500_EQUALS), PAD(1702, 760, "+", ";", PC1500_PLUS),
    { 1828, 760, KEY_W, KEY_H, K_LIGHT, NULL, S_RIGHT, "INS", true, "\xE2\x86\x92", PC1500_RIGHT },
};

static const SDL_Color kBackdrop  = {  36,  36,  36, 255 };
static const SDL_Color kCase      = { 200, 200, 196, 255 };
static const SDL_Color kCaseEdge  = {  64,  64,  62, 255 };
static const SDL_Color kPanel     = { 122, 110,  98, 255 };
static const SDL_Color kPanelTop  = { 184, 168, 140, 255 };
static const SDL_Color kPanelText = {  92,  78,  58, 255 };
static const SDL_Color kNameText  = { 226, 220, 210, 255 };
static const SDL_Color kLcdFrame  = { 214, 214, 208, 255 };
static const SDL_Color kFkeyPanel = { 178, 176, 170, 255 };
static const SDL_Color kDivider   = { 150, 148, 142, 255 };
static const SDL_Color kLegend    = {  34,  34,  34, 255 };
static const SDL_Color kRedText   = { 196,  36,  32, 255 };
static const SDL_Color kHostBg    = {  34,  92, 186, 255 };
static const SDL_Color kHostText  = { 255, 255, 255, 255 };

static const struct { SDL_Color skirt, face, text; } kStyle[] = {
    [K_DARK]   = { {  20,  18,  16, 255 }, {  58,  54,  50, 255 }, { 244, 244, 240, 255 } },
    [K_LIGHT]  = { {  70,  70,  68, 255 }, { 176, 174, 168, 255 }, {  22,  22,  22, 255 } },
    [K_ORANGE] = { { 120,  70,  10, 255 }, { 234, 160,  40, 255 }, {  28,  18,   8, 255 } },
    [K_RED]    = { {  90,  14,  14, 255 }, { 200,  38,  36, 255 }, { 250, 246, 242, 255 } },
};

static SDL_FColor fcolor(SDL_Color c)
{
    return (SDL_FColor){ c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f };
}

/* Convex polygon, as a triangle fan. */
static void fill_poly(SDL_Renderer *r, const float *xy, int n, SDL_Color c)
{
    SDL_Vertex v[64];
    int idx[3 * 62];
    if (n > 64)
        n = 64;
    for (int i = 0; i < n; i++)
        v[i] = (SDL_Vertex){ { xy[2 * i], xy[2 * i + 1] }, fcolor(c), { 0, 0 } };
    for (int i = 1; i + 1 < n; i++) {
        idx[3 * (i - 1)] = 0;
        idx[3 * (i - 1) + 1] = i;
        idx[3 * (i - 1) + 2] = i + 1;
    }
    SDL_RenderGeometry(r, NULL, v, n, idx, 3 * (n - 2));
}

static void fill_round(SDL_Renderer *r, float x, float y, float w, float h,
                       float rad, SDL_Color c)
{
    float xy[2 * 40];
    int n = 0;
    const float cx[4] = { x + w - rad, x + rad, x + rad, x + w - rad };
    const float cy[4] = { y + rad, y + rad, y + h - rad, y + h - rad };
    for (int k = 0; k < 4; k++)
        for (int i = 0; i <= 8; i++) {
            float a = (k * 90 + i * 90 / 8.0f) * SDL_PI_F / 180;
            xy[2 * n] = cx[k] + rad * SDL_cosf(a);
            xy[2 * n + 1] = cy[k] - rad * SDL_sinf(a);
            n++;
        }
    fill_poly(r, xy, n, c);
}

static void fill(SDL_Renderer *r, float x, float y, float w, float h, SDL_Color c)
{
    set_color(r, c);
    SDL_FRect rect = { x, y, w, h };
    SDL_RenderFillRect(r, &rect);
}

static void triangle(SDL_Renderer *r, float x0, float y0, float x1, float y1,
                     float x2, float y2, SDL_Color c)
{
    const float xy[6] = { x0, y0, x1, y1, x2, y2 };
    fill_poly(r, xy, 3, c);
}

/* Text: TrueType when a font was found, else SDL's 8x8 debug font. */
static void text(SDL_Renderer *r, enum font_face f, float x, float y,
                 float cap, enum font_align align, const char *s, SDL_Color c)
{
    if (font_draw(r, f, x, y, cap, align, s, c))
        return;
    float k = cap / 7, w = strlen(s) * 8 * k;
    if (align == ALIGN_CENTRE) x -= w / 2;
    else if (align == ALIGN_RIGHT) x -= w;
    set_color(r, c);
    SDL_SetRenderScale(r, k, k);
    SDL_RenderDebugText(r, x / k, y / k, s);
    SDL_SetRenderScale(r, 1.0f, 1.0f);
}

static void text_centred(SDL_Renderer *r, enum font_face f, float cx, float cy,
                         float cap, const char *s, SDL_Color c)
{
    if (!font_draw_centred(r, f, cx, cy, cap, s, c))
        text(r, f, cx, cy - cap / 2, cap, ALIGN_CENTRE, s, c);
}

static void symbol(SDL_Renderer *r, enum symbol s, float cx, float cy, SDL_Color c)
{
    switch (s) {
    case S_LEFT:
        triangle(r, cx - 13, cy, cx + 11, cy - 11, cx + 11, cy + 11, c);
        break;
    case S_RIGHT:
        triangle(r, cx + 13, cy, cx - 11, cy - 11, cx - 11, cy + 11, c);
        break;
    case S_UP:
        triangle(r, cx, cy - 14, cx - 11, cy - 1, cx + 11, cy - 1, c);
        fill(r, cx - 4, cy - 2, 8, 15, c);
        break;
    case S_DOWN:
        triangle(r, cx, cy + 14, cx - 11, cy + 1, cx + 11, cy + 1, c);
        fill(r, cx - 4, cy - 13, 8, 15, c);
        break;
    case S_UPDOWN:
        triangle(r, cx, cy - 15, cx - 10, cy - 3, cx + 10, cy - 3, c);
        triangle(r, cx, cy + 15, cx - 10, cy + 3, cx + 10, cy + 3, c);
        break;
    default:
        break;
    }
}

static void draw_case(SDL_Renderer *r)
{
    fill_round(r, 22, 8, 1956, 868, 22, kCaseEdge);
    fill_round(r, 28, 12, 1944, 858, 18, kCase);

    fill_round(r, 40, 28, 1920, 278, 8, kPanel);
    fill_round(r, 40, 28, 1920, 54, 8, kPanelTop);
    fill(r, 40, 70, 1920, 12, kPanelTop);
    text(r, FONT_PLAIN, 222, 47, 15, ALIGN_LEFT,
         "MEMORY SAFE GUARD / AUTO POWER OFF", kPanelText);
    text(r, FONT_PLAIN, 1745, 196, 20, ALIGN_CENTRE, "PC-1500", kNameText);
    text(r, FONT_PLAIN, 1745, 230, 20, ALIGN_CENTRE, "POCKET COMPUTER", kNameText);

    /* Tray of the function keys, with its dividers. */
    fill(r, 297, 278, 1021, 139, kFkeyPanel);
    static const float div[] = { 483, 648, 811, 973, 1135 };
    for (size_t i = 0; i < sizeof div / sizeof div[0]; i++)
        fill(r, div[i], 278, 2, 139, kDivider);

    /* Frame of the LCD. */
    fill_round(r, 216, 102, 1240, 176, 6, kCaseEdge);
    fill_round(r, 219, 105, 1234, 170, 4, kLcdFrame);

    /* POWER, and its line under OFF and ON. */
    text(r, FONT_PLAIN, 1575, 408, 15, ALIGN_LEFT, "POWER", kLegend);
    fill(r, 1573, 430, 340, 2, kLegend);
}

static void draw_key(SDL_Renderer *r, const KeyCap *k, bool down)
{
    const float rad = 7;
    float dy = down ? 3 : 0;
    float cx = k->x + k->w / 2;

    if (!down) {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        fill_round(r, k->x + 2, k->y + 5, k->w, k->h, rad, (SDL_Color){ 0, 0, 0, 80 });
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    }

    /* Skirt, then the top face (the skirt shows more at the bottom). */
    SDL_Color face = kStyle[k->style].face;
    if (down) {
        face.r = (Uint8)(face.r * 4 / 5);
        face.g = (Uint8)(face.g * 4 / 5);
        face.b = (Uint8)(face.b * 4 / 5);
    }
    fill_round(r, k->x, k->y + dy, k->w, k->h - dy, rad, kStyle[k->style].skirt);
    fill_round(r, k->x + 5, k->y + dy + 3, k->w - 10, k->h - dy - 11, rad - 2, face);

    float cy = k->y + dy + 3 + (k->h - dy - 11) / 2;
    SDL_Color ink = kStyle[k->style].text;
    if (k->cap) {
        size_t n = strlen(k->cap);
        float cap = (n == 1 || (unsigned char)k->cap[0] >= 0x80) ? 26
                  : (k->w > 150 ? 21 : (n <= 3 ? 21 : 18));
        text_centred(r, FONT_KEY, cx, cy, cap, k->cap, ink);
    } else {
        symbol(r, k->symbol, cx, cy, ink);
    }

    if (k->above)
        text(r, FONT_KEY, cx, k->y - 22, 17, ALIGN_CENTRE, k->above,
             k->above_red ? kRedText : kLegend);

    if (k->host) {
        bool arrow = (unsigned char)k->host[0] >= 0x80;
        float w = arrow ? 20 : font_width(FONT_KEY, 15, k->host);
        if (w == 0)
            w = strlen(k->host) * 17.0f;
        /* The right-hand column has its badges beside the keys: the
           space under them holds the red legends. */
        float bx = cx, by = k->y + k->h + 2;
        if (k->x >= 1820) {
            bx = k->x + k->w + 8 + w / 2 + 6 - 4;
            by = k->y + (k->h - 24) / 2;
        }
        fill_round(r, bx - w / 2 - 6, by, w + 12, 24, 5, kHostBg);
        if (arrow)
            text_centred(r, FONT_KEY, bx, by + 12, 22, k->host, kHostText);
        else
            text(r, FONT_KEY, bx, by + 4.5f, 15, ALIGN_CENTRE, k->host, kHostText);
    }
}

static bool key_down(const KeyCap *k, uint64_t held, bool on)
{
    return (k->code == VIEW_KEY_ON) ? on : (held & KEYS_BIT(k->code)) != 0;
}

static void draw_keyboard(SDL_Renderer *r)
{
    uint64_t held = keys_held();
    bool on = keys_on();

    for (size_t i = 0; i < sizeof kKeys / sizeof kKeys[0]; i++)
        draw_key(r, &kKeys[i], key_down(&kKeys[i], held, on));

    float x = 100, y = 840;
    fill_round(r, x - 6, y - 5, 64, 24, 5, kHostBg);
    text(r, FONT_KEY, x + 26, y, 15, ALIGN_CENTRE, "Host", kHostText);
    text(r, FONT_PLAIN, x + 70, y, 15, ALIGN_LEFT,
         "host key for the PC-1500 key above.   Delete: DEL   Insert: INS   "
         "Backspace: \xE2\x86\x90   Ctrl+F12: ALL RESET   Click a key to press it.",
         kLegend);
}

int view_key_at(float x, float y)
{
    for (size_t i = 0; i < sizeof kKeys / sizeof kKeys[0]; i++) {
        const KeyCap *k = &kKeys[i];
        if (x >= k->x && x < k->x + k->w && y >= k->y && y < k->y + k->h)
            return k->code;
    }
    return VIEW_KEY_NONE;
}

void view_draw(SDL_Renderer *renderer, const uint64_t *display)
{
    static bool fonts_tried;
    if (!fonts_tried) {
        fonts_tried = true;
        if (!font_init())
            fprintf(stderr, "No TrueType font found; using SDL's debug font.\n");
    }

    set_color(renderer, kBackdrop);
    SDL_RenderClear(renderer);

    draw_case(renderer);

    /* The LCD frame of the photos, fitted in the silver frame. */
    lcd_k = 1224.0f / LCD_W;
    lcd_ox = 224;
    lcd_oy = 110 + (160 - LCD_H * lcd_k) / 2;
    lcd_frame(renderer);
    lcd_dots(renderer, display);
    lcd_legends(renderer, display);

    draw_keyboard(renderer);
}
