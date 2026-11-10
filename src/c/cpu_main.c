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
| writes: key_matrix  |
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

int model_main(int argc, char *argv[]);

int key_key_matrix(SDL_KeyboardEvent* event) {
    SDL_Keymod mod = event->mod;    // SDL3: mod is directly in SDL_KeyboardEvent
    SDL_Keycode sym = event->key;   // SDL3 renamed sym → key
    int matrix = 0;
    const char* name = SDL_GetKeyName(sym);

    switch(sym) {
        case SDLK_F1: matrix = PC1500_F1; break;
        case SDLK_F2: matrix = PC1500_F2; break;
        case SDLK_F3: matrix = PC1500_F3; break;
        case SDLK_F4: matrix = PC1500_F4; break;
        case SDLK_F5: matrix = PC1500_F5; break;
        case SDLK_F6: matrix = PC1500_F6; break;
        case SDLK_UP: matrix = PC1500_UP; break;
        case SDLK_DOWN: matrix = PC1500_DOWN; break;
        case SDLK_LEFT: matrix = PC1500_LEFT; break;
        case SDLK_RIGHT: matrix = PC1500_RIGHT; break;
        case SDLK_RETURN: matrix = PC1500_ENTER; break;

        // should be remapped but where: here my proposal
        case SDLK_CAPSLOCK: matrix = PC1500_SML; break; // SML CAPSLOCK
        case SDLK_BACKSPACE: matrix = PC1500_CL; break; // CL BACKSPACE
        case SDLK_TAB: matrix = PC1500_MODE; break; // MODE TAB
        case SDLK_ESCAPE: matrix = PC1500_OFF; break; // OFF ESCAPE
        case SDLK_LCTRL: matrix = PC1500_DEF; break; // DEF Left_Control
        case SDLK_LGUI: matrix = PC1500_RCL; break; // RCL Left_Command/Windows
        case SDLK_LALT: matrix = PC1500_SHIFT; break; // SHIFT Left_Alt/Option
        case SDLK_CARET: matrix = PC1500_UPDOWN; break; // UPDOWN ^
        /*
        remind available:
        case SDLK_RCTRL // Right Ctrl
        case SDLK_RALT  // Right Alt / AltGr / Option
        case SDLK_RGUI  // Right Command / Windows
        */
        default: matrix = -1; break;
    }
    return matrix;
}

int char_key_matrix(const char c) {
    int matrix = 0;
    switch(c) {
        case '0': matrix = PC1500_0; break;
        case '1': matrix = PC1500_1; break;
        case '2': matrix = PC1500_2; break;
        case '3': matrix = PC1500_3; break;
        case '4': matrix = PC1500_4; break;
        case '5': matrix = PC1500_5; break;
        case '6': matrix = PC1500_6; break;
        case '7': matrix = PC1500_7; break;
        case '8': matrix = PC1500_8; break;
        case '9': matrix = PC1500_9; break;
        case 'A': case 'a': matrix = PC1500_A; break;
        case 'B': case 'b': matrix = PC1500_B; break;
        case 'C': case 'c': matrix = PC1500_C; break;
        case 'D': case 'd': matrix = PC1500_D; break;
        case 'E': case 'e': matrix = PC1500_E; break;
        case 'F': case 'f': matrix = PC1500_F; break;
        case 'G': case 'g': matrix = PC1500_G; break;
        case 'H': case 'h': matrix = PC1500_H; break;
        case 'I': case 'i': matrix = PC1500_I; break;
        case 'J': case 'j': matrix = PC1500_J; break;
        case 'K': case 'k': matrix = PC1500_K; break;
        case 'L': case 'l': matrix = PC1500_L; break;
        case 'M': case 'm': matrix = PC1500_M; break;
        case 'N': case 'n': matrix = PC1500_N; break;
        case 'P': case 'p': matrix = PC1500_P; break;
        case 'O': case 'o': matrix = PC1500_O; break;
        case 'Q': case 'q': matrix = PC1500_Q; break;
        case 'R': case 'r': matrix = PC1500_R; break;
        case 'S': case 's': matrix = PC1500_S; break;
        case 'T': case 't': matrix = PC1500_T; break;
        case 'U': case 'u': matrix = PC1500_U; break;
        case 'V': case 'v': matrix = PC1500_V; break;
        case 'W': case 'w': matrix = PC1500_W; break;
        case 'X': case 'x': matrix = PC1500_X; break;
        case 'Y': case 'y': matrix = PC1500_Y; break;
        case 'Z': case 'z': matrix = PC1500_Z; break;
        case '(': matrix = PC1500_LEFTPAREN; break;
        case ')': matrix = PC1500_RIGHTPAREN; break;
        case '*': matrix = PC1500_ASTERISK; break;
        case '=': matrix = PC1500_EQUALS; break;
        case '-': matrix = PC1500_MINUS; break;
        case '+': matrix = PC1500_PLUS; break;
        case '/': matrix = PC1500_SLASH; break;
        case '.': matrix = PC1500_PERIOD; break;
        case ' ': matrix = PC1500_SPACE; break;
        default: matrix = -1; break;
    }
    return matrix;
}

// Function to render a red square at a given position
void renderRedSquare(SDL_Renderer* renderer, int posx, int posy) {
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, SDL_ALPHA_OPAQUE);

    SDL_FRect square = { .x = posx, .y = posy, .w = 2, .h = 2 };

    SDL_RenderFillRect(renderer, &square);
}

void handle_key_down_input(AppState *state, SDL_KeyboardEvent *keyEvent)
{
    int m = key_key_matrix(keyEvent);
    if (m != -1) {
        state->key_matrix = m;
    }
}

void handle_text_input(AppState *state, char t) {
    int m = char_key_matrix(t);
    if (m != -1) {
        state->key_matrix = m;
    }
}

void render_dot_matrix(SDL_Renderer *renderer, const AppState *state)
{
    for(int j = 1; j < 79; j++) {
        for(int k = 0; k < 8; k++) {

            int idx_base = (j < 40)
                ? (2*j - 2)
                : (2*(j-40) + 80);

            int bit = (state->display_buffer[idx_base] >> k) & 1;
            int bitH = (state->display_buffer[idx_base+1] >> k) & 1;

            int xL = 50 + j*3;
            int xR = 50 + (j+78)*3;

            int y = 50 + (k % 4) * 3;

            if (k < 4) {
                if (bit)  renderRedSquare(renderer, xL, y);
                if (bitH) renderRedSquare(renderer, xL, y + 12);
            } else {
                if (bit)  renderRedSquare(renderer, xR, y);
                if (bitH) renderRedSquare(renderer, xR, y + 12);
            }
        }
    }
}

void render_symbol(SDL_Renderer *renderer, const AppState *state)
{
    // 0X764E
    int symbol_DEF = state->display_buffer[0x4E] & 0x80;
    int symbol_I = state->display_buffer[0x4E] & 0x40;
    int symbol_II = state->display_buffer[0x4E] & 0x20;
    int symbol_III = state->display_buffer[0x4E] & 0x10;
    int symbol_SMALL = state->display_buffer[0x4E] & 0x08;
    int symbol_SML = state->display_buffer[0x4E] & 0x04;
    int symbol_SHIFT = state->display_buffer[0x4E] & 0x02;
    int symbol_BUSY = state->display_buffer[0x4E] & 0x01;
    // 0X764F
    int symbol_RUN = state->display_buffer[0x4F] & 0x40;
    int symbol_PRO = state->display_buffer[0x4F] & 0x20;
    int symbol_RESERVE = state->display_buffer[0x4F] & 0x10;
    int symbol_RAD = state->display_buffer[0x4F] & 0x04;
    int symbol_G = state->display_buffer[0x4F] & 0x02;
    int symbol_DE = state->display_buffer[0x4F] & 0x01;

    char symbols[14*8] = "";
    if (1             ) { strcat(symbols, "BUSY "   ); } else { strcat(symbols, "     "   ); }
    if (symbol_SHIFT  ) { strcat(symbols, "SHIFT "  ); } else { strcat(symbols, "      "  ); }
    if (symbol_SMALL  ) { strcat(symbols, "SMALL "  ); } else { strcat(symbols, "      "  ); }
    if (symbol_DE     ) { strcat(symbols, "DE"      ); } else { strcat(symbols, "  "      ); }
    if (symbol_G      ) { strcat(symbols, "G"       ); } else { strcat(symbols, " "       ); }
    if (symbol_RAD    ) { strcat(symbols, "RAD "    ); } else { strcat(symbols, "    "    ); }
    if (symbol_RUN    ) { strcat(symbols, "RUN "    ); } else { strcat(symbols, "    "    ); }
    if (symbol_PRO    ) { strcat(symbols, "PRO "    ); } else { strcat(symbols, "    "    ); }
    if (symbol_RESERVE) { strcat(symbols, "RESERVE "); } else { strcat(symbols, "        "); }
    if (symbol_DEF    ) { strcat(symbols, "DEF "    ); } else { strcat(symbols, "    "    ); }
    if (symbol_I      ) { strcat(symbols, "I"       ); } else { strcat(symbols, " "       ); }
    if (symbol_II     ) { strcat(symbols, "II"      ); } else { strcat(symbols, "  "      ); }
    if (symbol_III    ) { strcat(symbols, "III"     ); } else { strcat(symbols, "   "     ); }

    SDL_SetRenderDrawColor(renderer, 255, 0, 0, SDL_ALPHA_OPAQUE); // RED
    SDL_RenderDebugText(renderer, 55, 30, symbols);  // x, y, UTF-8 string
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
    state.key_matrix = 0x100;
    for(int i = 0; i < 160; i++) {state.display_buffer[i] = 0;}

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("SDL3 App", 640, 480, 0);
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
                    handle_text_input(&state, event.text.text[0]);
                    break;
                case SDL_EVENT_KEY_DOWN:
                    handle_key_down_input(&state, &event.key);
                    break;
                default:
                    state.key_matrix = 0x100;
                    break;
            }
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
        SDL_RenderClear(renderer);

        render_dot_matrix(renderer, &state);
        render_symbol(renderer, &state);
        SDL_RenderPresent(renderer);

        SDL_Delay(1);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
