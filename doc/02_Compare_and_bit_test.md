// CPA (ComPare Acc)
// The contents of the accumulator are compared with register or external memory, and its result is represented by flags C, V, H and Z
// Format
//   CPA RL
//   CPA RH
//   CPA (Rreg)
//   CPA #(Rreg)
//   CPA (ah)
//   CPA #(ab)
// Operation
//   A - [operand] → change in C, V, H and Z
//   A + [operand] + 1 → change in C, V, H and Z
// Comparison    C Z V H
// A > [operand] 1 0 * *
// A = [operand] 1 1 * *
// A < [operand] 0 0 * *
// *: Flags V and H may change according to the condition mentioned in "Status flag", but it has no meaning with the CPA instruction.


// CPI (ComPare Immediate)
// The contents of the accumulator or register are compared with the immediate data, and its result is represented by flags C, V, H and Z.
// Format
//   CPI RL,i
//   CPI RH,i
//   CPI A,i
// Operation
//   [Operand] - i → change in C, V, H, Z
// Comparison    C Z V H
// [operand] > i 1 0 * *
// [operand] = i 1 1 * *
// [operand] < i 0 0 * *
// * : Refer to "CPA instruction".

// BIT (test BIT)
// The accumulator is ANDed with the external memory, and its result is represented by the flag Z.
// Format
//   BIT (Rreg)
//   BIT #(Rreg)
//   BIT (ab)
//   BIT #(ab)
// Operation
//   A ^ [operand] → Z flag change

// BII (test Bit Immediate)
// The contents of the accumulator or the external memory are ANDed with the immediate data, and its result is represented by state of the flag Z.
// Format
//   BII A,i
//   BII (Rreg),i
//   BII #(Rreg),i
//   BII (ab),i
//   BII #(ab),i
// Operation
//   [operand] ^ i → Z flag change


