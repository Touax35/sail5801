/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

2026-04-17: lionel@tchernatins.ky

Prerequisites:
sail
    opam install sail
gmp
    brew install gmp
sdl3
    brew install sdl3

Usage:
    * emulator
    make clean ; make # simulator/emulator (a little slower than the real one)

    * ISA (also see ISA/README.md)
    ( make clean ; make list ) | grep '^...,' | sort > lh5801.csv

Key mapping:
    SDLK_F1          PC1500_F1
    SDLK_F2          PC1500_F2
    SDLK_F3          PC1500_F3
    SDLK_F4          PC1500_F4
    SDLK_F5          PC1500_F5
    SDLK_F6          PC1500_F6
    SDLK_UP          PC1500_UP
    SDLK_DOWN        PC1500_DOWN
    SDLK_LEFT        PC1500_LEFT
    SDLK_RIGHT       PC1500_RIGHT
    SDLK_RETURN      PC1500_ENTER
    SDLK_CAPSLOCK    PC1500_SML         // SML CAPSLOCK
    SDLK_BACKSPACE   PC1500_CL          // CL BACKSPACE
    SDLK_TAB         PC1500_MODE        // MODE TAB
    SDLK_ESCAPE      PC1500_OFF         // OFF ESCAPE
    SDLK_LCTRL       PC1500_DEF         // DEF Left_Control
    SDLK_LGUI        PC1500_RCL         // RCL Left_Command/Windows
    SDLK_LALT        PC1500_SHIFT       // SHIFT Left_Alt/Option
    SDLK_CARET       PC1500_UPDOWN      // UPDOWN ^

Reference:
    https://github.com/matsumo/PockEmul.git
