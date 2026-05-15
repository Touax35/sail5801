// LDA (LoaD Acc)
// The contents of the RL register, RH register, or the internal memory are transferred to the accumulator.
// Only the flag Z changes.
// Format
//   LDA RL
//   LDA RH
//   LDA (Rreg)
//   LDA #(Rreg)
//   LDA (ab)
//   LDA #(ab)
// Operation
//   [Operand] - A → Flag Z
//      1 : when [operand] = 00H
//      0 : when [operand] # O0H

// LDE (Load and DEcrement)
// The contents of the external memory (R register) are transferred to the accumulator, then "1" is decremented from R register
// Format
//   LDE Rreg
// Operation
//   (Reg) → A
//   Rreg - 1 → Rreg
//     Flag Z
//       1: when (Reg) = 00H
//       O: when (Reg) # 00H

// LIN (Load and INcrement)
// The contents of the external memory (R register) are transferred to the accumulator, then "1" is added to the R register.
// Only the flag Z changes.
// Format
//   LIN Rreg
// Operation
//   (Rreg) → A
//   Rreg + 1 → Rreg
//     Flag Z
//     1: when (Rreg) = 00H
//     0: when (Rreg) # 00L

// LDI (LoaD Immediate)
// The immediate data is loaded in the accumulator, RL register, RH register, or stack pointer S.
// The flag Z changes when transfer is done to the accumulator and no flag change occurs in otherwise case.
// Two bytes of the immediate value are transferred in the case of the stack pointer.
// 1/
// Format
//   LDI A,i
// Operation
//   i → A
//     Flag Z
//     1: when i = 00H
//     0: when i # 00H
// 2/
// Format
//   LDI RL,i
//   LDI RH,i
// Operation
//   i → RI
//   i → RH (No flag changes)
// 3/
// Format
//   LDI S,i,j
// Operation
//   i → SH
//   j → SL (No flag changes)  

// LDX (LoaD Xreg)
// The contents of the R register, stack pointer, or program counter are transferred to the X register.
// No change takes place in flags.
// Format
//   IDX Rreg
//   IDX S
//   IDX P
// Operation
//   [Operand] → Xreg

// STA (STore Acc)
// The contents of the accumulator are transferred to the RL register, RH register, or the external memory.
// No change takes place in flags.
// Format
//   STA RL
//   STA RH
//   STA (Rreg)
//   STA #(Rreg)
//   STA (ab)
//   STA #(ab)
// Operation
//   A → [operand]

// SDE (Store and DEcrement)
// The contents of the accumulator are transferred to the external memory (Rreg), then "1" is decremented from Rreg.
// No change takes place in flags.
// Format
//   SDE Rreg
// Operation
//   A → (Rreg)
//   Rreg - 1 → Rreg

// SIN (Store and INcrement)
// The contents of the accumulator are transferred to the external memory (Rreg), then "1" is incremented to Rreg.
// No change takes place in flags.
// Operation
//   SIN Rreg
// Format
//   A → (Rreg)
//   Reg + 1 → Rreg

// STX (STore Xreg)
// The contents of Xreg are transferred to the R register, stack pointer, or program counter.
// No change takes place in flags.
// Format
//   STX Rreg
//   STX S
//   STX P
// Operation
//   Xreg → [operand]

// PSH (PuSH)
// The contents of the accumulator or R register are stacked in the memory specified by the stack pointer.
// In the case of the accumulator, the stack pointer is decremented by one. In the case of the R register, the stack pointer is decremented by two.
// 1/
// Format
//   PSH A
// Operation
//   A → (S)
//   S - 1 → S
// 2/
// Format
//   PSH Rreg
// Operation
//   RL → (S)
//   S - 1 → S
//   RH → (S)
//   S - 1 → S

// POP (POP)
// The contents of the stack pointer transferred by the PSH instruction are returned to the acumulator or the R register.
// In the case of the accumulator, the stack pointer is added by one. In the case of the R register, the stack pointer is added by two.
// 1/
// Format
//   POP A
// Operation
//   S + 1 → S
//   (S) → A
//     Flag Z
//     1: when (S) = 00H
//     0: when (S) # 00H
// 2/
// Format
//   PSH Rreg
// Operation
//   S + 1 → S
//   (S) → RH
//   S + 1 → S
//   (S) → RL (No flag change)

// ATT (Acc To T)
// The contents of the accumulator are transferred to the T register.
// Format
//   ATT
// Operation
//   A → T

// TTA (T To Acc)
// The contents of the T register are transferred to the accumulator.
// The flag Z changes.
// Format
//   TTA
// Operation
//   T → A
//   Flag Z
//   1: when T= 00H
//   0: when T # 00H


