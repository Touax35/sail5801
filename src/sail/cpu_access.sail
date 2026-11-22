/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

// Memory access of the CPU: the board's bus_data and bus_store with a log
// entry, the instruction fetch, the operands and the results.

function bus_read(me, addr) = {
    let data : bits(8) = bus_data(me, addr);
    log_bus_access(me, READ, data);
    data
}

function bus_write(me, addr, data) = {
    log_bus_access(me, WRITE, data);
    bus_store(me, addr, data);
}

function IN_port_read() = {
    // Port A is initialized to 0.
    // Its default direction is input.
    // Bits of DDA (direction register) are set one at a time to configure one bit in output
    // in order to scan each column sequentially.
    let input : bits(8) = IN_port_read_c(in_port_select());
    cpu.IN = input;

    log_bus_access(ME0, INPUT, input);
}

// A byte of the instruction, relative to cpu.PC. Instructions are always
// in ME0. The fetch goes through the address decoder, as a data read
// does, so it sees the same RAM, ROM and open bus, and the banks that PV
// and PU select (CE-158 at 8000H-9FFFH). On the flat bus (uCsim, the
// tests) bus_data reads the memory directly.
function inst_read(d) = {
    let addr : bits(16) = cpu.PC + get_slice_int(16, d, 0);
    let inst = bus_data(ME0, addr);
    log_bus_access(ME0, INSTRUCTION, inst);
    inst
}

function operand_read(me, mode, reg) = {
    var ope : bits(8) = 0x00;
    var r : bits(16) = 0x0000;
    match reg_m(reg) {
        Xreg => r = cpu.X,
        Yreg => r = cpu.Y,
        Ureg => r = cpu.U,
        Vreg => r = cpu.V,
    };
    match mode {
        REGISTER_LOW => ope = r[7 .. 0],
        REGISTER_HIGH => ope = r[15 .. 8],
        INDIRECT  => ope = bus_read(me, r),
        ABSOLUTE => {
            cpu.addr_buf = inst_read(1) @ inst_read(2);
            ope = bus_read(me, cpu.addr_buf);
            cpu.PC = cpu.PC + 2;
        },
        IMMEDIATE => {
            ope = inst_read(1);
            cpu.PC = cpu.PC + 1;
        },
        REGISTER_A => ope = cpu.A,
        REGISTER_16BITS => ope = 0x00,  /* Not used in this context */
    };
    ope
}

function addr_buf_read(mode) = {
    match mode {
        ABSOLUTE => {
            cpu.addr_buf = inst_read(1) @ inst_read(2);
            cpu.PC = cpu.PC + 2;
        },
        _ => {
            // do nothing
            cpu.PC = cpu.PC;
        },
    };
}

function result_write(me, mode, reg, v) = {
    match mode {
        REGISTER_LOW =>
            match reg_m(reg) {
                Xreg => cpu.X[7..0] = v,
                Yreg => cpu.Y[7..0] = v,
                Ureg => cpu.U[7..0] = v,
                Vreg => cpu.V[7..0] = v,
            },
        REGISTER_HIGH =>
            match reg_m(reg) {
                Xreg => cpu.X[15..8] = v,
                Yreg => cpu.Y[15..8] = v,
                Ureg => cpu.U[15..8] = v,
                Vreg => cpu.V[15..8] = v,
            },
        INDIRECT =>
            match reg_m(reg) {
                Xreg => bus_write(me, cpu.X, v),
                Yreg => bus_write(me, cpu.Y, v),
                Ureg => bus_write(me, cpu.U, v),
                Vreg => bus_write(me, cpu.V, v),
            },
        ABSOLUTE => bus_write(me, cpu.addr_buf, v),
        IMMEDIATE => (),  /* Not used in this context */
        REGISTER_A => cpu.A = v,
        REGISTER_16BITS => (),  /* Not used in this context */
    };
}
