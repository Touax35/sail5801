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
#include <string.h>
#include "cpu_rts.h"
#include "cpu_sail.h"
#include "cpu_main.h"
#include "pc1500_keys.h"
#include "pc1500_view.h"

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
        case '?': out[1] = PC1500_SLASH; return 2;
        case ':': out[1] = PC1500_ASTERISK; return 2;
        case ',': out[1] = PC1500_MINUS; return 2;
        case ';': out[1] = PC1500_PLUS; return 2;
        case '@': out[1] = PC1500_EQUALS; return 2;
        case '^': out[1] = PC1500_SPACE; return 2;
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

/* Mouse: a click on a key of the picture presses it until the button
   is released, as a finger on the real key. */
static int mouse_key = VIEW_KEY_NONE;

static void handle_mouse_down(float x, float y)
{
    mouse_key = view_key_at(x, y);
    if (mouse_key == VIEW_KEY_ON)
        keys_set_on(1);
    else if (mouse_key >= 0)
        keys_press(mouse_key);
}

static void handle_mouse_up(void)
{
    if (mouse_key == VIEW_KEY_ON && !f12_is_on)
        keys_set_on(0);
    else if (mouse_key >= 0)
        keys_release(mouse_key);
    mouse_key = VIEW_KEY_NONE;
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

/* Takes the emulator's own options out of argv, so that the Sail main
   (getopt) sees only its options:
     --ce155           plug in a CE-155 8 KB RAM module
     --xram            extended RAM (development option, not a real module):
                       ME0 0000H-3FFFH, 4800H-6FFFH and 8000H-BFFFH
     --load ADDR,FILE  write FILE at ADDR (ME0) after mem_init; repeatable
     --turbo           run as fast as the host can, not at 1.3 MHz
   Returns the new argc, or -1 on a bad option. */
static int take_host_options(int argc, char *argv[])
{
    int out = 1;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--ce155") == 0) {
            lh5801_set_ce155(1);
        } else if (strcmp(argv[i], "--xram") == 0) {
            lh5801_set_xram(1);
        } else if (strcmp(argv[i], "--turbo") == 0) {
            host_turbo = 1;
        } else if (strcmp(argv[i], "--load") == 0) {
            char *cp;
            uint64_t addr;
            if (i + 1 >= argc) {
                fprintf(stderr, "--load needs ADDR,FILE\n");
                return -1;
            }
            i++;
            addr = strtoull(argv[i], &cp, 0);
            if (cp == argv[i] || cp[0] != ',' || cp[1] == '\0' || addr > 0xFFFF) {
                fprintf(stderr, "Could not parse --load %s (ADDR,FILE)\n", argv[i]);
                return -1;
            }
            if (host_nloads == HOST_MAX_LOADS) {
                fprintf(stderr, "At most %d --load options\n", HOST_MAX_LOADS);
                return -1;
            }
            host_loads[host_nloads].addr = addr;
            host_loads[host_nloads].file = cp + 1;
            host_nloads++;
        } else {
            argv[out++] = argv[i];
        }
    }
    argv[out] = NULL;
    return out;
}

AppState state;
int main(int argc, char *argv[])
{
    argc = take_host_options(argc, argv);
    if (argc < 0)
        return 1;
    lh5801_bind_pc1500();
#ifdef LOG_LEVEL_ALL
    state.json_file = NULL;
#endif
    keys_reset();
    for (int i = 0; i < SDL_SCANCODE_COUNT; i++) held_by_scancode[i] = -1;
    for(int i = 0; i < 160; i++) {state.display_buffer[i] = 0;}

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("PC-1500", (int)(VIEW_W * VIEW_SCALE),
                                          (int)(VIEW_H * VIEW_SCALE),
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

    SDL_SetRenderLogicalPresentation(renderer, VIEW_W, VIEW_H,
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
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    if (event.button.button == SDL_BUTTON_LEFT) {
                        SDL_ConvertEventToRenderCoordinates(renderer, &event);
                        handle_mouse_down(event.button.x, event.button.y);
                    }
                    break;
                case SDL_EVENT_MOUSE_BUTTON_UP:
                    if (event.button.button == SDL_BUTTON_LEFT)
                        handle_mouse_up();
                    break;
                default:
                    break;
            }
        }

        view_draw(renderer, state.display_buffer);
        SDL_RenderPresent(renderer);

        SDL_Delay(1);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
