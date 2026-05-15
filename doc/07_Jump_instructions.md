
// JMP (JuMP)
// Jumps to a new program step represented by the scond and third bytes of the immediate data i,j.
// No change takes place in flags.
// Format
//   JMP i,j
// Operation
//   i → PH
//   i → PL

// BCH (BranCH)
// Jumps to a new program step which is indicated by the program counter of which value is added/subtracted by the value of the immediate data i.
// It will be possible to jump within a range of -255<i<255
// No change takes place in flags.
// Format
//   BCH +i
//   BCH -i
// Operation
//   P + i → P
//   P - i → P

// BCS (Branch if C Set)
// Conditional relative address jump.
// When C=1. it jumps to a program step represented by the program counter of which value is added/subtracted with the value of the immediate data.
// If C=0. the control proceeds directly to a next program step without causing jump.
// No change takes place in flags.
// Format
//   BCS +i
//   BCS -i
// Operation
//   C=1: P + i → P, C=0: P not changed,
//   C=1: P - i → P, C=0: P not changed,

// BCR (Branch if C Reset)
// If C=0, it jumps by relative address.
// If C=1, it executes the next program step.
// No change takes place in flags.
// Format
//   BCR +i
//   BCR -i

// BHS (Branch if H Set)
// If H=1, it jumps by relative address.
// If H=0, it executes the next program step.
// No change takes place in flags.
// Format
//   BHS +i
//   BHS -i

// BHR (Branch if H Reset)
// If H=0, it jumps by relative address.
// If H=1, it executes the next program step.
// No change takes place i n flags.
// Format
//   BHR +i
//   BHR -i

// BZS (Branch if Z Set)
// If Z=1, it jumps by relative address.
// If Z=0, it executes the next program step
// No change takes place in flags.
// Format
//   BZS +i
//   BZS -i

// BZR (Branch if Z Reset)
// If Z=0, it jumps by relative address.
// If Z=1, it executes the next program step.
// No change takes place in flags.
// Format
//   BZR +i
//   BZR -i

// BVS (Branch if V Set)
// If V=1, it jumps by relative address.
// IT V=0, it executes the next program step.
// No change takes place in flags.
// Format
//   BVS +i
//   BVS -i

// BVR (Branch if V Reset)
// If V=0, it jumps by relative address.
// If V=1, it executes the next program step.
// No change takes place in flags.
// Format
//   BVR +i
//   BVR -i

// LOP (LOoP)
// If borrow is not produced after subtracting "1" from the UL register, the program counter is subtracted by the immediate data, then it jumps to relative address for next program execution.
// If there is borrow, (UL<0), it proceeds to the succeeding program step.
// No change takes place in flags.
// Format
//   LOP i
// Operation
//   UL - 1 → UL
//   Borrow=0: P -i → P, Borrow=1: To succeeding step

