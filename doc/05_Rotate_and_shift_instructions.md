

// ROL (ROtate Left)
// The accumulator contents are rotated left through the flag C.
// Format
//   ROL
// Operation

// ROR (ROtate Right)
// The accumulator contents are rotated right through the flag C.
// Format
//   ROR
// Operation

// SHL (SHift Left)
// The contents of the accumulator are shifted left.
// Format
//   SHL
// Operation

// SHR (SHift Right)
// The contents of the accumulator are shifted right.
// Format
//   SHR
// Operation

// DRL (Digit Rotate Left)
// Left rotation takes between the accumulator and the external memory (reg) or #(Xreg) in unit of digit (4 bits).
// In other words, the low order 4 bits of the external memory are moved to the high order 4 bits of the external memory, the high order 4 bits of the external memory are moved to the high order 4 bits of the accumulator, the high order 4 bits of the accumulator are moved to the low order 4 bits of the external memory, and the low order 4 bits of the accumulator are moved to the low order 4 bits of the external memory at all times.
// No change takes place in flags.
// Format
//   DRL (Xreg)
//   DRL #(Xreg)
// Operation

// DRR (Digit Rotate Right)
// Right rotation takes between the accumulator and the external memory (Xreg) or #(Xreg) in unit of digit (4 bits).
// In other words, the low order 4 bits of the external memory are moved to the low order 4 bits of the accumulator, the low order 4 bits of the accumulator are moved to the high order 4 bits of the external memory, the high order 4 bits o f the external memory are moved to the low order 4 bits of the external memory, and the high order 4 bits of the external memory are moved to the high order 4 bits of the accumulator memory at all times.
// No change takes place in flags.
// Format
//   DRR (Xreg)
//   DRR #(Xreg)
// Operation

// AEX (EXchange Acc)
// The high order 4 bits of the accumulator are swapped with the low order 4 bits.
// No change takes place in flags.
// Format
//   AEX
// Operation


