

// SJP (Subroutine JumP)
// The contents of the program counter, which show the next program executing address, are stored in the stack pointer, then the control jumps to the subroutine address represented by i and j of the 16-bit immediate data.
// No change takes place in flags.
// Format
//   SJP i,j
// Operation
//   PL → (S)
//   S - 1 → S
//   PH → (S)
//   S - 1 → S
//   i → PH
//   j → PL

// VEJ (VEctor subroutine Jump)
// One step subroutine jump instruction that jumps to the address indicated by the two-byte vector, whose high order address byte is represented by FFH and low order address byte by the operand of the instruction.
// The flag Z is reset.
// There are 28 kinds of VEJ operand within two bytes range of 11000000 (COH) to 11110110 (F6H).
// Therefore, the vector address table contains the address area of FFCOH to FFF6H.
// Format
//   VEJ i
// Operation
//   PL → (S)
//   S - 1 → S
//   PH → (S)
//   S - 1 → S
//   (FF00H+i) → PH
//   (FFOOH+i+1) → PL
// NOTE: i has 28 kinds of VEJ operands.

// VMJ (Vector 2 byte Subroutine Jump)
// Jumps to the address indicated by the two-byte vector address, whose high order address byte is represented by FFH and low order address byte by the immediate data.
// Vector address table contains FF00H thru FFF6H. Immediate value i may take even number of 00H thru F6H.
// Format
//   VMJ i
// Operation
//   PL → (S)
//   PH → (S)
//   S - 1 → S
//   (FF00H+i) → PH
//   (FF0OHI+i+1) → PL

// VCS (Vector subroutine jump if C Set)
// Conditional vector subroutine jump instruction.
// If C=1, it performs the vector subroutine jump, the same as in the VMJ instruction.
// If C=0, the control proceeds to the succeeding program step.
// Format
//   VCS i


// VCR (Vector subroutine jump if C Reset)
// If C=O, it performs the vector subroutine jump, the same as in the VMJ instruction.
// If C=1, the control proceeds to the succeeding program step.
// Format
//   VCR i

// VHS (Vector subroutine jump if H Set)
// If H=1, it performs the vector subroutine jump, the same as in the VMJ instruction.
// If H=0, the control proceeds to the succeeding program step.
// Format
//   VIS i

// VHR (Vector subroutine jump if H Reset)
// If H=0, it performs the vector subroutine jump, the same as in the VMJ instruction.
// If H=1, the control proceeds to the succeeding program stop.
// Format
//   VHR i

// VZS (Vector subroutine jump if Z Set)
// If Z=1, it performs the vector subroutine jump, the same as in the VMJ instruction.
// If Z=0, the control proceeds to the succeeding program step.
// Format
//   VZS i

// VZR (Vector subroutine jump if Z Reset)
// If Z=0, it performs the vector subroutine jump, the same as in the VMJ instruction.
// If Z=1, the control proceeds to the succeeding program step.
// Format
//   VZR i

// VVS (Vector subroutine jump if V Set)
// If V=1, it performs the vector subroutine jump, the same as in the VMJ instruction.
// If V=0, the control proceeds to the succeeding program step.
// Format
//   VVS i


