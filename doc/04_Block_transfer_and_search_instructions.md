// TIN (Transfer and INcrement)
// The contents of the external memory (Xreg) are transferred to the external memory (Yreg), then both Xreg and Yreg are added by one.
// No change takes place in flags.
// Format
//   TIN
// Operation
//   (Xreg) → (Yreg)
//   Xreg + 1 → Xreg
//   Yreg + 1 → Yreg

// CIN (Compare and INcrement)
// The contents of the accumulator are compared with that of the external memory (Xreg), its result is represented by flag states, then Xreg is incremented by one.
// Format
//   CIN
// Operation
//   A - (Xreg) → change in C, H, Z and V
//   Xreg + 1 → Xreg
//   Relation betwen the comparison result (A with Xreg) and flags (C, H, Z, V) is the same as in CPA.


