/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

bitfield flags_b : bits(8) = {
//    zero : 7 .. 5,
    H  : 4,
    V  : 3,
    Z  : 2,
    IE : 1,
    C  : 0
}
val flags_to_bits : flags_b -> bits(8)
val bits_to_flags : bits(8) -> flags_b

// LH5801 registers
struct cpu_state = {
    PC : bits(16), // Program Counter
    S  : bits(16), // Stack Pointer
    A  : bits(8), // Accumulator
    X  : bits(16), // X register
    Y  : bits(16), // Y register
    U  : bits(16), // U register
    V  : bits(16), // V register
    T  : flags_b, // cpu flags
    TM : bits(9), // Timer
    IN : bits(8), // input
    PU : bits(1), // General purpose flipflop
    PV : bits(1), // General purpose flipflop
    DISP : bits(1), // LCD on/off control
    IR : bits(4), // interruptions
    addr_buf : bits(16), // address buffer 
}

// Constant and mapping
enum mode_e = REGISTER_LOW | INDIRECT | REGISTER_HIGH | IMMEDIATE | ABSOLUTE | REGISTER_16BITS | REGISTER_A

enum ME_e = ME0 | ME1
mapping ME_m : ME_e <-> bits(1) = {
  ME0 <-> 0b0,
  ME1 <-> 0b1,
}
mapping ME_old_s : ME_e <-> string = {
  ME0 <-> "(",
  ME1 <-> "#(",
}
mapping ME_s : ME_e <-> string = {
  ME0 <-> "",
  ME1 <-> "#",
}
val eq_ME : (ME_e, ME_e) -> bool
function eq_ME(a, b) = {
    if ME_m(a) == ME_m(b) then
        true
    else
        false
}
overload operator == = {eq_ME}

enum reg_e = Xreg | Yreg | Ureg | Vreg
mapping reg_m : reg_e <-> bits(2) = {
  Xreg <-> 0b00,
  Yreg <-> 0b01,
  Ureg <-> 0b10,
  Vreg <-> 0b11,
}
mapping reg_s : reg_e <-> string = {
  Xreg <-> "X",
  Yreg <-> "Y",
  Ureg <-> "U",
  Vreg <-> "V",
}
enum reg_aux_e = Areg | Sreg | Preg
mapping reg_aux_m : reg_aux_e <-> bits(2) = {
  Areg <-> 0b00,
  Preg <-> 0b01, // keep 0b.1 for P and 0b.0 for S
  Sreg <-> 0b10,
}
mapping reg_aux_s : reg_aux_e <-> string = {
  Areg <-> "A",
  Preg <-> "P",
  Sreg <-> "S",
}
enum test_e = CR | CS | HR | HS | VR | VS | ZR | ZS | CH
mapping test_m : test_e <-> bits(4) = {
  CR <-> 0b0000,
  CS <-> 0b0001,
  HR <-> 0b0010,
  HS <-> 0b0011,
  VR <-> 0b0110,
  VS <-> 0b0111,
  ZR <-> 0b0100,
  ZS <-> 0b0101,
  CH <-> 0b1111,
}
mapping test_s : test_e <-> string = {
  CR <-> "CR",
  CS <-> "CS",
  HR <-> "HR",
  HS <-> "HS",
  VR <-> "VR",
  VS <-> "VS",
  ZR <-> "ZR",
  ZS <-> "ZS",
  CH <-> "CH",
}
// enum op_e = INCREMENT | DECREMENT
enum op_e = ADC |  SBC | DCA |  DCS |  INC |  DEC | LIN | LDE | SIN | SDE | AND | ORA | EOR | ANI | ORI | EAI
mapping op_s : op_e <-> string = {
  ADC <-> "ADC",
  SBC <-> "SBC",
  DCA <-> "DCA",
  DCS <-> "DCS",
  INC <-> "INC",
  DEC <-> "DEC",
  LIN <-> "LIN",
  LDE <-> "LDE",
  SIN <-> "SIN",
  SDE <-> "SDE",
  AND <-> "AND",
  ORA <-> "ORA",
  EOR <-> "EOR",
  ANI <-> "ANI",
  ORI <-> "ORI",
  EAI <-> "EAI",
}

register cpu : cpu_state
register expected : cpu_state

val cpu_init : unit -> unit
// H
val check_H : bits(8) -> unit
val _set_H_0b1 : unit -> unit
val _set_H_d : bits(1) -> unit
overload set_H = {_set_H_0b1 , _set_H_d}
val reset_H : unit -> unit
// V
val check_V : bits(1) -> unit
val _set_V_0b1 : unit -> unit
val _set_V_d : bits(1) -> unit
overload set_V = {_set_V_0b1 , _set_V_d}
val reset_V : unit -> unit
// Z
val check_Z : bits(8) -> unit
val _set_Z_0b1 : unit -> unit
val _set_Z_d : bits(1) -> unit
overload set_Z = {_set_Z_0b1 , _set_Z_d}
val reset_Z : unit -> unit
// IE
val _set_IE_0b1 : unit -> unit
val _set_IE_d : bits(1) -> unit
overload set_IE = {_set_IE_0b1 , _set_IE_d}
val reset_IE : unit -> unit

// C
val check_C : bits(1) -> unit
val _set_C_0b1 : unit -> unit
val _set_C_d : bits(1) -> unit
overload set_C = {_set_C_0b1 , _set_C_d}
val reset_C : unit -> unit

// LH5810 registers
struct lh5810_state = {
    G : bits(8), // G register
    MSK : bits(8), // MSK register
    IF : bits(8), // IF register
    DDA : bits(8), // DDA register
    DDB : bits(8), // DDB register
    OPA : bits(8), // OPA register
    OPB : bits(8), // OPB register
    OPC : bits(8), // OPC register
    F : bits(8), // F register
    PB7 : bits(1), // level of the PB7 input pin (the ON key on the PC-1500)
    INT : bits(1), // INT output, active high here: OR of (IF & MSK)
}

register pc1500_io : lh5810_state

// mappings used to count cycles
mapping ME_count_m : ME_e <-> int = {
  ME0 <-> 0,
  ME1 <-> 4,
}
mapping mode_count_m : mode_e <-> int = {
  REGISTER_LOW <-> 0,
  REGISTER_HIGH <-> 0,
  INDIRECT <-> 1,
  IMMEDIATE <-> 1,
  ABSOLUTE <-> 7,
  REGISTER_16BITS <-> 0,
  REGISTER_A <-> 0,
}
mapping branch_count_m : bits(2) <-> int = {
  0b10 <-> 2, // cond=1 dir=0
  0b11 <-> 3, // cond=1 dir=1
  0b00 <-> 0, // cond=0
  0b01 <-> 0, // cond=0
}
