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
#include "ce158.h"
#include "ce150.h"
#include "ce150_view.h"
#include "tram.h"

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

/* Option --type TEXT: the text is typed on the PC-1500 keyboard as the
   ROM scans it (the same taps as host text input). \n is ENTER, \o holds
   ON for a while, \w waits, \d is DEL (SHIFT then LEFT), \i is INS
   (SHIFT then RIGHT), \l is LEFT, \r is RIGHT, \c is CL, \m is SML,
   \p is MODE (RUN or PRO),
   \1 to \6 are F1 to F6, \s makes the --serial-in bytes available (if the
   text has \s, they are held until then, as a host that sends later). */
static const char *type_text;
static size_t type_pos;
static int type_pending[2], type_n, type_i;

/* ON key held by \o: the number of calls left. */
static long type_on_left;

/* Called by the emulator thread once per instruction. */
void host_type_pump(void)
{
    if (type_on_left > 0) {
        if (--type_on_left == 0)
            keys_set_on(0);
        return;
    }
    if (type_on_left < 0) {
        type_on_left++;
        return;
    }
    if (type_n == 0) {
        if (!type_text || !type_text[type_pos])
            return;
        unsigned char c = (unsigned char)type_text[type_pos++];
        if (c == '\\' && type_text[type_pos]) {
            unsigned char e = (unsigned char)type_text[type_pos++];
            if (e == 'n') {
                c = '\n';
            } else if (e == 'o') {                  /* ON/BREAK key */
                keys_set_on(1);
                type_on_left = 30000;
                return;
            } else if (e == 's') {                  /* send the --serial-in bytes */
                ce158_release_in();
                return;
            } else if (e == 'w') {                  /* wait */
                type_on_left = -1000000;
                return;
            } else if (e >= '1' && e <= '6') {      /* F1 to F6 */
                static const int fkey[6] = { PC1500_F1, PC1500_F2, PC1500_F3,
                                             PC1500_F4, PC1500_F5, PC1500_F6 };
                type_pending[0] = fkey[e - '1'];
                type_n = 1;
                type_i = 0;
                goto queue;
            } else if (e == 'd' || e == 'i') {      /* DEL, INS: SHIFT, arrow */
                type_pending[0] = PC1500_SHIFT;
                type_pending[1] = e == 'd' ? PC1500_LEFT : PC1500_RIGHT;
                type_n = 2;
                type_i = 0;
                goto queue;
            } else if (e == 'l' || e == 'r' || e == 'c' || e == 'm' || e == 'p') {
                /* LEFT, RIGHT, CL, SML, MODE */
                type_pending[0] = e == 'l' ? PC1500_LEFT
                                : e == 'r' ? PC1500_RIGHT
                                : e == 'c' ? PC1500_CL
                                : e == 'm' ? PC1500_SML : PC1500_MODE;
                type_n = 1;
                type_i = 0;
                goto queue;
            }
        }
        type_n = char_to_tap_actions(c, type_pending);
        type_i = 0;
        if (type_n == 0)
            return;
    }
queue:
    if (keys_tap(type_pending + type_i, type_n - type_i)) {
        type_n = 0;
    }
}

typedef struct {
    int argc;
    char **argv;
    AppState *state;
} ThreadContext;

static int headless;
static struct ce158_options ce158_opt;
static int ce158_on;
static struct ce150_options ce150_opt;
static int ce150_on;
static struct tram_options tram_opt;
static int tram_on;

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
     --ce158           plug in a CE-158 (RS-232C and printer interface)
     --ce158-rom-low FILE   the 8 KB low bank of the CE-158 ROM (PU = 0)
     --ce158-rom-high FILE  the 8 KB high bank of the CE-158 ROM (PU = 1)
                       (defaults: the two dumps in lhconf/rom/ce158)
     --ce158-rom FILE  instead of the two banks, one 16 KB image: low bank, then high bank
     --serial-pty LINK serial line on a pseudo-terminal, LINK is a symbolic
                       link to it (default with --ce158: no link)
     --serial-in FILE  bytes that the CE-158 receives first
     --serial-out FILE bytes that the CE-158 sends ("-" is stdout)
     --serial-baud N   receive speed of the serial line (default 1200)
     --serial-out-stop N  exit when the CE-158 has sent N bytes
     --ce150           plug in a CE-150 (color graphic printer), not with --xram
     --ce150-rom FILE  the 8 KB CE-150 ROM (default: lhconf/rom/ce150/CE-150.ROM)
     --tram            plug in the TRAMsoft Parallel/Floppy Interface (ROM 8000H-9FFFH, LH5811 at ME1 9000H), not with --xram
     --tram-rom FILE   its 8 KB ROM (default: ../tram5801/build/tram.rom)
     --tram-print FILE a CENTRONICS printer on port B writes the bytes it receives to FILE ("-" is stdout)
     --tram-busy N     the printer is busy N CPU cycles after each byte (default 2600)
     --tram-ack        the printer gives ACKNOWLEDGE (rising edge on CB1) and not BUSY (falling edge)
     --tram-d64 N FILE a VC 1541 with this D64 image as device N (8 or 9) on port A. The file is changed
     --tram-pins FILE  script of levels that the outside drives: lines "CYCLE NAME LEVEL", NAME is PA0-PA7, PB0-PB7, CA1, CA2, CB1, CB2
     --tram-trace FILE one line for each bus cycle of the module ("-" is stderr)
     --ce150-feed FROM,TO  hold the paper feed key of the CE-150 from cycle FROM to cycle TO
     --ce150-hold CHAR  with --ce150-feed: hold the PC-1500 key CHAR around the feed key (CHAR 0 and the feed key give the pen exchange mode)
     --ce150-print-off the PRINT switch of the CE-150 starts on the dot side (no automatic printout)
     --ce150-remote-off the REMOTE switch of the CE-150 starts OFF
     --printer-svg FILE  write the paper of the CE-150 as SVG at exit
     --printer-out FILE  write the plotter packets of the CE-150 (CE150_link.md)
     --tape-in FILE    the CE-150 cassette that CLOAD reads: a tape file (.cmt) or a sound file (.wav)
     --tape-out FILE   the CE-150 cassette that CSAVE writes: a .cmt tape file, or a .wav sound file
     --tape-rate N     sample rate of a .wav tape output (default 11025)
     --type TEXT       type TEXT on the keyboard (\n ENTER, \o ON, \d DEL, \1-\6 F1-F6, \w wait,
                       \s start the --serial-in bytes)
     --headless        no window: run until --max-cycles or SIGINT
     --screen          with --max-cycles: print the display as text at the end
     --dump ADDR,LEN   with --max-cycles: print LEN bytes of ME0 at the end
     --max-cycles N    stop after N cycles (checked every 10 ms of emulated time)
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
        } else if (strcmp(argv[i], "--dump") == 0 && i + 1 < argc) {
            char *cp;
            i++;
            if (host_ndumps == HOST_MAX_DUMPS) {
                fprintf(stderr, "At most %d --dump options\n", HOST_MAX_DUMPS);
                return -1;
            }
            host_dumps[host_ndumps].addr = strtoull(argv[i], &cp, 0);
            if (*cp != ',') {
                fprintf(stderr, "Could not parse --dump %s (ADDR,LEN)\n", argv[i]);
                return -1;
            }
            host_dumps[host_ndumps].len = strtoull(cp + 1, NULL, 0);
            host_ndumps++;
        } else if (strcmp(argv[i], "--screen") == 0) {
            host_screen = 1;
        } else if (strcmp(argv[i], "--headless") == 0) {
            headless = 1;
        } else if (strcmp(argv[i], "--ce158") == 0) {
            ce158_on = 1;
        } else if (strcmp(argv[i], "--ce158-rom") == 0 && i + 1 < argc) {
            ce158_opt.rom = argv[++i];
        } else if (strcmp(argv[i], "--ce158-rom-low") == 0 && i + 1 < argc) {
            ce158_opt.rom_low = argv[++i];
        } else if (strcmp(argv[i], "--ce158-rom-high") == 0 && i + 1 < argc) {
            ce158_opt.rom_high = argv[++i];
        } else if (strcmp(argv[i], "--tram") == 0) {
            tram_on = 1;
        } else if (strcmp(argv[i], "--tram-rom") == 0 && i + 1 < argc) {
            tram_opt.rom = argv[++i];
        } else if (strcmp(argv[i], "--tram-print") == 0 && i + 1 < argc) {
            tram_opt.print_file = argv[++i];
        } else if (strcmp(argv[i], "--tram-busy") == 0 && i + 1 < argc) {
            tram_opt.busy = strtoul(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--tram-d64") == 0 && i + 2 < argc) {
            int dev = atoi(argv[++i]);
            if (dev != 8 && dev != 9) {
                fprintf(stderr, "--tram-d64 needs the device number 8 or 9 and a file\n");
                return 1;
            }
            tram_opt.d64[dev - 8] = argv[++i];
        } else if (strcmp(argv[i], "--tram-ack") == 0) {
            tram_opt.ack = 1;
        } else if (strcmp(argv[i], "--tram-pins") == 0 && i + 1 < argc) {
            tram_opt.pins_file = argv[++i];
        } else if (strcmp(argv[i], "--tram-trace") == 0 && i + 1 < argc) {
            tram_opt.trace = argv[++i];
        } else if (strcmp(argv[i], "--ce150") == 0) {
            ce150_on = 1;
        } else if (strcmp(argv[i], "--ce150-rom") == 0 && i + 1 < argc) {
            ce150_opt.rom = argv[++i];
        } else if (strcmp(argv[i], "--ce150-feed") == 0 && i + 1 < argc) {
            char *end;
            ce150_opt.feed_from = strtoull(argv[++i], &end, 0);
            if (*end == ',')
                ce150_opt.feed_to = strtoull(end + 1, NULL, 0);
        } else if (strcmp(argv[i], "--ce150-hold") == 0 && i + 1 < argc) {
            int codes[2];
            if (char_to_tap_actions((unsigned char)argv[++i][0], codes) == 1) {
                ce150_opt.hold_key = codes[0];
                ce150_opt.hold_set = 1;
            }
        } else if (strcmp(argv[i], "--ce150-print-off") == 0) {
            ce150_opt.print_off = 1;
        } else if (strcmp(argv[i], "--ce150-remote-off") == 0) {
            ce150_opt.remote_off = 1;
        } else if (strcmp(argv[i], "--tape-in") == 0 && i + 1 < argc) {
            ce150_opt.tape_in = argv[++i];
        } else if (strcmp(argv[i], "--tape-rate") == 0 && i + 1 < argc) {
            ce150_opt.tape_rate = strtol(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--tape-out") == 0 && i + 1 < argc) {
            ce150_opt.tape_out = argv[++i];
        } else if (strcmp(argv[i], "--printer-svg") == 0 && i + 1 < argc) {
            ce150_opt.svg_file = argv[++i];
        } else if (strcmp(argv[i], "--printer-out") == 0 && i + 1 < argc) {
            ce150_opt.out_file = argv[++i];
        } else if (strcmp(argv[i], "--serial-pty") == 0 && i + 1 < argc) {
            ce158_opt.use_pty = 1;
            ce158_opt.pty_link = argv[++i];
        } else if (strcmp(argv[i], "--serial-in") == 0 && i + 1 < argc) {
            ce158_opt.in_file = argv[++i];
        } else if (strcmp(argv[i], "--serial-out") == 0 && i + 1 < argc) {
            ce158_opt.out_file = argv[++i];
        } else if (strcmp(argv[i], "--serial-baud") == 0 && i + 1 < argc) {
            ce158_opt.baud = strtol(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--serial-out-stop") == 0 && i + 1 < argc) {
            ce158_opt.stop_after = strtoul(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--type") == 0 && i + 1 < argc) {
            type_text = argv[++i];
        } else if (strcmp(argv[i], "--max-cycles") == 0 && i + 1 < argc) {
            host_max_cycles = strtoull(argv[++i], NULL, 0);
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
    if (ce158_on) {
        if (!ce158_opt.use_pty && !ce158_opt.in_file && !ce158_opt.out_file)
            ce158_opt.use_pty = 1;
        if (ce158_open(&ce158_opt) < 0)
            return 1;
        if (type_text && strstr(type_text, "\\s"))
            ce158_hold_in();
        lh5801_set_ce158(1);
    } else if (ce158_opt.use_pty || ce158_opt.in_file || ce158_opt.out_file) {
        fprintf(stderr, "The --serial options need --ce158\n");
        return 1;
    }
    if (ce150_on) {
        if (lh5801_xram(0)) {
            fprintf(stderr, "--ce150 and --xram both use 8000H-BFFFH\n");
            return 1;
        }
        if (ce150_open(&ce150_opt) < 0)
            return 1;
        lh5801_set_ce150(1);
    } else if (ce150_opt.rom || ce150_opt.tape_in || ce150_opt.tape_out || ce150_opt.tape_rate || ce150_opt.svg_file || ce150_opt.out_file) {
        fprintf(stderr, "The --ce150-rom and --printer options need --ce150\n");
        return 1;
    }
    if (tram_on) {
        if (lh5801_xram(0)) {
            fprintf(stderr, "--tram and --xram both use 8000H-9FFFH\n");
            return 1;
        }
        if (tram_open(&tram_opt) < 0)
            return 1;
        lh5801_set_tram(1);
    } else if (tram_opt.rom || tram_opt.print_file || tram_opt.busy || tram_opt.ack || tram_opt.pins_file || tram_opt.trace || tram_opt.d64[0] || tram_opt.d64[1]) {
        fprintf(stderr, "The --tram-* options need --tram\n");
        return 1;
    }
    keys_reset();
    for (int i = 0; i < SDL_SCANCODE_COUNT; i++) held_by_scancode[i] = -1;
    for(int i = 0; i < 160; i++) {state.display_buffer[i] = 0;}

    if (headless) {
        int rc = model_main(argc, argv);
        ce158_close();
        ce150_close();
        tram_close();
        return rc;
    }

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
    if (ce150_on)
        ce150_view_open();
    SDL_WindowID main_id = SDL_GetWindowID(window);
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
                case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                    if (event.window.windowID == main_id)
                        running = false;
                    else if (event.window.windowID == ce150_view_id())
                        ce150_view_close();
                    break;
                case SDL_EVENT_TEXT_INPUT:
                    handle_text_input(event.text.text);
                    break;
                case SDL_EVENT_KEY_DOWN:
                    if (event.key.windowID == main_id)
                        handle_key_down_input(&event.key);
                    else if (event.key.windowID == ce150_view_id())
                        ce150_view_key(&event.key);
                    break;
                case SDL_EVENT_KEY_UP:
                    if (event.key.windowID == main_id)
                        handle_key_up_input(&event.key);
                    break;
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    if (event.button.windowID == ce150_view_id()) {
                        ce150_view_mouse(&event, true);
                    } else if (event.button.button == SDL_BUTTON_LEFT) {
                        SDL_ConvertEventToRenderCoordinates(renderer, &event);
                        handle_mouse_down(event.button.x, event.button.y);
                    }
                    break;
                case SDL_EVENT_MOUSE_BUTTON_UP:
                    if (event.button.windowID == ce150_view_id())
                        ce150_view_mouse(&event, false);
                    else if (event.button.button == SDL_BUTTON_LEFT)
                        handle_mouse_up();
                    break;
                default:
                    break;
            }
        }

        view_draw(renderer, state.display_buffer);
        SDL_RenderPresent(renderer);
        ce150_view_draw();

        SDL_Delay(1);
    }

    ce150_view_close();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    ce158_close();
    ce150_close();
    tram_close();
}
