/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

register m : asm_struct = struct {
    next_FD = false,
    FD = false,
    mnemonic = "",
    argc = 0,
    argv = ["", "", "", ""],
    codec = 0,
    codev = ["", "", "", "", ""],
}

val asm_operand : string -> unit
val asm_code_hex : bits(8) -> unit
val asm_code_str : string -> unit
val asm_codes : unit -> string
function asm_operand(s) = {
    let p = m.argc;
    if (0 <= p) & (p < 4) then {
        m.argv[p] = s;
        m.argc = p + 1;
    };
}
function asm_code_hex(c) = {
    let p = m.codec;
   if (0 <= p) & (p < 5) then {
        m.codev[p] = hex_strf(c);
        m.codec = p + 1;
    };
}
function asm_code_str(s) = {
    let p = m.codec;
   if (0 <= p) & (p < 5) then {
        m.codev[p] = s;
        m.codec = p + 1;
    };
}
function asm_codes() = {
    var s : string = "";
    foreach (i from 0 to 5) {
        if i < m.codec then {
            if i == 0 then {
                s = m.codev[0];
            } else if (1 <= i) & (i < 5) then {
                s = concat_str(s, " ");
                s = concat_str(s, m.codev[i]);
            };
        };
    };
    s;
}
function asm_FD() = {
    m.next_FD = true;
}
function asm_mnemonic(mnemonic) = {
    m.FD = m.next_FD;
    m.next_FD = false;
    m.mnemonic = mnemonic;
    m.argc = 0;
    m.argv = ["", "", "", ""];
    m.codec = 0;
    m.codev = ["", "", "", "", ""];

    if m.FD then {
        asm_code_hex(0xFD);
    };
    asm_code_hex(mem_read_c(0b0, cpu.PC));
}
function asm_register_low(reg) = {
    let ss : string = concat_str(reg_s(reg), "L");
    asm_operand(ss);
}
function asm_register_high(reg) = {
    let ss : string = concat_str(reg_s(reg), "H");
    asm_operand(ss);
}
function asm_register(reg) = {
    asm_operand(reg_s(reg));
}
function asm_register_aux(reg) = {
    asm_operand(reg_aux_s(reg));
}
function asm_indirect(reg) = {
    var ss : string = concat_str("(", reg_s(reg)); ss = concat_str(ss, ")");
    asm_operand(ss);
}
function asm_absolute(rel) = {
    let PCrel : bits(16) = cpu.PC + get_slice_int(16, rel, 0);
    let address : bits(16) = mem_read_c(0b0, PCrel) @ mem_read_c(0b0, PCrel+1);
    var ss : string = "";
    if asm_use_litteral then {
        ss = "(ab)";
        asm_code_str("a");
        asm_code_str("b");
    } else {
        asm_code_hex(mem_read_c(0b0, PCrel));
        asm_code_hex(mem_read_c(0b0, PCrel+1));
        ss = concat_str("(", hex_strf(address)); ss = concat_str(ss, ")");
    };
    asm_operand(ss);
}
function asm_me(me) = {
    let ss : string = ME_s(me);
    asm_operand(ss);
}
function asm_address(rel) = {
    let PCrel : bits(16) = cpu.PC + get_slice_int(16, rel, 0);
    let addr : bits(16) = mem_read_c(0b0, PCrel) @ mem_read_c(0b0, PCrel+1);
    var ss : string = "";
    if asm_use_litteral then {
        asm_code_str("a");
        asm_code_str("b");
        ss = "ab";
    } else {
        asm_code_hex(mem_read_c(0b0, PCrel));
        asm_code_hex(mem_read_c(0b0, PCrel+1));
        ss = hex_strf(addr);
    };
    asm_operand(ss);
}
function asm_immediate(rel) = {
    let PCrel : bits(16) = cpu.PC + get_slice_int(16, rel, 0);
    let i : bits(8) = mem_read_c(0b0, PCrel);
    var ss : string = "";
    if asm_use_litteral then {
        asm_code_str("i");
        ss = "i";
    } else {
        asm_code_hex(mem_read_c(0b0, PCrel));
        ss = hex_strf(i);
    };
    asm_operand(ss);
}
function asm_mnemonic_info(d) = {
    // data extracted from mnemonic code
    var ss : string = hex_strf(d);
    asm_operand(ss);
}

function asm_displacement(dir, rel) = {
    let PCrel : bits(16) = cpu.PC + get_slice_int(16, rel, 0);
    let i : bits(8) = mem_read_c(0b0, PCrel);
    var ss : string = "";
    if dir == 0b0 then {
        ss = "+";
    } else {
        ss = "-";
    };
    if asm_use_litteral then {
        asm_code_str("i");
        ss = concat_str(ss, "i");
    } else {
        asm_code_hex(mem_read_c(0b0, PCrel));
        ss = concat_str(ss, hex_strf(i));
    };
    asm_operand(ss);
}

function asm_to_json() = {
    var s : string = "";
    s = "\"asm\":\"";
    s = concat_str(s, m.mnemonic);
    foreach (i from 0 to 4) {
        if i < m.argc then {
            if i == 1 then {
                if m.argv[i-1] == "" then {
                    s = concat_str(s, m.argv[i]);
                } else if m.argv[i-1] == "#" then {
                    s = concat_str(s, m.argv[i]);
                } else {
                    s = concat_str(s, " ");
                    s = concat_str(s, m.argv[i]);
                }
            } else {
                if (0 <= i) & (i < 4) then {
                    s = concat_str(s, " ");
                    s = concat_str(s, m.argv[i]);
                };
            };
        };
    };
    concat_str(s, "\"");
}

function asm_to_csv() = {
    // BII,#(ab) i,FD ED a b i
    var s : string = "";
    s = m.mnemonic;
    s = concat_str(s, ",");
    foreach (i from 0 to 4) {
        if i < m.argc then {
            if i == 0 then {
                if (0 <= i) & (i < 4) then {
                    s = concat_str(s, m.argv[i]);
                };
            } else if i == 1 then {
                if m.argv[i-1] == "" then {
                    s = concat_str(s, m.argv[i]);
                } else if m.argv[i-1] == "#" then {
                    s = concat_str(s, m.argv[i]);
                } else {
                    s = concat_str(s, " ");
                    s = concat_str(s, m.argv[i]);
                }
            } else {
                if (0 <= i) & (i < 4) then {
                    s = concat_str(s, " ");
                    s = concat_str(s, m.argv[i]);
                };
            };
        };
    };
    s = concat_str(s, ",");
    concat_str(s, asm_codes());
}