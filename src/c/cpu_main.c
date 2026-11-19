/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/*
+---------------------+
|   Emulator Thread   |
|  (model_main)       |
|                     |
| writes: display     |
| reads:  keys (IN)   |
+----------+----------+
           |
           v
+---------------------+
|   Shared State      |
| (atomic / struct)   |
+----------+----------+
           |
           v
+---------------------+
|   SDL Frontend      |
|                     |
|  - Input            |
|  - Rendering        |
|  - Main loop        |
+---------------------+
*/


#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <stdio.h>
#include "cpu_rts.h"
#include "cpu_sail.h"
#include "cpu_main.h"
#include "pc1500_keys.h"

int model_main(int argc, char *argv[]);

/*
Keyboard. See "Emulator keys" in README.md.

Host keys with a fixed place (letters, keypad digits, arrows, F1-F11,
Enter, Space, Backspace) are held keys: the PC-1500 key is down while the
host key is down. F12 is ON/BREAK, held the same way but outside the
matrix: its level goes to LH5810 PB7. Ctrl+F12 is the ALL RESET switch. Digits and punctuation come from SDL_EVENT_TEXT_INPUT,
so they follow the host keyboard layout; each character becomes a tap
sequence (SHIFT then the key when the PC-1500 needs SHIFT). Host Shift is
only a modifier: it is never sent as the PC-1500 SHIFT key.
*/

enum key_action { KA_HELD, KA_TAP, KA_ON, KA_RESET };

typedef struct {
    SDL_Keycode key;
    SDL_Keymod mods;   /* required modifier: 0, SDL_KMOD_SHIFT or SDL_KMOD_CTRL */
    enum key_action action;
    int codes[2];      /* KA_HELD: codes[0]; KA_TAP: codes[0..n-1] */
    int n;
} KeyMapEntry;

#define HELD(k, c)       { k, 0, KA_HELD, { c, 0 }, 1 }
#define HELD_M(k, m, c)  { k, m, KA_HELD, { c, 0 }, 1 }
#define TAP1(k, m, a)    { k, m, KA_TAP, { a, 0 }, 1 }
#define TAP2(k, m, a, b) { k, m, KA_TAP, { a, b }, 2 }

/* The first entry that matches wins: entries with a modifier come first. */
static const KeyMapEntry kKeyMap[] = {
    { SDLK_F12, SDL_KMOD_CTRL, KA_RESET, { 0, 0 }, 0 },   /* ALL RESET switch */
    TAP1(SDLK_F12, SDL_KMOD_SHIFT, PC1500_OFF),
    { SDLK_F12, 0, KA_ON, { 0, 0 }, 0 },   /* ON/BREAK, outside the matrix */
    HELD_M(SDLK_F10, SDL_KMOD_SHIFT, PC1500_UPDOWN),

    HELD(SDLK_F1, PC1500_F1), HELD(SDLK_F2, PC1500_F2), HELD(SDLK_F3, PC1500_F3),
    HELD(SDLK_F4, PC1500_F4), HELD(SDLK_F5, PC1500_F5), HELD(SDLK_F6, PC1500_F6),
    HELD(SDLK_F7, PC1500_CL), HELD(SDLK_F8, PC1500_MODE), HELD(SDLK_F9, PC1500_DEF),
    HELD(SDLK_F10, PC1500_SML), HELD(SDLK_F11, PC1500_RCL),

    HELD(SDLK_UP, PC1500_UP), HELD(SDLK_DOWN, PC1500_DOWN),
    HELD(SDLK_LEFT, PC1500_LEFT), HELD(SDLK_RIGHT, PC1500_RIGHT),
    HELD(SDLK_BACKSPACE, PC1500_LEFT),
    HELD(SDLK_RETURN, PC1500_ENTER), HELD(SDLK_KP_ENTER, PC1500_ENTER),
    HELD(SDLK_SPACE, PC1500_SPACE),

    HELD(SDLK_KP_0, PC1500_0), HELD(SDLK_KP_1, PC1500_1), HELD(SDLK_KP_2, PC1500_2),
    HELD(SDLK_KP_3, PC1500_3), HELD(SDLK_KP_4, PC1500_4), HELD(SDLK_KP_5, PC1500_5),
    HELD(SDLK_KP_6, PC1500_6), HELD(SDLK_KP_7, PC1500_7), HELD(SDLK_KP_8, PC1500_8),
    HELD(SDLK_KP_9, PC1500_9),

    TAP1(SDLK_TAB, 0, PC1500_SHIFT),
    TAP2(SDLK_INSERT, 0, PC1500_SHIFT, PC1500_RIGHT),
    TAP2(SDLK_DELETE, 0, PC1500_SHIFT, PC1500_LEFT),
};

static const int kLetter[26] = {
    PC1500_A, PC1500_B, PC1500_C, PC1500_D, PC1500_E, PC1500_F, PC1500_G,
    PC1500_H, PC1500_I, PC1500_J, PC1500_K, PC1500_L, PC1500_M, PC1500_N,
    PC1500_O, PC1500_P, PC1500_Q, PC1500_R, PC1500_S, PC1500_T, PC1500_U,
    PC1500_V, PC1500_W, PC1500_X, PC1500_Y, PC1500_Z,
};

static const int kDigit[10] = {
    PC1500_0, PC1500_1, PC1500_2, PC1500_3, PC1500_4,
    PC1500_5, PC1500_6, PC1500_7, PC1500_8, PC1500_9,
};

/* The PC-1500 key presses that type c (service manual, section 6 key
   matrix: the shifted legend of a key needs SHIFT first). Returns the
   number of codes, 0 if the PC-1500 has no key for c. */
static int char_to_tap_actions(unsigned char c, int out[2])
{
    if (c >= 'a' && c <= 'z') { out[0] = kLetter[c - 'a']; return 1; }
    if (c >= 'A' && c <= 'Z') { out[0] = kLetter[c - 'A']; return 1; }
    if (c >= '0' && c <= '9') { out[0] = kDigit[c - '0']; return 1; }
    switch (c) {
        case '.': out[0] = PC1500_PERIOD; return 1;
        case '-': out[0] = PC1500_MINUS; return 1;
        case '*': out[0] = PC1500_ASTERISK; return 1;
        case '/': out[0] = PC1500_SLASH; return 1;
        case '+': out[0] = PC1500_PLUS; return 1;
        case '=': out[0] = PC1500_EQUALS; return 1;
        case '(': out[0] = PC1500_LEFTPAREN; return 1;
        case ')': out[0] = PC1500_RIGHTPAREN; return 1;
        case ' ': out[0] = PC1500_SPACE; return 1;
        case '\n': out[0] = PC1500_ENTER; return 1;
    }
    out[0] = PC1500_SHIFT;
    switch (c) {
        case '!': out[1] = PC1500_F1; return 2;
        case '"': out[1] = PC1500_F2; return 2;
        case '#': out[1] = PC1500_F3; return 2;
        case '$': out[1] = PC1500_F4; return 2;
        case '%': out[1] = PC1500_F5; return 2;
        case '&': out[1] = PC1500_F6; return 2;
        case '>': out[1] = PC1500_RIGHTPAREN; return 2;
        case '<': out[1] = PC1500_LEFTPAREN; return 2;
    }
    return 0;
}

/* The PC-1500 key held for each host scancode, -1 if none. A key-up
   releases the key that its key-down pressed, whatever the modifiers. */
static int held_by_scancode[SDL_SCANCODE_COUNT];
/* The last key-down was a mapped key: the text it makes is not typed again. */
static bool text_consumed;
/* F12 pressed ON: its key-up releases ON. */
static bool f12_is_on;

static const KeyMapEntry *find_key(SDL_Keycode key, SDL_Keymod mod)
{
    SDL_Keymod have = 0;
    if (mod & SDL_KMOD_SHIFT) have |= SDL_KMOD_SHIFT;
    if (mod & SDL_KMOD_CTRL) have |= SDL_KMOD_CTRL;
    for (size_t i = 0; i < SDL_arraysize(kKeyMap); i++) {
        const KeyMapEntry *e = &kKeyMap[i];
        if (e->key == key && (e->mods == 0 || (have & e->mods)))
            return e;
    }
    return NULL;
}

static void handle_key_down_input(const SDL_KeyboardEvent *ev)
{
    text_consumed = false;
    if (ev->key >= SDLK_A && ev->key <= SDLK_Z) {
        if (!ev->repeat) {
            int code = kLetter[ev->key - SDLK_A];
            held_by_scancode[ev->scancode] = code;
            keys_press(code);
        }
        text_consumed = true;
        return;
    }
    const KeyMapEntry *e = find_key(ev->key, ev->mod);
    if (!e)
        return;
    text_consumed = true;
    if (ev->repeat)
        return;
    switch (e->action) {
        case KA_HELD:
            held_by_scancode[ev->scancode] = e->codes[0];
            keys_press(e->codes[0]);
            break;
        case KA_TAP:
            keys_tap(e->codes, e->n);
            break;
        case KA_ON:
            f12_is_on = true;
            keys_set_on(1);
            break;
        case KA_RESET:
            keys_request_reset();
            break;
    }
}

static void handle_key_up_input(const SDL_KeyboardEvent *ev)
{
    int code = held_by_scancode[ev->scancode];
    if (code >= 0) {
        keys_release(code);
        held_by_scancode[ev->scancode] = -1;
    }
    if (ev->key == SDLK_F12 && f12_is_on) {
        f12_is_on = false;
        keys_set_on(0);
    }
}

static void handle_text_input(const char *text)
{
    if (text_consumed) {
        text_consumed = false;
        return;
    }
    for (const unsigned char *p = (const unsigned char *)text; *p; p++) {
        int codes[2];
        int n = char_to_tap_actions(*p, codes);
        if (n > 0)
            keys_tap(codes, n);
    }
}

/* LCD drawing, laid out after photos of a real PC-1500 display.

   Coordinates are in "frame units": the photo's pixels, with the whole
   frame (bezel and glass) FRAME_W x FRAME_H. The renderer scales the
   frame to the window (SDL logical presentation, letterboxed). */

#define FRAME_W  2196
#define FRAME_H   270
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

static void fill(SDL_Renderer *r, float x, float y, float w, float h)
{
    SDL_FRect rect = { x, y, w, h };
    SDL_RenderFillRect(r, &rect);
}

void render_frame(SDL_Renderer *renderer)
{
    set_color(renderer, kBezel);
    fill(renderer, 0, 0, FRAME_W, FRAME_H);
    set_color(renderer, kGlass);
    fill(renderer, GLASS_X, GLASS_Y, GLASS_W, GLASS_H);

    /* Shadow of the bezel on the glass, along the top and left edges. */
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < 24; i++) {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, (Uint8)(110 - i * 110 / 24));
        fill(renderer, GLASS_X, GLASS_Y + i, GLASS_W, 1);
        fill(renderer, GLASS_X + i, GLASS_Y + i + 1, 1, GLASS_H - i - 1);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

/* The display RAM holds the 156 columns in two halves of 78. Column j of
   a half uses two bytes: the low nibbles give rows 0-3 of the left half,
   the high nibbles give rows 0-3 of the right half; the second byte gives
   rows 4-7. Row 7 is not on the glass. */
void render_dot_matrix(SDL_Renderer *renderer, const AppState *state)
{
    set_color(renderer, kInk);
    for (int j = 0; j < 78; j++) {
        int base = (j < 39) ? 2 * j : 2 * (j - 39) + 80;
        for (int k = 0; k < 8; k++) {
            int col = (k < 4) ? j : j + 78;
            for (int b = 0; b < 2; b++) {
                int row = (k % 4) + 4 * b;
                if (row == 7 || !((state->display_buffer[base + b] >> k) & 1))
                    continue;
                fill(renderer,
                     DOT_X0 + col * DOT_DX - DOT_W / 2,
                     DOT_Y0 + row * DOT_DY - DOT_H / 2,
                     DOT_W, DOT_H);
            }
        }
    }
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
    for (; *s; s++, x += LEGEND_ADV)
        for (size_t f = 0; f < sizeof kFont / sizeof kFont[0]; f++) {
            if (kFont[f].c != *s)
                continue;
            for (int y = 0; y < 7; y++)
                for (int b = 0; b < 5; b++)
                    if (kFont[f].rows[y] & (0x10 >> b))
                        fill(r, GLASS_X + x + b * LEGEND_PX,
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
                fill(r, GLASS_X + x + b * 2.75f, LEGEND_Y + y * LEGEND_PY,
                     2.75f, LEGEND_PY);
}

/* Roman numeral with n strokes and serif bars, as on the glass. */
static void legend_roman(SDL_Renderer *r, float x, int n)
{
    const float stroke = 4, gap = 5, bar = 3, h = 26;
    float w = n * stroke + (n - 1) * gap + 6;
    fill(r, GLASS_X + x, LEGEND_Y, w, bar);
    fill(r, GLASS_X + x, LEGEND_Y + h - bar, w, bar);
    for (int i = 0; i < n; i++)
        fill(r, GLASS_X + x + 3 + i * (stroke + gap), LEGEND_Y, stroke, h);
}

/* Annunciators, 764EH and 764FH. x is from the left edge of the glass.
   SHIFT to III are where the photos show them; BUSY and DEF were not lit
   in the photos and sit in the gaps the Service Manual's order leaves. */
void render_symbol(SDL_Renderer *renderer, const AppState *state)
{
    Uint8 s1 = state->display_buffer[0x4E];
    Uint8 s2 = state->display_buffer[0x4F];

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

typedef struct {
    int argc;
    char **argv;
    AppState *state;
} ThreadContext;

int emulator_thread(void *arg)
{
    ThreadContext *ctx = arg;
    return model_main(ctx->argc, ctx->argv);
}

AppState state;
int main(int argc, char *argv[])
{
    lh5801_bind_pc1500();
    state.json_file = NULL;
    keys_reset();
    for (int i = 0; i < SDL_SCANCODE_COUNT; i++) held_by_scancode[i] = -1;
    for(int i = 0; i < 160; i++) {state.display_buffer[i] = 0;}

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("PC-1500", FRAME_W / 2, FRAME_H / 2,
                                          SDL_WINDOW_RESIZABLE);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_SetRenderLogicalPresentation(renderer, FRAME_W, FRAME_H,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);

    ThreadContext ctx = { argc, argv, &state };
    SDL_Thread *thread = SDL_CreateThread(emulator_thread, "emu", &ctx);
    if (!thread) {
        fprintf(stderr, "SDL_CreateThread failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_Event event;
    bool running = true;

    SDL_SetTextInputArea(window, NULL, 0);
    SDL_StartTextInput(window);

    while (running) {

        while (SDL_PollEvent(&event)) {
            switch(event.type) {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;
                case SDL_EVENT_TEXT_INPUT:
                    handle_text_input(event.text.text);
                    break;
                case SDL_EVENT_KEY_DOWN:
                    handle_key_down_input(&event.key);
                    break;
                case SDL_EVENT_KEY_UP:
                    handle_key_up_input(&event.key);
                    break;
                default:
                    break;
            }
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
        SDL_RenderClear(renderer);

        render_frame(renderer);
        render_dot_matrix(renderer, &state);
        render_symbol(renderer, &state);
        SDL_RenderPresent(renderer);

        SDL_Delay(1);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
