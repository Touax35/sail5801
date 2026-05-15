/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

struct access_type = {
    instruction : string,
    mem_read : string,
    mem_write : string,
    input : string,
}
register mem_access : access_type

function start_log_bus_access() = {
    mem_access.instruction = "";
    mem_access.mem_read = "";
    mem_access.mem_write = "";
    mem_access.input = "";
}

function log_bus_access(me, access, data) = {
    var s : string = "";
    match access {
        INSTRUCTION => s = mem_access.instruction,
        READ => s = mem_access.mem_read,
        WRITE => s = mem_access.mem_write,
        INPUT => s = mem_access.input,
    };
    if s == "" then {
        s = ""; // do nothing
    } else {
        s = concat_str(s, ", ");
    };
    s = concat_str(s, "\"");
    s = concat_str(s, hex_strf(data)); 
    s = concat_str(s, "\"");
    match access {
        INSTRUCTION => mem_access.instruction = s,
        READ => mem_access.mem_read = s,
        WRITE => mem_access.mem_write = s,
        INPUT => mem_access.input = s,
    };
}

function end_log_bus_access() = {
    mem_access.instruction = concat_str("[", mem_access.instruction); mem_access.instruction = concat_str(mem_access.instruction, "]");
    mem_access.mem_read = concat_str("[", mem_access.mem_read); mem_access.mem_read = concat_str(mem_access.mem_read, "]");
    mem_access.mem_write = concat_str("[", mem_access.mem_write); mem_access.mem_write = concat_str(mem_access.mem_write, "]");
    mem_access.input = concat_str("[", mem_access.input); mem_access.input = concat_str(mem_access.input, "]");
}

function json_element(name, element, count) = {
    var s : string = "";
    s = concat_str("\"", name); s = concat_str(s, "\": [");
    match count {
        1 => {
            s = concat_str(s, "\"");
            s = concat_str(s, hex_strf(element[0]));
            s = concat_str(s, "\"]");
        },
        2 => {
            s = concat_str(s, "\"");
            s = concat_str(s, hex_strf(element[0])); s = concat_str(s, "\", \"");
            s = concat_str(s, hex_strf(element[1]));
            s = concat_str(s, "\"]");
        },
        3 => {
            s = concat_str(s, "\"");
            s = concat_str(s, hex_strf(element[0])); s = concat_str(s, "\", \"");
            s = concat_str(s, hex_strf(element[1])); s = concat_str(s, "\", \"");
            s = concat_str(s, hex_strf(element[2]));
            s = concat_str(s, "\"]");
        },
        4 => {
            s = concat_str(s, "\"");
            s = concat_str(s, hex_strf(element[0])); s = concat_str(s, "\", \"");
            s = concat_str(s, hex_strf(element[1])); s = concat_str(s, "\", \"");
            s = concat_str(s, hex_strf(element[2])); s = concat_str(s, "\", \"");
            s = concat_str(s, hex_strf(element[3]));
            s = concat_str(s, "\"]");
        },
        5 => {
            s = concat_str(s, "\"");
            s = concat_str(s, hex_strf(element[0])); s = concat_str(s, "\", \"");
            s = concat_str(s, hex_strf(element[1])); s = concat_str(s, "\", \"");
            s = concat_str(s, hex_strf(element[2])); s = concat_str(s, "\", \"");
            s = concat_str(s, hex_strf(element[3])); s = concat_str(s, "\", \"");
            s = concat_str(s, hex_strf(element[4]));
            s = concat_str(s, "\"]");
        },
        _ => {
            s = concat_str(s, "]");
        }
    };
    s
}

function json_cpu_register16(name, reg16) = {
    var s : string = "";
    s = concat_str("\"", name); s = concat_str(s, "\":");
    s = concat_str(s, "\"");
    s = concat_str(s, hex_strf(reg16));
    s = concat_str(s, "\"");
    s;
}

function json_cpu_register9(name, reg9) = {
    var s : string = "";
    s = concat_str("\"", name); s = concat_str(s, "\":");
    s = concat_str(s, "\"");
    s = concat_str(s, hex_strf(reg9));
    s = concat_str(s, "\"");
    s;
}

function json_cpu_register8(name, reg8) = {
    var s : string = "";
    s = concat_str("\"", name); s = concat_str(s, "\":");
    s = concat_str(s, "\"");
    s = concat_str(s, hex_strf(reg8));
    s = concat_str(s, "\"");
    s;
}

function json_cpu_register4(name, reg4) = {
    var s : string = "";
    s = concat_str("\"", name); s = concat_str(s, "\":");
    s = concat_str(s, "\"");
    s = concat_str(s, hex_strf(reg4));
    s = concat_str(s, "\"");
    s;
}

function json_log_access_elements() = {
    var s : string = "";
    s = concat_str(s, "\"inst\":"); s = concat_str(s, mem_access.instruction);
    s = concat_str(s, ", ");
    s = concat_str(s, "\"mem_read\":"); s = concat_str(s, mem_access.mem_read);
    s = concat_str(s, ", ");
    s = concat_str(s, "\"mem_write\":"); s = concat_str(s, mem_access.mem_write);
    s = concat_str(s, ", ");
    s = concat_str(s, "\"input\":"); s = concat_str(s, mem_access.input);
    s;
}

function json_cpu_registers(c) = {
    var s : string = "";
    s = concat_str(s, json_cpu_register("P", c.PC)); s = concat_str(s, ", ");
    s = concat_str(s, json_cpu_register("S", c.S )); s = concat_str(s, ", ");
    s = concat_str(s, json_cpu_register("A", c.A )); s = concat_str(s, ", ");
    s = concat_str(s, json_cpu_register("X", c.X )); s = concat_str(s, ", ");
    s = concat_str(s, json_cpu_register("Y", c.Y )); s = concat_str(s, ", ");
    s = concat_str(s, json_cpu_register("U", c.U )); s = concat_str(s, ", ");
    s = concat_str(s, json_cpu_register("V", c.V )); s = concat_str(s, ", ");
    s = concat_str(s, json_cpu_register("T", flags_to_bits(c.T))); s = concat_str(s, ", ");
    s = concat_str(s, json_cpu_register("TM", c.TM)); s = concat_str(s, ", ");
    s = concat_str(s, json_cpu_register("IN", c.IN)); s = concat_str(s, ", ");
    var t : string = "\"F\":\"000";
    if c.T[H] == 0b0 then {t = concat_str(t, ".")} else {t = concat_str(t, "H")};
    if c.T[V] == 0b0 then {t = concat_str(t, ".")} else {t = concat_str(t, "V")};
    if c.T[Z] == 0b0 then {t = concat_str(t, ".")} else {t = concat_str(t, "Z")};
    if c.T[IE] == 0b0 then {t = concat_str(t, ".")} else {t = concat_str(t, "I")};
    if c.T[C] == 0b0 then {t = concat_str(t, ".")} else {t = concat_str(t, "C")};
    t = concat_str(t, "\", ");
    s = concat_str(s, t);
    s = concat_str(s, json_cpu_register("IR", c.IR));
    s;
}

function json_read_expected_cpu_registers() = {
    // read one json record from file
    let r : bits(8) = read_one_json_line();
    // return 0x00 when succeded 
    if r == 0x00 then {
        expected.PC = int_json_get_field("P");
        expected.S = int_json_get_field("S");
        expected.A = int_json_get_field("A");
        expected.X = int_json_get_field("X");
        expected.Y = int_json_get_field("Y");
        expected.U = int_json_get_field("U");
        expected.V = int_json_get_field("V");
        expected.T = bits_to_flags(int_json_get_field("T"));
        expected.TM = int_json_get_field("TM");
        expected.IN = int_json_get_field("IN");
        expected.IR = int_json_get_field("IR");
        true;
    } else {
        print("Info: (json_read_expected_cpu_registers) End of reference file\n");
        false;
    };
}

function json_compare_against_expected(c) = {
    if (expected.PC != c.PC) then {return false};
    if (expected.S  != c.S ) then {return false};
    if (expected.A  != c.A ) then {return false};
    if (expected.X  != c.X ) then {return false};
    if (expected.Y  != c.Y ) then {return false};
    if (expected.U  != c.U ) then {return false};
    if (expected.V  != c.V ) then {return false};
    if (flags_to_bits(expected.T) != flags_to_bits(c.T) ) then {return false};
//    if (expected.TM != c.TM) then {return false};
//    expected.IN= int_json_get_field("IN");
    return true;
}
