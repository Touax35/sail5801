/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

#ifdef LOG_LEVEL_ALL
#include <stdio.h>
#include "cJSON.h"
#endif

typedef struct {
    uint64_t display_buffer[160];
#ifdef LOG_LEVEL_ALL
    /* The PockEmul trace (pockemul.json) of make LOG_LEVEL_ALL=1. */
    FILE *json_file;
    cJSON *json;
    char line[1024];
#endif
} AppState;

// IN0
#define PC1500_2 0x00
#define PC1500_PERIOD 0x10
#define PC1500_1 0x20
#define PC1500_RIGHTPAREN 0x30
#define PC1500_PLUS 0x40
#define PC1500_EQUALS 0x50
#define PC1500_RIGHT 0x60
#define PC1500_3 0x70

// IN1
#define PC1500_5 0x01
#define PC1500_MINUS 0x11
#define PC1500_4 0x21
#define PC1500_L 0x31
#define PC1500_ASTERISK 0x41
#define PC1500_LEFT 0x51
#define PC1500_MODE 0x61
#define PC1500_6 0x71

// IN2
#define PC1500_8 0x02
#define PC1500_OFF 0x12
#define PC1500_7 0x22
#define PC1500_O 0x32
#define PC1500_SLASH 0x42
#define PC1500_P 0x52
#define PC1500_CL 0x62
#define PC1500_9 0x72

// IN3
#define PC1500_H 0x03
#define PC1500_S 0x13
#define PC1500_J 0x23
#define PC1500_K 0x33
#define PC1500_D 0x43
#define PC1500_F 0x53
#define PC1500_A 0x63
#define PC1500_G 0x73

// IN4
#define PC1500_SHIFT 0x04
#define PC1500_F1 0x14
#define PC1500_F5 0x24
#define PC1500_F6 0x34
#define PC1500_F2 0x44
#define PC1500_F3 0x54
#define PC1500_DEF 0x64
#define PC1500_F4 0x74

// IN5
#define PC1500_Y 0x05
#define PC1500_W 0x15
#define PC1500_U 0x25
#define PC1500_I 0x35
#define PC1500_E 0x45
#define PC1500_R 0x55
#define PC1500_Q 0x65
#define PC1500_T 0x75

// IN6
#define PC1500_N 0x06
#define PC1500_X 0x16
#define PC1500_M 0x26
#define PC1500_LEFTPAREN 0x36
#define PC1500_C 0x46
#define PC1500_V 0x56
#define PC1500_Z 0x66
#define PC1500_B 0x76

// IN7
#define PC1500_UP 0x07
#define PC1500_UPDOWN 0x17
#define PC1500_0 0x27
#define PC1500_ENTER 0x37
#define PC1500_RCL 0x47
#define PC1500_SPACE 0x57
#define PC1500_SML 0x67
#define PC1500_DOWN 0x77
