

// RTN (ReTurN from subroutine)
// The next instruction will be fetched from the address indicated by the program counter.
// Format
//   RIN
// Operation
//   S + 1→ S
//   (S) → PH
//   S + 1 → S
//   (S) → PL

// RTI (ReTurn from Interrupt)
// The instruction used to return from the interrupt service routine to the main routine.
// After executing the same procedure as in the RTN instruction, then the contents of the T register at the time of interrupt are gotten from the external memorv stack to be transferred to the T register. Flags are also set to their previous states.
// Format
//   RTI
// Operation
//   S + 1 → S
//   (S) → PH
//   S + 1 → S
//   (S) → PL
//   S + 1 → S
//   (S) → T
