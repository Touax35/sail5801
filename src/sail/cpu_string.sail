/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

function sprintf_hex16(d) = {
    return sprintf_hex_c16("%04X", d);
}

function sprintf_hex9(d) = {
    return sprintf_hex_c9("%03X", d);
}

function sprintf_hex4(d) = {
    return sprintf_hex_c4("%01X", d);
}

function sprintf_hex8(d) = {
    return sprintf_hex_c8("%02X", d);
}

function printf_hex16(d) = {
    printf_hex_c16("\"%04X\"", d);
}

function printf_hex9(d) = {
    printf_hex_c9("\"%03X\"", d);
}

function printf_hex8(d) = {
    printf_hex_c8("\"%02X\"", d);
}
