/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// /////////////
// Instructions
// /////////////
scattered union ast
val decode : bits(8) -> option(ast)
val decode_FD : bits(8) -> option(ast)
val asm : ast -> unit
val execute : ast -> int

union clause ast = INVALID : (ME_e, bits(8))
$ifndef V_REGISTER
// VEJ F8, FA ,FC ,FE are invalid
function clause decode 0b11111000 = Some(INVALID(ME0, 0b11111000))
function clause decode 0b11111010 = Some(INVALID(ME0, 0b11111010))
function clause decode 0b11111100 = Some(INVALID(ME0, 0b11111100))
function clause decode 0b11111110 = Some(INVALID(ME0, 0b11111110))
$endif

$ifndef V_REGISTER
function clause decode 0x30 = Some(INVALID(ME0, 0x30))
function clause decode 0x31 = Some(INVALID(ME0, 0x31))
function clause decode 0x32 = Some(INVALID(ME0, 0x32))
function clause decode 0x33 = Some(INVALID(ME0, 0x33))
function clause decode 0x34 = Some(INVALID(ME0, 0x34))
function clause decode 0x35 = Some(INVALID(ME0, 0x35))
function clause decode 0x36 = Some(INVALID(ME0, 0x36))
function clause decode 0x37 = Some(INVALID(ME0, 0x37))
function clause decode 0x39 = Some(INVALID(ME0, 0x39))
function clause decode 0x3A = Some(INVALID(ME0, 0x3A))
function clause decode 0x3B = Some(INVALID(ME0, 0x3B))
function clause decode 0x3C = Some(INVALID(ME0, 0x3C))
function clause decode 0x3D = Some(INVALID(ME0, 0x3D))
function clause decode 0x3E = Some(INVALID(ME0, 0x3E))
function clause decode 0x3F = Some(INVALID(ME0, 0x3F))
function clause decode 0x70 = Some(INVALID(ME0, 0x70))
function clause decode 0x71 = Some(INVALID(ME0, 0x71))
function clause decode 0x72 = Some(INVALID(ME0, 0x72))
function clause decode 0x73 = Some(INVALID(ME0, 0x73))
function clause decode 0x74 = Some(INVALID(ME0, 0x74))
function clause decode 0x75 = Some(INVALID(ME0, 0x75))
function clause decode 0x76 = Some(INVALID(ME0, 0x76))
function clause decode 0x77 = Some(INVALID(ME0, 0x77))
function clause decode 0x78 = Some(INVALID(ME0, 0x78))
function clause decode 0x79 = Some(INVALID(ME0, 0x79))
function clause decode 0x7A = Some(INVALID(ME0, 0x7A))
function clause decode 0x7B = Some(INVALID(ME0, 0x7B))
function clause decode 0x7C = Some(INVALID(ME0, 0x7C))
function clause decode 0x7D = Some(INVALID(ME0, 0x7D))
function clause decode 0x7E = Some(INVALID(ME0, 0x7E))
function clause decode 0x7F = Some(INVALID(ME0, 0x7F))
function clause decode 0x98 = Some(INVALID(ME0, 0x98))
function clause decode 0xB0 = Some(INVALID(ME0, 0xB0))
function clause decode 0xB2 = Some(INVALID(ME0, 0xB2))
function clause decode 0xB4 = Some(INVALID(ME0, 0xB4))
function clause decode 0xB6 = Some(INVALID(ME0, 0xB6))
function clause decode 0xBC = Some(INVALID(ME0, 0xBC))

function clause decode_FD 0x31 = Some(INVALID(ME0, 0x31))
function clause decode_FD 0x33 = Some(INVALID(ME0, 0x33))
function clause decode_FD 0x35 = Some(INVALID(ME0, 0x35))
function clause decode_FD 0x37 = Some(INVALID(ME0, 0x37))
function clause decode_FD 0x38 = Some(INVALID(ME0, 0x38))
function clause decode_FD 0x39 = Some(INVALID(ME0, 0x39))
function clause decode_FD 0x3A = Some(INVALID(ME0, 0x3A)) // POP V
function clause decode_FD 0x3B = Some(INVALID(ME0, 0x3B))
function clause decode_FD 0x3C = Some(INVALID(ME0, 0x3C))
function clause decode_FD 0x3D = Some(INVALID(ME0, 0x3D))
function clause decode_FD 0x3E = Some(INVALID(ME0, 0x3E))
function clause decode_FD 0x3F = Some(INVALID(ME0, 0x3F))
function clause decode_FD 0x70 = Some(INVALID(ME0, 0x70))
function clause decode_FD 0x72 = Some(INVALID(ME0, 0x72))
function clause decode_FD 0x79 = Some(INVALID(ME0, 0x79))
function clause decode_FD 0x7A = Some(INVALID(ME0, 0x7A))
function clause decode_FD 0x7B = Some(INVALID(ME0, 0x7B))
function clause decode_FD 0x7D = Some(INVALID(ME0, 0x7D))
function clause decode_FD 0x7F = Some(INVALID(ME0, 0x7F))
function clause decode_FD 0xB8 = Some(INVALID(ME0, 0xB8)) // PSH V
function clause decode_FD 0xBC = Some(INVALID(ME0, 0xBC))
function clause decode_FD 0xFA = Some(INVALID(ME0, 0xFA))
function clause decode_FD 0x41 = Some(INVALID(ME0, 0x41)) // SIN #X
function clause decode_FD 0x43 = Some(INVALID(ME0, 0x43)) // SDE #X
function clause decode_FD 0x45 = Some(INVALID(ME0, 0x45)) // LIN #X
function clause decode_FD 0x47 = Some(INVALID(ME0, 0x47)) // LDE #X
function clause decode_FD 0x51 = Some(INVALID(ME0, 0x51)) // SIN #Y
function clause decode_FD 0x53 = Some(INVALID(ME0, 0x53)) // SDE #Y
function clause decode_FD 0x55 = Some(INVALID(ME0, 0x55)) // LIN #Y
function clause decode_FD 0x57 = Some(INVALID(ME0, 0x57)) // LDE #Y
function clause decode_FD 0x61 = Some(INVALID(ME0, 0x61)) // SIN #U
function clause decode_FD 0x63 = Some(INVALID(ME0, 0x63)) // SDE #U
function clause decode_FD 0x65 = Some(INVALID(ME0, 0x65)) // LIN #U
function clause decode_FD 0x67 = Some(INVALID(ME0, 0x67)) // LDE #U
function clause decode_FD 0x71 = Some(INVALID(ME0, 0x71)) // SIN #V
function clause decode_FD 0x73 = Some(INVALID(ME0, 0x73)) // SDE #V
function clause decode_FD 0x75 = Some(INVALID(ME0, 0x75)) // LIN #V
function clause decode_FD 0x77 = Some(INVALID(ME0, 0x77)) // LDE #V
$endif

union clause ast = LDA : (ME_e, mode_e, bits(2))
function clause decode 0b0 @ 0b0 @ reg : bits(2) @ 0b0100 = Some(LDA(ME0, REGISTER_LOW, reg))
function clause decode 0b1 @ 0b0 @ reg : bits(2) @ 0b0100 = Some(LDA(ME0, REGISTER_HIGH, reg))
function clause decode 0b0 @ 0b0 @ reg : bits(2) @ 0b0101 = Some(LDA(ME0, INDIRECT, reg))
function clause decode_FD 0b0 @ 0b0 @ reg : bits(2) @ 0b0101 = Some(LDA(ME1, INDIRECT, reg))
function clause decode 0b1010 @ 0b0101 = Some(LDA(ME0, ABSOLUTE, 0b00))
function clause decode_FD 0b1010 @ 0b0101 = Some(LDA(ME1, ABSOLUTE, 0b00))
function clause decode 0b1011 @ 0b0101 = Some(LDA(ME0, IMMEDIATE, 0b01))
function clause execute(LDA(me, mode, reg)) = {
    cpu.A = operand_read(me, mode, reg);
    check_Z(cpu.A);
    cpu.PC = cpu.PC + 1;
    return 5 + ME_count_m(me) + mode_count_m(mode);
}
function clause asm(LDA(me, mode, reg)) = {
    match mode {
        REGISTER_LOW => {
            asm_mnemonic("LDA"); asm_register_low(reg_m(reg));
        },
        INDIRECT => {
            asm_mnemonic("LDA"); asm_me(me); asm_indirect(reg_m(reg));
        },
        REGISTER_HIGH => {
            asm_mnemonic("LDA"); asm_register_high(reg_m(reg));
        },
        ABSOLUTE => {
            asm_mnemonic("LDA"); asm_me(me); asm_absolute(1);
        },
        IMMEDIATE => {
            if log_use_new_mnemonic then {
                asm_mnemonic("lda"); asm_immediate(1);
            } else {
                asm_mnemonic("LDI"); asm_register_aux(Areg); asm_immediate(1);
            };
        },
        REGISTER_A => { asm_mnemonic("LDA"); asm_register_aux(Areg); },
        REGISTER_16BITS => (),
    };
}

union clause ast = CPA : (ME_e, mode_e, bits(2))
function clause decode 0b0 @ 0b0 @ reg : bits(2) @ 0b0110 = Some(CPA(ME0, REGISTER_LOW, reg))
function clause decode 0b1 @ 0b0 @ reg : bits(2) @ 0b0110 = Some(CPA(ME0, REGISTER_HIGH, reg))
function clause decode 0b0 @ 0b0 @ reg : bits(2) @ 0b0111 = Some(CPA(ME0, INDIRECT, reg))
function clause decode_FD 0b0 @ 0b0 @ reg : bits(2) @ 0b0111 = Some(CPA(ME1, INDIRECT, reg))
function clause decode 0b1010 @ 0b0111 = Some(CPA(ME0, ABSOLUTE, 0b00))
function clause decode_FD 0b1010 @ 0b0111 = Some(CPA(ME1, ABSOLUTE, 0b00))
function clause decode 0b1011 @ 0b0111 = Some(CPA(ME0, IMMEDIATE, 0b01))
function clause execute(CPA(me, mode, reg)) = {
    let ope : bits(8) = operand_read(me, mode, reg);
    let res : bits(8) = add_and_flags(cpu.A, not_vec(ope), 0b1);
    cpu.PC = cpu.PC + 1;
    return 6 + ME_count_m(me) + mode_count_m(mode);
}
function clause asm(CPA(me, mode, reg)) = {
    match mode {
        REGISTER_LOW => {
            asm_mnemonic("CPA"); asm_register_low(reg_m(reg));
        },
        INDIRECT => {
            asm_mnemonic("CPA"); asm_me(me); asm_indirect(reg_m(reg));
        },
        REGISTER_HIGH => {
            asm_mnemonic("CPA"); asm_register_high(reg_m(reg));
        },
        ABSOLUTE => {
            asm_mnemonic("CPA"); asm_me(me); asm_absolute(1);
        },
        IMMEDIATE => {
            if log_use_new_mnemonic then {
                asm_mnemonic("cpa"); asm_immediate(1);
            } else {
                asm_mnemonic("CPI"); asm_register_aux(Areg); asm_immediate(1);
            }
        },
    };
}

union clause ast = CPI : (mode_e, bits(2))
function clause decode 0b01 @ reg : bits(2) @ 0b1100 = Some(CPI(REGISTER_HIGH, reg))
function clause decode 0b01 @ reg : bits(2) @ 0b1110 = Some(CPI(REGISTER_LOW, reg))
function clause execute(CPI(mode, reg)) = {
    let ope : bits(8) = operand_read(ME0, mode, reg);
    let i : bits(8) = operand_read(ME0, IMMEDIATE, 0b01);
    let res : bits(8) = add_and_flags(ope, not_vec(i), 0b1);
    cpu.PC = cpu.PC + 1;
    return 7;
}
function clause asm(CPI(mode, reg)) = {
    match mode {
        REGISTER_LOW => {
            asm_mnemonic("CPI"); asm_register_low(reg_m(reg)); asm_immediate(1);
        },
        REGISTER_HIGH => {
            asm_mnemonic("CPI"); asm_register_high(reg_m(reg)); asm_immediate(1);
        },
    };
}

union clause ast = SHR : unit
function clause decode 0b1101 @ 0b0101 = Some(SHR())
function clause execute(SHR()) = {
    let l : bits(8) = cpu.A;
    cpu.A[7..0] = 0b0 @ cpu.A [7..1];
    check_C(l[0]);
    check_Z(cpu.A);
    check_H(cpu.A & 0x08);
    let v : bits(1) = (l[0] & cpu.A[1]) | (l[1] & cpu.A[0]);
    check_V(v);
    cpu.PC = cpu.PC + 1;
    return 9;
}
function clause asm(SHR()) = {
    asm_mnemonic("SHR");
}

union clause ast = SHL : unit
function clause decode 0b1101 @ 0b1001 = Some(SHL())
function clause execute(SHL()) = {
    let l : bits(8) = cpu.A;
    cpu.A[7..0] = cpu.A [6..0] @ 0b0;
    check_C(l[7]);
    check_Z(cpu.A);
    if cpu.A[4] == 0b1 then {
        set_H();
    } else {
        reset_H();
    };
    let v : bits(1) = ((l[6] | l[7]) & not_vec(l[6] & l[7]));
    check_V(v);
    cpu.PC = cpu.PC + 1;
    return 6;
}
function clause asm(SHL()) = {
    asm_mnemonic("SHL");
}

union clause ast = ROL : unit
function clause decode 0b1101 @ 0b1011 = Some(ROL())
function clause execute(ROL()) = {
    let l : bits(8) = cpu.A;
    cpu.A[7..0] = cpu.A [6..0] @ cpu.T[C];
    check_C(l[7]);
    check_Z(cpu.A);
    check_H(cpu.A & 0x10);
    let v : bits(1) = ((l[6] | l[7]) & not_vec(l[6] & l[7]));
    check_V(v);
    cpu.PC = cpu.PC + 1;
    return 8;
}
function clause asm(ROL()) = {
    asm_mnemonic("ROL");
}

union clause ast = ROR : unit
function clause decode 0b1101 @ 0b0001 = Some(ROR())
function clause execute(ROR()) = {
    let l : bits(8) = cpu.A;
    cpu.A[7..0] = cpu.T[C] @ cpu.A [7..1];
    check_C(l[0]);
    check_Z(cpu.A);
    check_H(cpu.A & 0x08);
    let v : bits(1) = (l[0] & cpu.A[1]) | (l[1] & cpu.A[0]);
    check_V(v);
    cpu.PC = cpu.PC + 1;
    return 9;
}
function clause asm(ROR()) = {
    asm_mnemonic("ROR");
}

union clause ast = NOP : unit
function clause decode 0b0011 @ 0b1000 = Some(NOP())
function clause execute(NOP()) = {
    cpu.PC = cpu.PC + 1;
    return 5;
}
function clause asm(NOP()) = {
    asm_mnemonic("NOP");
}

union clause ast = HLT : unit
function clause decode_FD 0b10110001 = Some(HLT())
// The CPU stops until an interrupt is acknowledged (fetch_decode_execute).
// P already points after HLT, so the interrupt pushes that address.
function clause execute(HLT()) = {
    cpu.HALT = 0b1;
    cpu.PC = cpu.PC + 1;
    return 9;
}
function clause asm(HLT()) = {
    asm_mnemonic("HLT");
}

union clause ast = OFF : unit
function clause decode_FD 0b01001100 = Some(OFF())
function clause execute(OFF()) = {
    cpu.PC = cpu.PC + 1;
    return 8;
}
function clause asm(OFF()) = {
    asm_mnemonic("OFF");
}

union clause ast = STA : (ME_e, mode_e, bits(2))
function clause decode 0b00 @ reg : bits(2) @ 0b1000 = Some(STA(ME0, REGISTER_HIGH, reg))
function clause decode 0b1001 @ 0b1000 = Some(STA(ME0, REGISTER_HIGH, 0b11))
function clause decode 0b00 @ reg : bits(2) @ 0b1010 = Some(STA(ME0, REGISTER_LOW, reg))
function clause decode 0b00 @ reg : bits(2) @ 0b1110 = Some(STA(ME0, INDIRECT, reg))
function clause decode 0b1010 @ 0b1110 = Some(STA(ME0, ABSOLUTE, 0b00))
function clause decode_FD 0b00 @ reg : bits(2) @ 0b1110 = Some(STA(ME1, INDIRECT, reg))
function clause decode_FD 0b1010 @ 0b1110 = Some(STA(ME1, ABSOLUTE, 0b00))
function clause execute(STA(me, mode, reg)) = {
    addr_buf_read(mode);
    result_write(me, mode, reg, cpu.A);
    cpu.PC = cpu.PC + 1;
    return 5 + ME_count_m(me) + mode_count_m(mode);
}
function clause asm(STA(me, mode, reg)) = {
    match mode {
        REGISTER_LOW => {
            asm_mnemonic("STA"); asm_register_low(reg_m(reg));
        },
        REGISTER_HIGH => {
            asm_mnemonic("STA"); asm_register_high(reg_m(reg));
        },
        INDIRECT => {
            asm_mnemonic("STA"); asm_me(me); asm_indirect(reg_m(reg));
        },
        ABSOLUTE => {
            asm_mnemonic("STA"); asm_me(me); asm_absolute(1);
        },
    };
}

union clause ast = LOP : unit
function clause decode 0x88 = Some(LOP())
function clause execute(LOP()) = {
    var cycle : int = 8;
    let i : bits(8) = operand_read(ME0, IMMEDIATE, 0b01);
    let ope : bits(8) = operand_read(ME0, REGISTER_LOW, 0b10);
    cpu.PC = cpu.PC + 1;
    if cpu.U[7 .. 0] != 0x00 then {
        cpu.PC = sub16(cpu.PC, i);
        cycle = cycle + 3;
    };
    cpu.U[7 .. 0] = sub8(ope, 0x01);
    return cycle;
}
function clause asm(LOP()) = {
    // Sharp manual format "LOP i": UL is implicit, and the
    // displacement i is always subtracted from P.
    asm_mnemonic("LOP"); asm_immediate(1);
}

union clause ast = LDI : (mode_e, bits(2))
function clause decode 0b01 @ reg : bits(2) @ 0b1000 = Some(LDI(REGISTER_HIGH, reg))
function clause decode 0b01 @ reg : bits(2) @ 0b1010 = Some(LDI(REGISTER_LOW, reg))
// function clause decode 0b1011 @ 0b0101 = Some(LDI(IMMEDIATE, 0b01)) // see LDS
function clause execute(LDI(mode, reg)) = {
    let i : bits(8) = operand_read(ME0, IMMEDIATE, 0b01);
    result_write(ME0, mode, reg, i);
    cpu.PC = cpu.PC + 1;
    return 5 + mode_count_m(mode);
}
function clause asm(LDI(mode, reg)) = {
    match mode {
        REGISTER_LOW => {
            asm_mnemonic("LDI"); asm_register_low(reg_m(reg)); asm_immediate(1);

        },
        REGISTER_HIGH => {
            asm_mnemonic("LDI"); asm_register_high(reg_m(reg)); asm_immediate(1);
        },
    };
}

union clause ast = SIN_SDE : (ME_e, op_e, bits(2))
function clause decode 0b01 @ reg : bits(2) @ 0b0001 = Some(SIN_SDE(ME0, SIN, reg))
function clause decode 0b01 @ reg : bits(2) @ 0b0011 = Some(SIN_SDE(ME0, SDE, reg))
function clause decode_FD 0b01 @ reg : bits(2) @ 0b0001 = Some(SIN_SDE(ME1, SIN, reg))
function clause decode_FD 0b01 @ reg : bits(2) @ 0b0011 = Some(SIN_SDE(ME1, SDE, reg))
function clause execute(SIN_SDE(me, direction, reg)) = {
    match reg_m(reg) {
        Xreg => {
            bus_write(me, cpu.X, cpu.A);
            match direction {SIN => cpu.X = add16(cpu.X, 0x01), SDE => cpu.X = sub16(cpu.X, 0x01),}
        },
        Yreg => {
            bus_write(me, cpu.Y, cpu.A);
            match direction {SIN => cpu.Y = add16(cpu.Y, 0x01), SDE => cpu.Y = sub16(cpu.Y, 0x01),}
        },
        Ureg => {
            bus_write(me, cpu.U, cpu.A);
            match direction {SIN => cpu.U = add16(cpu.U, 0x01), SDE => cpu.U = sub16(cpu.U, 0x01),}
        },
        Vreg => {
            bus_write(me, cpu.V, cpu.A);
            match direction {SIN => cpu.V = add16(cpu.V, 0x01), SDE => cpu.V = sub16(cpu.V, 0x01),}
        },
    };
    cpu.PC = cpu.PC + 1;
    return 6 + ME_count_m(me);
}
function clause asm(SIN_SDE(me, direction, reg)) = {
    asm_mnemonic(op_s(direction)); asm_me(me); asm_register(reg_m(reg));
}

union clause ast = LDX : (bits(3))
function clause decode_FD 0b00 @ reg : bits(2) @ 0b1000 = Some(LDX(0b0 @ reg))
function clause decode_FD 0b010 @ reg1 : bits(1) @ 0b1000 = Some(LDX(0b10 @ reg1))
function clause execute(LDX(reg)) = {
    match reg[2] {
        0b0 =>
        match reg_m(reg[1 .. 0]) {
            Xreg => { cpu.X = cpu.X;},
            Yreg => { cpu.X = cpu.Y;},
            Ureg => { cpu.X = cpu.U;},
            Vreg => { cpu.X = cpu.V;},
        },
        0b1 =>
        match reg[0] {
            0b0 => { cpu.X = cpu.S;},
            0b1 => { cpu.X = cpu.PC;},
        },
    };
    cpu.PC = cpu.PC + 1;
    return 11;
}
function clause asm(LDX(reg)) = {
    match reg[2] {
        0b0 => { asm_mnemonic("LDX"); asm_register(reg_m(reg[1..0])); },
        0b1 =>
        match reg[0] {
            0b0 => { asm_mnemonic("LDX"); asm_register_aux(Sreg); },
            0b1 => { asm_mnemonic("LDX"); asm_register_aux(Preg); },
        },
    };
}

union clause ast = STX : (bits(3))
function clause decode_FD 0b01 @ reg : bits(2) @ 0b1010 = Some(STX(0b0 @ reg))
function clause decode_FD 0b010 @ reg1 : bits(1) @ 0b1110 = Some(STX(0b10 @ reg1))
function clause execute(STX(reg)) = {
    cpu.PC = cpu.PC + 1; // must be placed before as PC may be updated
    match reg[2] {
        0b0 =>
        match reg_m(reg[1 .. 0]) {
            Xreg => { cpu.X = cpu.X;},
            Yreg => { cpu.Y = cpu.X;},
            Ureg => { cpu.U = cpu.X;},
            Vreg => { cpu.V = cpu.X;},
        },
        0b1 =>
        match reg[0] {
            0b0 => { cpu.S = cpu.X;},
            0b1 => { cpu.PC = cpu.X;},
        },
    };
    return 11;
}
function clause asm(STX(reg)) = {
    match reg[2] {
        0b0 => {
            asm_mnemonic("STX"); asm_register(reg_m(reg[1..0]));
        },
        0b1 =>
            match reg[0] {
                0b0 => { asm_mnemonic("STX"); asm_register_aux(Sreg); },
                0b1 => { asm_mnemonic("STX"); asm_register_aux(Preg); },
            },
    };
}

union clause ast = LIN_LDE : (ME_e, op_e, bits(2))
function clause decode 0b01 @ reg : bits(2) @ 0b0101 = Some(LIN_LDE(ME0, LIN, reg))
function clause decode 0b01 @ reg : bits(2) @ 0b0111 = Some(LIN_LDE(ME0, LDE, reg))
function clause decode_FD 0b01 @ reg : bits(2) @ 0b0101 = Some(LIN_LDE(ME1, LIN, reg))
function clause decode_FD 0b01 @ reg : bits(2) @ 0b0111 = Some(LIN_LDE(ME1, LDE, reg))
function clause execute(LIN_LDE(me, direction, reg)) = {
    match reg_m(reg) {
        Xreg => {
            cpu.A = bus_read(me, cpu.X);
            cpu.X = match direction {LIN => add16(cpu.X, 0x01), LDE => sub16(cpu.X, 0x01),}
        },
        Yreg => {
            cpu.A = bus_read(me, cpu.Y);
            cpu.Y = match direction {LIN => add16(cpu.Y, 0x01), LDE => sub16(cpu.Y, 0x01),}
        },
        Ureg => {
            cpu.A = bus_read(me, cpu.U);
            cpu.U = match direction {LIN => add16(cpu.U, 0x01), LDE => sub16(cpu.U, 0x01),}
        },
        Vreg => {
            cpu.A = bus_read(me, cpu.V);
            cpu.V = match direction {LIN => add16(cpu.V, 0x01), LDE => sub16(cpu.V, 0x01),}
        },
    };
    check_Z(cpu.A);
    cpu.PC = cpu.PC + 1;
    return 6 + ME_count_m(me);
}
function clause asm(LIN_LDE(me, direction, reg)) = {
    asm_mnemonic(op_s(direction)); asm_me(me); asm_register(reg_m(reg));
}

union clause ast = TIN : unit
function clause decode 0b1111 @ 0b0101 = Some(TIN())
function clause execute(TIN()) = {
    bus_write(ME0, cpu.Y, bus_read(ME0, cpu.X));
    cpu.X = add16(cpu.X, 0x01);
    cpu.Y = add16(cpu.Y, 0x01);
    cpu.PC = cpu.PC + 1;
    return 7;
}
function clause asm(TIN()) = {
    asm_mnemonic("TIN");
}

union clause ast = CIN : unit
function clause decode 0b1111 @ 0b0111 = Some(CIN())
function clause execute(CIN()) = {
    let ope : bits(8) = operand_read(ME0, INDIRECT, 0b00); // Xreg
    let res : bits(8) = add_and_flags(cpu.A, not_vec(ope), 0b1);
    cpu.X = add16(cpu.X, 0x01);
    cpu.PC = cpu.PC + 1;
    return 7;
}
function clause asm(CIN()) = {
    asm_mnemonic("CIN");
}

/*
 AND | (cpu.X)   | 09
 AND | (cpu.Y)   | 19
 AND | (cpu.U)   | 29
*and | (cpu.V)   | 39
 AND | (ab)  | A9 a b
 AND | #(cpu.X)  | FD 09
 AND | #(cpu.Y)  | FD 19
 AND | #(cpu.U)  | FD 29
*and | #(v)  | FD 39
 AND | #(ab) | FD A9 a b
*/
union clause ast = AND_ORA_EOR : (ME_e, op_e, mode_e, bits(2))
function clause decode 0b00 @ reg : bits(2) @ 0b1001 = Some(AND_ORA_EOR(ME0, AND, INDIRECT, reg))
function clause decode 0b1010 @ 0b1001 = Some(AND_ORA_EOR(ME0, AND, ABSOLUTE, 0b00))
function clause decode_FD 0b00 @ reg : bits(2) @ 0b1001 = Some(AND_ORA_EOR(ME1, AND, INDIRECT, reg))
function clause decode_FD 0b1010 @ 0b1001 = Some(AND_ORA_EOR(ME1, AND, ABSOLUTE, 0b00))
function clause decode 0b1011 @ 0b1001 = Some(AND_ORA_EOR(ME0, AND, IMMEDIATE, 0b00))

function clause decode 0b00 @ reg : bits(2) @ 0b1011 = Some(AND_ORA_EOR(ME0, ORA, INDIRECT, reg))
function clause decode 0b1010 @ 0b1011 = Some(AND_ORA_EOR(ME0, ORA, ABSOLUTE, 0b00))
function clause decode_FD 0b00 @ reg : bits(2) @ 0b1011 = Some(AND_ORA_EOR(ME1, ORA, INDIRECT, reg))
function clause decode_FD 0b1010 @ 0b1011 = Some(AND_ORA_EOR(ME1, ORA, ABSOLUTE, 0b00))
function clause decode 0b1011 @ 0b1011 = Some(AND_ORA_EOR(ME0, ORA, IMMEDIATE, 0b00))

function clause decode 0b00 @ reg : bits(2) @ 0b1101 = Some(AND_ORA_EOR(ME0, EOR, INDIRECT, reg))
function clause decode 0b1010 @ 0b1101 = Some(AND_ORA_EOR(ME0, EOR, ABSOLUTE, 0b00))
function clause decode_FD 0b00 @ reg : bits(2) @ 0b1101 = Some(AND_ORA_EOR(ME1, EOR, INDIRECT, reg))
function clause decode_FD 0b1010 @ 0b1101 = Some(AND_ORA_EOR(ME1, EOR, ABSOLUTE, 0b00))
function clause decode 0b1011 @ 0b1101 = Some(AND_ORA_EOR(ME0, EOR, IMMEDIATE, 0b00))
function clause execute(AND_ORA_EOR(me, and_ora_eor, mode, reg)) = {
    let ope : bits(8) = operand_read(me, mode, reg);
    match and_ora_eor {
        AND => {cpu.A = and_vec(cpu.A, ope); },
        ORA => {cpu.A = or_vec(cpu.A, ope); },
        EOR => {cpu.A = xor_vec(cpu.A, ope); },
    };
    check_Z(cpu.A);
    cpu.PC = cpu.PC + 1;
    return 6 + ME_count_m(me) + mode_count_m(mode);
}
function clause asm(AND_ORA_EOR(me, and_ora_eor, mode, reg)) = {
    match mode {
        IMMEDIATE => {
            if log_use_new_mnemonic then {
                match and_ora_eor {
                    AND => asm_mnemonic("and"),
                    ORA => asm_mnemonic("ora"),
                    EOR => asm_mnemonic("eor"),
                };
            } else {
                match and_ora_eor {
                    AND => { asm_mnemonic("ANI"); asm_register_aux(Areg); },
                    ORA => { asm_mnemonic("ORI"); asm_register_aux(Areg); },
                    EOR => { asm_mnemonic("EAI"); }, // no reference to A register
                };
            };
            asm_immediate(1);
        },
        INDIRECT => {
            asm_mnemonic(op_s(and_ora_eor)); asm_me(me); asm_indirect(reg_m(reg));
        },
        ABSOLUTE => {
            asm_mnemonic(op_s(and_ora_eor)); asm_me(me); asm_absolute(1);
        },
    };
}

/*
 ANI | cpu.A     | B9 i
 ANI | (cpu.X)   | 49 i
 ANI | (cpu.Y)   | 59 i
 ANI | (cpu.U)   | 69 i
*ani | (cpu.V)   | 79 i
 ANI | (ab)  | E9 a b i
 ANI | #(cpu.X)  | FD 49 i
 ANI | #(cpu.Y)  | FD 59 i
 ANI | #(cpu.U)  | FD 69 i
*ani | #(v)  | FD 79 i
 ANI | #(ab) | FD E9 a b i
*/
union clause ast = ANI_ORI_EAI : (ME_e, op_e, mode_e, bits(2))
function clause decode 0b01 @ reg : bits(2) @ 0b1001 = Some(ANI_ORI_EAI(ME0, ANI, INDIRECT, reg))
function clause decode 0b1110 @ 0b1001 = Some(ANI_ORI_EAI(ME0, ANI, ABSOLUTE, 0b00))
function clause decode_FD 0b01 @ reg : bits(2) @ 0b1001 = Some(ANI_ORI_EAI(ME1, ANI, INDIRECT, reg))
function clause decode_FD 0b1110 @ 0b1001 = Some(ANI_ORI_EAI(ME1, ANI, ABSOLUTE, 0b00))
function clause decode 0b01 @ reg : bits(2) @ 0b1011 = Some(ANI_ORI_EAI(ME0, ORI, INDIRECT, reg))
function clause decode 0b1110 @ 0b1011 = Some(ANI_ORI_EAI(ME0, ORI, ABSOLUTE, 0b00))
function clause decode_FD 0b01 @ reg : bits(2) @ 0b1011 = Some(ANI_ORI_EAI(ME1, ORI, INDIRECT, reg))
function clause decode_FD 0b1110 @ 0b1011 = Some(ANI_ORI_EAI(ME1, ORI, ABSOLUTE, 0b00))
function clause execute(ANI_ORI_EAI(me, and_ora_eor, mode, reg)) = {
    let ope : bits(8) = operand_read(me, mode, reg);
    let i : bits(8) = operand_read(ME0, IMMEDIATE, 0b01);
    var res : bits(8) = 0x00;
    match and_ora_eor {
        ANI => {res = and_vec(ope, i); },
        ORI => {res = or_vec(ope, i); },
        EAI => {res = xor_vec(ope, i); },
    };
    check_Z(res);
    result_write(me, mode, reg, res);
    cpu.PC = cpu.PC + 1;
    return 12 + ME_count_m(me) + mode_count_m(mode);
}
function clause asm(ANI_ORI_EAI(me, and_ora_eor, mode, reg)) = {
    match mode {
        INDIRECT => {
            asm_mnemonic(op_s(and_ora_eor)); asm_me(me); asm_indirect(reg_m(reg)); asm_immediate(1);
        },
        ABSOLUTE => {
            asm_mnemonic(op_s(and_ora_eor)); asm_me(me); asm_absolute(1); asm_immediate(3);
        },
    };
}

/*
 BIT | (cpu.X)   | 0F
 BIT | (cpu.Y)   | 1F
 BIT | (cpu.U)   | 2F
 BIT | (cpu.V)   | 3F
 BIT | (ab)  | AF a b
 BIT | #(cpu.X)  | FD 0F
 BIT | #(cpu.Y)  | FD 1F
 BIT | #(cpu.U)  | FD 2F
 BIT | #(cpu.V)  | FD 3F
 BIT | #(ab) | FD AF a b
*/
union clause ast = BIT : (ME_e, mode_e, bits(2))
function clause decode 0b00 @ reg : bits(2) @ 0b1111 = Some(BIT(ME0, INDIRECT, reg))
function clause decode 0b1010 @ 0b1111 = Some(BIT(ME0, ABSOLUTE, 0b00))
function clause decode 0b1011 @ 0b1111 = Some(BIT(ME0, IMMEDIATE, 0b00))
function clause decode_FD 0b00 @ reg : bits(2) @ 0b1111 = Some(BIT(ME1, INDIRECT, reg))
function clause decode_FD 0b1010 @ 0b1111 = Some(BIT(ME1, ABSOLUTE, 0b00))
function clause execute(BIT(me, mode, reg)) = {
    let ope : bits(8) = operand_read(me, mode, reg);
    let res : bits(8) = and_vec(cpu.A, ope);
    check_Z(res);
    cpu.PC = cpu.PC + 1;
    return 6 + ME_count_m(me) + mode_count_m(mode);
}
function clause asm(BIT(me, mode, reg)) = {
    match mode {
        IMMEDIATE => {
            if log_use_new_mnemonic then {
                asm_mnemonic("bit"); asm_immediate(1);
            } else {
                asm_mnemonic("BII"); asm_register_aux(Areg); asm_immediate(1);
            };
        },
        INDIRECT => {
            asm_mnemonic("BIT"); asm_me(me); asm_indirect(reg_m(reg));
        },
        ABSOLUTE => {
            asm_mnemonic("BIT"); asm_me(me); asm_absolute(1);
        },
    };
}

/*
 BII | cpu.A     | BF i
 BII | (cpu.X)   | 4D i
 BII | (cpu.Y)   | 5D i
 BII | (cpu.U)   | 6D i
 BII | (cpu.V)   | 7D i
 BII | (ab)  | ED a b i
 BII | #(cpu.X)  | FD 4D i
 BII | #(cpu.Y)  | FD 5D i
 BII | #(cpu.U)  | FD 6D i
 BII | #(cpu.V)  | FD 7D i
 BII | #(ab) | FD ED a b i
*/
union clause ast = BII : (ME_e, mode_e, bits(2))
function clause decode 0b01 @ reg : bits(2) @ 0b1101 = Some(BII(ME0, INDIRECT, reg))
function clause decode 0b1110 @ 0b1101 = Some(BII(ME0, ABSOLUTE, 0b00))
function clause decode_FD 0b01 @ reg : bits(2) @ 0b1101 = Some(BII(ME1, INDIRECT, reg))
function clause decode_FD 0b1110 @ 0b1101 = Some(BII(ME1, ABSOLUTE, 0b00))
function clause execute(BII(me, mode, reg)) = {
    let ope : bits(8) = operand_read(me, mode, reg);
    let i : bits(8) = operand_read(me, IMMEDIATE, 0b01);
    let res : bits(8) = and_vec(ope, i);
    check_Z(res);
    cpu.PC = cpu.PC + 1;
    return 9 + ME_count_m(me) + mode_count_m(mode);
}
function clause asm(BII(me, mode, reg)) = {
    match mode {
        INDIRECT => {
            asm_mnemonic("BII"); asm_me(me); asm_indirect(reg_m(reg)); asm_immediate(1);
        },
        ABSOLUTE => {
            asm_mnemonic("BII"); asm_me(me); asm_absolute(1); asm_immediate(3);
        },
    };
}

union clause ast = PSH : (mode_e, bits(2))
function clause decode_FD 0b10 @ reg : bits(2) @ 0b1000 = Some(PSH(REGISTER_16BITS, reg))
function clause decode_FD 0b1100 @ 0b1000 = Some(PSH(REGISTER_A, 0b00))
function clause execute(PSH(mode, reg)) = {
    var ope : bits(8) = 0x00;
    var cycle : int = 0;
    match mode {
        REGISTER_A => {
            ope = operand_read(ME0, REGISTER_A, reg);
            bus_write(ME0, cpu.S, ope);
            cpu.S = sub16(cpu.S, 0x01);
            cpu.PC = cpu.PC + 1;
            cycle = 11;
        },
        REGISTER_16BITS => {
            ope = operand_read(ME0, REGISTER_LOW, reg);
            bus_write(ME0, cpu.S, ope);
            cpu.S = sub16(cpu.S, 0x01);
            ope = operand_read(ME0, REGISTER_HIGH, reg);
            bus_write(ME0, cpu.S, ope);
            cpu.S = sub16(cpu.S, 0x01);
            cpu.PC = cpu.PC + 1;
            cycle = 14;
        },
    };
    return cycle;
}
function clause asm(PSH(mode, reg)) = {
    match mode {
        REGISTER_A => {
            asm_mnemonic("PSH"); asm_register_aux(Areg);
        },
        REGISTER_16BITS => {
            asm_mnemonic("PSH"); asm_register(reg_m(reg));
        },
    };
}

union clause ast = POP : (mode_e, bits(2))
function clause decode_FD 0b00 @ reg : bits(2) @ 0b1010 = Some(POP(REGISTER_16BITS, reg))
function clause decode_FD 0b1000 @ 0b1010 = Some(POP(REGISTER_A, 0b00))
function clause execute(POP(mode, reg)) = {
    var cycle : int = 0;
    match mode {
        REGISTER_A => {
            cpu.S = add16(cpu.S, 0x01);
            cpu.A = bus_read(ME0, cpu.S);
            check_Z(cpu.A);
            cpu.PC = cpu.PC + 1;
            cycle = 12;
        },
        REGISTER_16BITS => {
            cpu.S = add16(cpu.S, 0x01);
            result_write(ME0, REGISTER_HIGH, reg, bus_read(ME0, cpu.S));
            cpu.S = add16(cpu.S, 0x01);
            result_write(ME0, REGISTER_LOW, reg, bus_read(ME0, cpu.S));
            cpu.PC = cpu.PC + 1;
            cycle = 15;
        },
    };
    return cycle;
}
function clause asm(POP(mode, reg)) = {
    match mode {
        REGISTER_A => {
            asm_mnemonic("POP"); asm_register_aux(Areg);
        },
        REGISTER_16BITS => {
            asm_mnemonic("POP"); asm_register(reg_m(reg));
        },
    };
}

union clause ast = SJP : unit
function clause decode 0b1011 @ 0b1110 = Some(SJP())
function clause execute(SJP()) = {
    let addr : bits(16) = inst_read(1) @ inst_read(2);
    cpu.PC = cpu.PC + 3;
    bus_write(ME0, cpu.S, cpu.PC[7..0]);
    cpu.S = sub16(cpu.S, 0x01);
    bus_write(ME0, cpu.S, cpu.PC[15..8]);
    cpu.S = sub16(cpu.S, 0x01);
    cpu.PC = addr;
    return 19;
}
function clause asm(SJP()) = {
    asm_mnemonic("SJP"); asm_address(1);
}

union clause ast = RTN : unit
function clause decode 0b1001 @ 0b1010 = Some(RTN())
function clause execute(RTN()) = {
    cpu.S = add16(cpu.S, 0x01);
    cpu.PC[15..8] = bus_read(ME0, cpu.S);
    cpu.S = add16(cpu.S, 0x01);
    cpu.PC[7..0] = bus_read(ME0, cpu.S);
    return 11;
}
function clause asm(RTN()) = {
    asm_mnemonic("RTN");
}

union clause ast = RTI : unit
function clause decode 0b1000 @ 0b1010 = Some(RTI())
function clause execute(RTI()) = {
    cpu.S = add16(cpu.S, 0x01);
    cpu.PC[15..8] = bus_read(ME0, cpu.S);
    cpu.S = add16(cpu.S, 0x01);
    cpu.PC[7..0] = bus_read(ME0, cpu.S);
    cpu.S = add16(cpu.S, 0x01);
    let t : bits(8) = bus_read(ME0, cpu.S);
    set_H(t[4]);
    set_V(t[3]);
    set_Z(t[2]);
    set_IE(t[1]);
    set_C(t[0]);
    return 14;
}
function clause asm(RTI()) = {
    asm_mnemonic("RTI");
}

union clause ast = VEJ : (bits(8))
function clause decode 0b11 @ vec : bits(5) @ 0b0 = Some(VEJ(0b11 @ vec @ 0b0))
function clause execute(VEJ(vec)) = {
    cpu.PC = cpu.PC + 1;
    bus_write(ME0, cpu.S, cpu.PC[7..0]);
    cpu.S = sub16(cpu.S, 0x01);
    bus_write(ME0, cpu.S, cpu.PC[15..8]);
    cpu.S = sub16(cpu.S, 0x01);
    let addr : bits(16) = 0xFF @ vec;
    cpu.PC = bus_read(ME0, addr) @ bus_read(ME0, addr + 1);
    reset_Z();
    return 17;
}
function clause asm(VEJ(vec)) = {
    asm_mnemonic("VEJ"); asm_mnemonic_info(vec);
}

union clause ast = VMJ : unit
function clause decode 0b1100 @ 0b1101 = Some(VMJ())
function clause execute(VMJ()) = {
    let addr : bits(16) = 0xFF @ inst_read(1);
    cpu.PC = cpu.PC + 2;
    bus_write(ME0, cpu.S, cpu.PC[7..0]);
    cpu.S = sub16(cpu.S, 0x01);
    bus_write(ME0, cpu.S, cpu.PC[15..8]);
    cpu.S = sub16(cpu.S, 0x01);
    cpu.PC = bus_read(ME0, addr) @ bus_read(ME0, addr + 1);
    reset_Z();
    return 20;
}
function clause asm(VMJ()) = {
    asm_mnemonic("VMJ"); asm_immediate(1);
}

// VV would be 0b11001101 but this opcode is reserved for VMJ
// so always keep VMJ before this instruction
union clause ast = VECTOR_SUBROUTINE : bits(4)
function clause decode 0b1100 @ test : bits(3) @ 0b1 = Some(VECTOR_SUBROUTINE(0b0 @ test))
function clause execute(VECTOR_SUBROUTINE(test)) = {
    var cycle : int = 0;
    let addr : bits(16) = 0xFF @ inst_read(1);
    var cond : bits(1) = 0b0;
    match test[2..1] {
        0b00 => cond = cpu.T[C],
        0b01 => cond = cpu.T[H],
        0b10 => cond = cpu.T[Z],
        0b11 => cond = cpu.T[V],
    };
    if cond == test[0] then {
        cpu.PC = cpu.PC + 2;
        bus_write(ME0, cpu.S, cpu.PC[7..0]);
        cpu.S = sub16(cpu.S, 0x01);
        bus_write(ME0, cpu.S, cpu.PC[15..8]);
        cpu.S = sub16(cpu.S, 0x01);
        cpu.PC = bus_read(ME0, addr) @ bus_read(ME0, addr + 1);
        reset_Z();
        cycle = 21;
    } else {
        cpu.PC = cpu.PC + 2;
        reset_Z();
        cycle = 8;
    };
    return cycle;
}
function clause asm(VECTOR_SUBROUTINE(test)) = {
    let mnemonic : string = concat_str("V", test_s(test_m(test)));
    asm_mnemonic(mnemonic); asm_immediate(1);
}

/*
 BCH | +     | 8E i
 BCH | -     | 9E i
 BCS | +     | 83 i
 BCS | -     | 93 i
 BCR | +     | 81 i
 BCR | -     | 91 i
 BHS | +     | 87 i
 BHS | -     | 97 i
 BHR | +     | 85 i
 BHR | -     | 95 i
 BCH | +     | 8E i
 BCH | -     | 9E i
*/
union clause ast = BRA : (bits(1), bits(4))
function clause decode 0b100 @ dir : bits(1) @ test : bits(3) @ 0b1 = Some(BRA(dir, 0b0 @ test))
function clause decode 0b100 @ dir : bits(1) @ 0b1110 = Some(BRA(dir, 0b1111))
function clause execute(BRA(dir, test)) = {
    var cycle : int = 8;
    let i : bits(8) = operand_read(ME0, IMMEDIATE, 0b01);
    var cond : bits(1) = 0b0;
    match test_m(test) {
        CR => cond = not_vec(cpu.T[C]),
        CS => cond = cpu.T[C],
        HR => cond = not_vec(cpu.T[H]),
        HS => cond = cpu.T[H],
        VR => cond = not_vec(cpu.T[V]),
        VS => cond = cpu.T[V],
        ZR => cond = not_vec(cpu.T[Z]),
        ZS => cond = cpu.T[Z],
        CH => {
            cond = 0b1;
            cycle = 6;
        },
    };
    cpu.PC = cpu.PC + 1;
    if cond == 0b1 then {
        if dir == 0b0 then {
            cpu.PC = add16(cpu.PC, i);
            cycle = cycle + branch_count_m(cond @ dir);
        } else {
            cpu.PC = sub16(cpu.PC, i);
            cycle= cycle + branch_count_m(cond @ dir);
        }
    };
    return cycle;
}
function clause asm(BRA(dir, test)) = {
    let mnemonic : string = concat_str("B", test_s(test_m(test)));
    asm_mnemonic(mnemonic); asm_displacement(dir, 1);
}

union clause ast = JMP : unit
function clause decode 0b1011 @ 0b1010 = Some(JMP())
function clause execute(JMP()) = {
    let addr : bits(16) = inst_read(1) @ inst_read(2);
    cpu.PC = addr;
    return 12;
}
function clause asm(JMP()) = {
    asm_mnemonic("JMP"); asm_address(1);
}

union clause ast = INC_DEC : (op_e, mode_e, bits(2))
function clause decode 0b01 @ reg : bits(2) @ 0b0000 = Some(INC_DEC(INC, REGISTER_LOW, reg))
function clause decode 0b01 @ reg : bits(2) @ 0b0100 = Some(INC_DEC(INC, REGISTER_16BITS, reg))
function clause decode 0b1101 @ 0b1101 = Some(INC_DEC(INC, REGISTER_A, 0b00))
function clause decode_FD 0b01 @ reg : bits(2) @ 0b0000 = Some(INC_DEC(INC, REGISTER_HIGH, reg))
function clause decode 0b01 @ reg : bits(2) @ 0b0010 = Some(INC_DEC(DEC, REGISTER_LOW, reg))
function clause decode 0b01 @ reg : bits(2) @ 0b0110 = Some(INC_DEC(DEC, REGISTER_16BITS, reg))
function clause decode 0b1101 @ 0b1111 = Some(INC_DEC(DEC, REGISTER_A, 0b00))
function clause decode_FD 0b01 @ reg : bits(2) @ 0b0010 = Some(INC_DEC(DEC, REGISTER_HIGH, reg))
function clause execute(INC_DEC(direction, mode, reg)) = {
    var b : bits(8) = 0x01;
    var cycle : int = 5;
    match direction {
        INC => b = 0x01,
        DEC => b = 0xFF,
    };
    match mode {
        REGISTER_LOW =>
            match reg_m(reg) {
                Xreg => cpu.X[7 .. 0] = add_and_flags(cpu.X[7 .. 0], b, 0b0),
                Yreg => cpu.Y[7 .. 0] = add_and_flags(cpu.Y[7 .. 0], b, 0b0),
                Ureg => cpu.U[7 .. 0] = add_and_flags(cpu.U[7 .. 0], b, 0b0),
                Vreg => cpu.V[7 .. 0] = add_and_flags(cpu.V[7 .. 0], b, 0b0),
            },
        REGISTER_HIGH => {
            match reg_m(reg) {
                Xreg => cpu.X[15 .. 8] = add_and_flags(cpu.X[15 .. 8], b, 0b0),
                Yreg => cpu.Y[15 .. 8] = add_and_flags(cpu.Y[15 .. 8], b, 0b0),
                Ureg => cpu.U[15 .. 8] = add_and_flags(cpu.U[15 .. 8], b, 0b0),
                Vreg => cpu.V[15 .. 8] = add_and_flags(cpu.V[15 .. 8], b, 0b0),
            };
            cycle = 9;
        },
        REGISTER_16BITS =>
            match reg_m(reg) {
                Xreg => cpu.X = match direction {INC => add16(cpu.X, 0x01), DEC => sub16(cpu.X, 0x01),},
                Yreg => cpu.Y = match direction {INC => add16(cpu.Y, 0x01), DEC => sub16(cpu.Y, 0x01),},
                Ureg => cpu.U = match direction {INC => add16(cpu.U, 0x01), DEC => sub16(cpu.U, 0x01),},
                Vreg => cpu.V = match direction {INC => add16(cpu.V, 0x01), DEC => sub16(cpu.V, 0x01),},
            },
        REGISTER_A =>
            cpu.A = add_and_flags(cpu.A, b, 0b0),
    };
    cpu.PC = cpu.PC + 1;
    return cycle;
}
function clause asm(INC_DEC(direction, mode, reg)) = {
    match mode {
        REGISTER_LOW => {
            asm_mnemonic(op_s(direction)); asm_register_low(reg_m(reg));
        },
        REGISTER_HIGH => {
            asm_mnemonic(op_s(direction)); asm_register_high(reg_m(reg));
        },
        REGISTER_16BITS => {
            asm_mnemonic(op_s(direction)); asm_register(reg_m(reg));
        },
        REGISTER_A => {
            asm_mnemonic(op_s(direction)); asm_register_aux(Areg);
        },
    };
}

union clause ast = DRL : ME_e
function clause decode 0b1101 @ 0b0111 = Some(DRL(ME0))
function clause decode_FD 0b1101 @ 0b0111 = Some(DRL(ME1))
function clause execute(DRL(me)) = {
    let data : bits(8) = operand_read(me, INDIRECT, 0b00);
    result_write(me, INDIRECT, 0b00, data[3..0] @ cpu.A[7..4]);
    cpu.A = data;
    cpu.PC = cpu.PC + 1;
    return 12 + ME_count_m(me);
}
function clause asm(DRL(me)) = {
    asm_mnemonic("DRL"); asm_me(me); asm_indirect(Xreg);
}

union clause ast = DRR : ME_e
function clause decode 0b1101 @ 0b0011 = Some(DRR(ME0))
function clause decode_FD 0b1101 @ 0b0011 = Some(DRR(ME1))
function clause execute(DRR(me)) = {
    let mem : bits(8) = operand_read(me, INDIRECT, 0b00);
    result_write(me, INDIRECT, 0b00, cpu.A[3..0] @ mem[7..4]);
    cpu.A = mem;
    cpu.PC = cpu.PC + 1;
    return 12 + ME_count_m(me);
}
function clause asm(DRR(me)) = {
    asm_mnemonic("DRR"); asm_me(me); asm_indirect(Xreg);
}

/*
 AEX |       | F1
*/
union clause ast = AEX : unit
function clause decode 0b1111 @ 0b0001 = Some(AEX())
function clause execute(AEX()) = {
    cpu.A = cpu.A[3..0] @ cpu.A[7..4];
    cpu.PC = cpu.PC + 1;
    return 6;
}
function clause asm(AEX()) = {
    asm_mnemonic("AEX");
}

/*
 ADC | XL    | 02
 ADC | YL    | 12
 ADC | UL    | 22
*adc | vl    | 32
 ADC | XH    | 82
 ADC | YH    | 92
 ADC | UH    | A2
*adc | vh    | B2
 ADC | (X)   | 03
 ADC | (Y)   | 13
 ADC | (U)   | 23
*adc | (V)   | 33
 ADC | (ab)  | A3 a b
*adc | i     | B3 i
 ADC | #(X)  | FD 03
 ADC | #(Y)  | FD 13
 ADC | #(U)  | FD 23
*adc | #(v)  | FD 33
 ADC | #(ab) | FD A3 a b
*/
union clause ast = ADC_SBC : (ME_e, op_e, mode_e, bits(2))
function clause decode 0b00 @ reg : bits(2) @ 0b0010 = Some(ADC_SBC(ME0, ADC, REGISTER_LOW, reg))
function clause decode 0b10 @ reg : bits(2) @ 0b0010 = Some(ADC_SBC(ME0, ADC, REGISTER_HIGH, reg))
function clause decode 0b00 @ reg : bits(2) @ 0b0011 = Some(ADC_SBC(ME0, ADC, INDIRECT, reg))
function clause decode 0b1010 @ 0b0011 = Some(ADC_SBC(ME0, ADC, ABSOLUTE, 0b00))
function clause decode 0b1011 @ 0b0011 = Some(ADC_SBC(ME0, ADC, IMMEDIATE, 0b00))
function clause decode_FD 0b00 @ reg : bits(2) @ 0b0011 = Some(ADC_SBC(ME1, ADC, INDIRECT, reg))
function clause decode_FD 0b1010 @ 0b0011 = Some(ADC_SBC(ME1, ADC, ABSOLUTE, 0b00))
function clause decode 0b00 @ reg : bits(2) @ 0b0000 = Some(ADC_SBC(ME0, SBC, REGISTER_LOW, reg))
function clause decode 0b10 @ reg : bits(2) @ 0b0000 = Some(ADC_SBC(ME0, SBC, REGISTER_HIGH, reg))
function clause decode 0b00 @ reg : bits(2) @ 0b0001 = Some(ADC_SBC(ME0, SBC, INDIRECT, reg))
function clause decode 0b1010 @ 0b0001 = Some(ADC_SBC(ME0, SBC, ABSOLUTE, 0b00))
function clause decode 0b1011 @ 0b0001 = Some(ADC_SBC(ME0, SBC, IMMEDIATE, 0b00))
function clause decode_FD 0b00 @ reg : bits(2) @ 0b0001 = Some(ADC_SBC(ME1, SBC, INDIRECT, reg))
function clause decode_FD 0b1010 @ 0b0001 = Some(ADC_SBC(ME1, SBC, ABSOLUTE, 0b00))
function clause execute(ADC_SBC(me, direction, mode, reg)) = {
    let ope : bits(8) = operand_read(me, mode, reg);
    match direction {
        ADC => cpu.A = add_and_flags(cpu.A, ope, cpu.T[C]),
        SBC => cpu.A = sub_and_flags(cpu.A, ope, cpu.T[C]),
    };
    cpu.PC = cpu.PC + 1;
    return 6 + ME_count_m(me) + mode_count_m(mode);
}
function clause asm(ADC_SBC(me, direction, mode, reg)) = {
    match mode {
        REGISTER_LOW => {
            asm_mnemonic(op_s(direction)); asm_register_low(reg_m(reg));
        },
        REGISTER_HIGH => {
            asm_mnemonic(op_s(direction)); asm_register_high(reg_m(reg));
        },
        INDIRECT => {
            asm_mnemonic(op_s(direction)); asm_me(me); asm_indirect(reg_m(reg));
        },
        ABSOLUTE => {
            asm_mnemonic(op_s(direction)); asm_me(me); asm_absolute(1);
        },
        IMMEDIATE => {
            if log_use_new_mnemonic then {
                match direction {
                    ADC => asm_mnemonic("adc"),
                    SBC => asm_mnemonic("sbc"),
                };
            } else {
                match direction {
                    ADC => asm_mnemonic("ADI"),
                    SBC => asm_mnemonic("SBI"),
                };
                asm_register_aux(Areg);
            };
            asm_immediate(1);
        },
    };
}

/*
*adi | A     | B3 i
 ADI | (X)   | 4F i
 ADI | (Y)   | 5F i
 ADI | (U)   | 6F i
*adi | (V)   | 7F i
 ADI | (ab)  | EF a b i
 ADI | #(X)  | FD 4F i
 ADI | #(Y)  | FD 5F i
 ADI | #(U)  | FD 6F i
*adi | #(V)  | FD 7F i
 ADI | #(ab) | FD EF a b i
*/
union clause ast = ADI : (ME_e, mode_e, bits(2))
// function clause decode 0b1011 @ 0b0011 = Some(ADI(ME0, IMMEDIATE, 0b00)) // see ADC
function clause decode 0b01 @ reg : bits(2) @ 0b1111 = Some(ADI(ME0, INDIRECT, reg))
function clause decode 0b1110 @ 0b1111 = Some(ADI(ME0, ABSOLUTE, 0b00))
function clause decode_FD 0b01 @ reg : bits(2) @ 0b1111 = Some(ADI(ME1, INDIRECT, reg))
function clause decode_FD 0b1110 @ 0b1111 = Some(ADI(ME1, ABSOLUTE, 0b00))
function clause execute(ADI(me, mode, reg)) = {
    let ope : bits(8) = operand_read(me, mode, reg);
    let i : bits(8) = operand_read(ME0, IMMEDIATE, 0b01);
    // never use carry
    let res : bits(8) = add_and_flags(ope, i, 0b0);
    result_write(me, mode, reg, res);
    cpu.PC = cpu.PC + 1;
    return 12 + ME_count_m(me) + mode_count_m(mode);
}
function clause asm(ADI(me, mode, reg)) = {
    match mode {
        INDIRECT => {
            asm_mnemonic("ADI"); asm_me(me); asm_indirect(reg_m(reg)); asm_immediate(1);
        },
        ABSOLUTE => {
            asm_mnemonic("ADI"); asm_me(me); asm_absolute(1); asm_immediate(3);
        },
    };
}

union clause ast = DCA_DCS : (ME_e, op_e, bits(2))
function clause decode 0b10 @ reg : bits(2) @ 0b1100 = Some(DCA_DCS(ME0, DCA, reg))
function clause decode 0b00 @ reg : bits(2) @ 0b1100 = Some(DCA_DCS(ME0, DCS, reg))
function clause decode_FD 0b10 @ reg : bits(2) @ 0b1100 = Some(DCA_DCS(ME1, DCA, reg))
function clause decode_FD 0b00 @ reg : bits(2) @ 0b1100 = Some(DCA_DCS(ME1, DCS, reg))
function clause execute(DCA_DCS(me, direction, reg)) = {
    let ope : bits(8) = operand_read(me, INDIRECT, reg);
    match direction {
        DCA => decimaladd_and_flags(cpu.A + 0x66, ope, cpu.T[C]),
        DCS => decimalsub_and_flags(cpu.A, ope, cpu.T[C]),
    };
    cpu.PC = cpu.PC + 1;
    return 13 + ME_count_m(me);
}
function clause asm(DCA_DCS(me, direction, reg)) = {
    asm_mnemonic(op_s(direction)); asm_me(me); asm_indirect(reg_m(reg));
}

/*
 ADR | X     | FD CA
 ADR | Y     | FD DA
 ADR | U     | FD EA
*adr | V     | FD FA
*/
union clause ast = ADR : bits(2)
function clause decode_FD 0b11 @ reg : bits(2) @ 0b1010 = Some(ADR(reg))
function clause execute(ADR(reg)) = {
    let t : flags_b = cpu.T; // save T register
    match reg_m(reg) {
        Xreg => {
            cpu.X[7..0] = add_and_flags(cpu.X[7 .. 0], cpu.A, 0b0);
            cpu.X[15..8] = cpu.X[15..8] + (0b0000000 @ cpu.T[C]);
        },
        Yreg => {
            cpu.Y[7..0] = add_and_flags(cpu.Y[7 .. 0], cpu.A, 0b0);
            cpu.Y[15..8] = cpu.Y[15..8] + (0b0000000 @ cpu.T[C]);
        },
        Ureg => {
            cpu.U[7..0] = add_and_flags(cpu.U[7 .. 0], cpu.A, 0b0);
            cpu.U[15..8] = cpu.U[15..8] + (0b0000000 @ cpu.T[C]);
        },
        Vreg => {
            cpu.V[7..0] = add_and_flags(cpu.V[7 .. 0], cpu.A, 0b0);
            cpu.V[15..8] = cpu.V[15..8] + (0b0000000 @ cpu.T[C]);
        },
    };
    cpu.T = t; // restore T register
    cpu.PC = cpu.PC + 1;
    return 11;
}
function clause asm(ADR(reg)) = {
    asm_mnemonic("ADR"); asm_register(reg_m(reg));
}

/*
 LDS |       | AA
*/
union clause ast = LDS : unit
function clause decode 0xAA = Some(LDS())
function clause execute(LDS()) = {
    cpu.S = inst_read(1) @ inst_read(2);
    cpu.PC = cpu.PC + 2;
    cpu.PC = cpu.PC + 1;
    return 12;
}
function clause asm(LDS()) = {
    if log_use_new_mnemonic then {
        asm_mnemonic("lds"); asm_address(1);
    } else {
        asm_mnemonic("LDI"); asm_register_aux(Sreg); asm_address(1);
    };
}

/*
 SEC |       | FB
*/
union clause ast = SEC : unit
function clause decode 0xFB = Some(SEC())
function clause execute(SEC()) = {
    set_C();
    cpu.PC = cpu.PC + 1;
    return 4;
}
function clause asm(SEC()) = {
    asm_mnemonic("SEC");
}

/*
 REC |       | F9
*/
union clause ast = REC : unit
function clause decode 0xF9 = Some(REC())
function clause execute(REC()) = {
    reset_C();
    cpu.PC = cpu.PC + 1;
    return 4;
}
function clause asm(REC()) = {
    asm_mnemonic("REC");
}

/*
 SIE |       | FD 81
*/
union clause ast = SIE : unit
function clause decode_FD 0x81 = Some(SIE())
function clause execute(SIE()) = {
    set_IE();
    cpu.PC = cpu.PC + 1;
    return 8;
}
function clause asm(SIE()) = {
    asm_mnemonic("SIE");
}

/*
 RIE |       | FD BE
*/
union clause ast = RIE : unit
function clause decode_FD 0xBE = Some(RIE())
function clause execute(RIE()) = {
    reset_IE();
    cpu.PC = cpu.PC + 1;
    return 8;
}
function clause asm(RIE()) = {
    asm_mnemonic("RIE");
}

/*
 AM0 |       | FD CE
*/
union clause ast = AM0 : unit
function clause decode_FD 0xCE = Some(AM0())
function clause execute(AM0()) = {
    cpu.TM = 0b0 @ cpu.A;
    cpu.PC = cpu.PC + 1;
    return 9;
}
function clause asm(AM0()) = {
    asm_mnemonic("AM0");
}

/*
 AM1 |       | FD DE
*/
union clause ast = AM1 : unit
function clause decode_FD 0xDE = Some(AM1())
function clause execute(AM1()) = {
    cpu.TM = 0b1 @ cpu.A;
    cpu.PC = cpu.PC + 1;
    return 9;
}
function clause asm(AM1()) = {
    asm_mnemonic("AM1");
}

/*
 CDV |       | FD 8E
*/
union clause ast = CDV : unit
function clause decode_FD 0x8E = Some(CDV())
function clause execute(CDV()) = {
    cpu.PC = cpu.PC + 1;
    return 8;
}
function clause asm(CDV()) = {
    asm_mnemonic("CDV");
}

/*
 ATP |       | FD CC
*/
union clause ast = ATP : unit
function clause decode_FD 0xCC = Some(ATP())
function clause execute(ATP()) = {
    cpu.PC = cpu.PC + 1;
    return 9;
}
function clause asm(ATP()) = {
    asm_mnemonic("ATP");
}

/*
 ATT |       | FD EC
*/
union clause ast = ATT : unit
function clause decode_FD 0xEC = Some(ATT())
function clause execute(ATT()) = {
    set_H(cpu.A[4]);
    set_V(cpu.A[3]);
    set_Z(cpu.A[2]);
    set_IE(cpu.A[1]);
    set_C(cpu.A[0]);
    cpu.PC = cpu.PC + 1;
    return 9;
}
function clause asm(ATT()) = {
    asm_mnemonic("ATT");
}

/*
 TTA |       | FD AA
*/
union clause ast = TTA : unit
function clause decode_FD 0xAA = Some(TTA())
function clause execute(TTA()) = {
    cpu.A = flags_to_bits(cpu.T);
    check_Z(cpu.A);
    cpu.PC = cpu.PC + 1;
    return 9;
}
function clause asm(TTA()) = {
    asm_mnemonic("TTA");
}

union clause ast = SDP : unit
function clause decode_FD 0xC1 = Some(SDP())
function clause execute(SDP()) = {
    cpu.DISP = 0b1;
    cpu.PC = cpu.PC + 1;
    return 8;
}
function clause asm(SDP()) = {
    asm_mnemonic("SDP");
}

union clause ast = RDP : unit
function clause decode_FD 0xC0 = Some(RDP())
function clause execute(RDP()) = {
    cpu.DISP = 0b0;
    cpu.PC = cpu.PC + 1;
    return 8;
}
function clause asm(RDP()) = {
    asm_mnemonic("RDP");
}

union clause ast = ITA : unit
function clause decode_FD 0xBA = Some(ITA())
function clause execute(ITA()) = {
    // With LOG_LEVEL_ALL, the IN port comes from the PockEmul trace.
    if log_level_all == false then {
        IN_port_read();
    };
    cpu.A = cpu.IN;
    check_Z(cpu.A);
    cpu.PC = cpu.PC + 1;
    return 9;
}
function clause asm(ITA()) = {
    asm_mnemonic("ITA");
}

union clause ast = SPU : unit
function clause decode 0xE1 = Some(SPU())
function clause execute(SPU()) = {
    cpu.PU = 0b1;
    cpu.PC = cpu.PC + 1;
    return 4;
}
function clause asm(SPU()) = {
    asm_mnemonic("SPU");
}

union clause ast = RPU : unit
function clause decode 0xE3 = Some(RPU())
function clause execute(RPU()) = {
    cpu.PU = 0b0;
    cpu.PC = cpu.PC + 1;
    return 4;
}
function clause asm(RPU()) = {
    asm_mnemonic("RPU");
}

union clause ast = SPV : unit
function clause decode 0xA8 = Some(SPV())
function clause execute(SPV()) = {
    cpu.PV = 0b1;
    cpu.PC = cpu.PC + 1;
    return 4;
}
function clause asm(SPV()) = {
    asm_mnemonic("SPV");
}

union clause ast = RPV : unit
function clause decode 0xB8 = Some(RPV())
function clause execute(RPV()) = {
    cpu.PV = 0b0;
    cpu.PC = cpu.PC + 1;
    return 4;
}
function clause asm(RPV()) = {
    asm_mnemonic("RPV");
}

// union clause ast = INVALID : (ME_e, bits(8))
function clause decode code = Some(INVALID(ME0, code))
function clause decode_FD code = Some(INVALID(ME1, code))
function clause execute(INVALID(code)) = {
    cpu.PC = cpu.PC + 1;
    return 0;  // can be treaten as fatal or nop
}
function clause asm(INVALID(me, code)) = {
    asm_mnemonic("INV");
}

function clause decode _ = None()
function clause decode_FD _ = None()

end ast
end decode
end decode_FD
