
// ADC (ADd with Carry)
// Either the contents of the internal register or external memory are 8-bit added with the accumulator including carry, and its result is stored in the accumulator
// C, H, Z and V may change.
// Format
//   ADC RL
//   ADC RH
//   ADC (Rreg)
//   ADC #(Rreg)
//   ADC (ab)
//   ADC #(ab)
// Operation
//   A + [operand] + C → A


// ADI (ADd Immediate)
// To either the accumulator or the external memory is added the immediate data. In the case of ADI to the accumulator, carry is included in the operation.
// C, H, Z and V may change.
// Format
//   ADI A,i
//   ADI (Rreg),i
//   ADI #(Rreg),i
//   ADI (ab),i
//   ADI #(ab),i
// Operation
//   A + i + C → A
//   [operand] + i + C → [operand]


// DCA (DeCimal Add)
// Decimal addition is carried out between the external memory and the accumulator including carry, and its result is stored in the accumulator.
// C, H, Z and V may change.
// Format
//   DCA (Rreg)
//   DCA #(Rreg)
// Operation
//   1) A + 66H → A
//   2) A + [operand] + C → A (C, H, Z and V may change)
//   3) A + DA → A
// Where DA is used for compensation of decimal number which is dependent on the value of flags C and H in regard to Item 2.
//  C  H  DA
//  0  0  9AH
//  0  1  A0H
//  1  0  FAH
//  1  1  00H


// ADR (ADd Rreg)
// Contents of the accumulator are added to the R register.
// C, H, Z and V may change.
// Format
//   ADR Rreg
// Operation
//   1) RL + A → RL // Flags not impacted
//   2) RH + C → RH


// SBC (SuBtract with Carry)
// The contents of the accumulator are subtracted by the internal register or external memory including nC, and its result is stored in the accumulator.
// This operation may also be expressed in the following manner.
// Complement of the internal register or external memory is obtained first, addition is carried out including carry, then its result is stored in the accumulator
// C, H . Z, and V may change.
// Format
//   SBC RL
//   SBC RH
//   SBC (Rreg)
//   SBC #(Rreg)
//   SBC (ab)
//   SBC #(ab)
// Operation
//   A - [operand] - nC → A (C, H, Z and V may change)
// or
//   A + [operand] + C → A(C, H, Z and V may change)

// SBI (SuBtract Immediate)
// The contents of the accumulator are subtracted by the immediate data including nC.
// C, H, Z and V may change.
// Format
//   SBI Ai
// Operation
//   A - i - nC → A (C, H, Z and V may change.)
// or
//   A + ni +  C → A (C, H, Z and V may change.)


// DCS (DeCimal Subtract)
// The contents of the accumulator are decimal subtracted by the external memory including C, and its result is stored in the accumulator.
// C, H, Z and V may change.
// Format
//   DCS (Rreg)
//   DCS #(Rreg)
// Operation
//   1 ) A + [operand] + C → A (C. H. Z , and V may change.)
//    2) A + DA → A
// Where DA is used for compensation of decimal number which is dependent on the valuc of flags C and H in regard to item i.
//  C  H  DA
//  0  0  9AH
//  0  1  A0H
//  1  0  FAH
//  1  1  00H

// AND
// The contents of the accumulator are ANDed with the value of the external memory and its result is stored in the accumulator.
// Only the flag Z changes.
// Format
//   AND (Rreg)
//   AND #(Rreg)
//   AND (ab)
//   AND #(ab)
// Operation
//   A ^ [operand] → A

// ANI
// The contents of the accumulator or external memory are ANDed with the immediate data, and its result is stored in the accumulator or the external memory.
// Only the flag Z changes.
// Format
//   ANI A,i
//   ANI (Rreg),i
//   ANI #(Rreg),i
//   ANI (ab),i
//   ANI #(ab),i
// Operation
//   [operand] ^ i → [operand]

// ORA (OR Acc)
// The contents of the accumulator are ORed with the value of the external memory, and its result is stored in the accumulator
// Only the flag Z changes.
// Format
//   ORA (Rreg)
//   ORA #(Rreg)
//   ORA (ab)
//   ORA #(ab)
// Operation
//   A v [operand] → A

// ORI (OR Immediate)
// The contents of the accumulator or external memory are ORd with the immediate data, and its result is stored in the accumulator or the external memory.
// Only the flag Z changes.
// Format
//   ORI A,i
//   ORI (Rreg),i
//   ORI #(Rreg),i
//   ORI (ab),i
//   ORI #(ab),i
// Operation
//   [operand] v i → [operand]


// EOR (Exclusive OR)
// The contents of the accumulator are exclusively ORed with the value of the external memory, and its result is stored in the accumultor.
// Only the flag Z changes.
// Format
//   EOR (Rreg)
//   EOR #(Rreg)
//   EOR (ah)
//   EOR #(ab)
// Operation
//   A # [operand] → A (Z changes.)

// EAI (Exclusive or Acc and Immediate)
// The contents of the accumulator are exclusively ORed with the immediate data, and its result is stored in the accumulator.
// Only the flag Z changes
// Format
//   EAI i 
// Operation
//   A # i → A (Z changes.)

// INC (INCrement)
// The value of the accumulator or the register is INCremented by one. In the case of the 8-bit register (A, RL, RH), it makes flags C, V, H and Z changed. In the case of the 16-bit register Rreg no flag change takes place.
// Format
//   INC A
//   INC RL
//   INC RH
//   INC Rreg
// Operation
//   [Operand] + 1 → [operand] (C, V, H, and Z changed.)
//   [Operand] + 1 → [operand]

// DEC (DECrement)
// The value of the accumulator or register is DECremented by one. In the case of the 8-bit register (A, RL, RH) it makes flags C, V, H and Z changed. In the case of the 16-bit register Rreg no flag change takes place.
// Format
//   DEC A
//   DEC RL
//   DEC RH
//   DEC Rreg
// Operation
//   [Operand] - 1 → [operand] (C, V, H, and Z changed.)
//   [Operand] - 1 → [operand]

