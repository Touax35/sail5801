# Test plan

This file lists the test cases to write for the LH5801 Sail model. The status column shows what exists. `test/README.md` gives the test format.

## Status

| Status | Meaning |
|---|---|
| Done | The file exists and is a template for the group. |
| To do | The runner supports these cases now. |
| Runner | The runner needs an extension first. See "Runner extensions". |

## 1. Instruction tests (`cases/*.lht`)

One file for each instruction group. The groups follow the files in `doc/`. For each instruction, write one case for each addressing mode and one case for each flag that can change.

| File | Instructions | Cases to write | Status |
|---|---|---|---|
| `load.lht` | `LDI A` | Value, Z set, Z reset, other flags kept | Done |
| `adc.lht` | `ADC` | Carry in, carry out, zero, half carry, signed overflow in both directions, modes RL, RH, (R), (ab), #(R) | Done |
| `stack.lht` | `PSH`, `POP`, `SJP`, `RTN` | Byte order on the stack, S before and after, Z on `POP A` | Done |
| `branch.lht` | `BCS`, `BCR` | Taken forward, taken backward, not taken, cycle counts | Done |
| `adc.lht` (extend) | `ADC` | `#(ab)`, registers Y and U, the V register | To do |
| `sbc.lht` | `SBC`, `SBI` | Borrow in and out (C is the inverse of borrow), zero, half carry, overflow, each mode | To do |
| `adi.lht` | `ADI A`, `ADI (R)`, `ADI (ab)`, ME1 forms | Result in memory, carry in for each form, flags | To do |
| `decimal.lht` | `DCA`, `DCS` | 09+01=10, 99+01=00 with carry, digit borrow, invalid BCD input | To do |
| `logic.lht` | `AND`, `ORA`, `XOR`, `ANI`, `ORI`, `EAI` | Z set and reset, C, H and V unchanged, result in memory for `ANI`/`ORI` on (R) and (ab) | To do |
| `compare.lht` | `CPA`, `CPI`, `BIT`, `BII`, `CIN` | Equal, greater, less, A unchanged, X increment for `CIN` | To do |
| `incdec.lht` | `INC`, `DEC` on A, RL, RH, R | Wrap FF→00 and 00→FF, 16-bit wrap, flags only for the 8-bit forms | To do |
| `load.lht` (extend) | `LDA`, `STA`, `LDE`, `LIN`, `SDE`, `SIN`, `LDI R`, `LDI S`, `LDX`, `STX` | Each mode, pointer increment and decrement, Z only where the manual gives it | To do |
| `block.lht` | `TIN` | Copy one byte, increment X and Y | To do |
| `shift.lht` | `SHL`, `SHR`, `ROL`, `ROR`, `DRL`, `DRR`, `AEX` | Bit shifted into C, carry rotated in, digit rotation through memory, flags | To do |
| `branch.lht` (extend) | `BCH`, `BHS`, `BHR`, `BZS`, `BZR`, `BVS`, `BVR`, `LOP`, `JMP` | Each condition in both states, `LOP` count down to 00 and past 00, page crossing | To do |
| `vector.lht` | `VEJ`, `VMJ`, `VCS`, `VCR`, `VHS`, `VHR`, `VZS`, `VZR`, `VVS` | Vector read from FFxx, return address on the stack, Z reset, condition false | To do |
| `stack.lht` (extend) | `PSH`/`POP` for Y, U and V, `RTI`, `ADR`, `ATT`, `TTA` | T restored by `RTI`, 16-bit carry in `ADR` | To do |
| `control.lht` | `SEC`, `REC`, `SIE`, `RIE`, `SPU`, `RPU`, `SPV`, `RPV`, `SDP`, `RDP`, `AM0`, `AM1`, `ITA`, `ATP`, `CDV`, `NOP` | One flip-flop changes and nothing else, TM bit 8 for `AM0` and `AM1`, `ITA` reads IN and sets Z | To do |
| `illegal.lht` | Opcodes that are not instructions | The step returns 0 cycles (`expect cycles=0`), for the plain opcodes and the FD opcodes | To do |
| `cycles.lht` | All instructions | One case for each line of the timing table of the manual, ME1 penalty included | To do |

The cycle counts in the four files that exist come from memory of the manual. Make sure that they agree with the timing table when you write `cycles.lht`.

## 2. Known defects to record as `xfail`

The model does not do these functions. Write the correct expectation with an `xfail` line, so that the defect is visible and the test turns on when the function is added.

| File | Case | Status |
|---|---|---|
| `halt.lht` | `HLT` stops the CPU until an interrupt | Runner (halt state is not visible) |
| `halt.lht` | `OFF` resets the BF flip-flop | Runner |
| `timer.lht` | TM counts after `AM0` and `AM1` | To do |
| `timer.lht` | Timer overflow sets the interrupt request | To do |
| `interrupt.lht` | Maskable interrupt: taken when IE=1, not taken when IE=0, vector FFF8 | To do |
| `interrupt.lht` | Non-maskable interrupt, vector FFFC | To do |
| `interrupt.lht` | Timer interrupt pushes T and PC, resets IE, vector FFFA | To do (the model does this one) |
| `interrupt.lht` | Interrupt between two instructions | Runner (register change between steps) |

## 3. Decoder test against the ISA files

`make list` prints one CSV line for each opcode, and `ISA/*.csv` are the reference files. A test must build the list program without SDL, run it, and compare the output with the four CSV files. This test finds an opcode that is decoded as the wrong instruction.

Status: to do. It needs a second small `main` in `test/runner/` and make variables for the two switches (`V_REGISTER`, `log_use_new_mnemonic`) that are edited by hand today.

## 4. PC-1500 bus tests

These cases test `chip_select` and `decode_region` in `cpu_bus.sail`:

- RAM at 4000–47FF and 7800–7BFF is read and written.
- A write to the ROM at C000–FFFF is ignored.
- An address with no device reads FF.
- The display area at 7600–77FF is mirrored.
- The LH5810 registers are at F000–F00F in ME1.

Status: runner. The runner needs a `bus pc1500` line that turns the flat memory off.

## 5. Trace comparison with PockEmul

The model can compare each instruction with a reference trace (`LOG_LEVEL_ALL`). Commit a short trace of the ROM start, and run the comparison in `make test`.

Status: to do. It needs a reference trace file and a ROM that can be distributed.

## 6. Build test

Build each variant and fail on a compiler error: the emulator, the list program, the log variant and the test runner. Later, fail on a Sail warning also.

Status: to do. One make target, used by the CI.

## Runner extensions

| Extension | Needed for |
|---|---|
| `set NAME=VALUE` between two `step` lines | An interrupt that arrives in the middle of a program |
| `bus pc1500` | The address decoder and the LH5810 |
| `expect halted` and a halt state in `lh5801_model.h` | `HLT` and `OFF` |
| `expect illegal` | Clearer illegal-opcode tests than `cycles=0` |
| Display and IN port hooks with `expect display` | LCD writes and keyboard reads |

## Order of work

1. `control.lht`, `incdec.lht`, `logic.lht` and `compare.lht`. They are short and cover many opcodes.
2. `sbc.lht`, `adi.lht`, `decimal.lht` and `shift.lht`. The flag rules are the most probable place for defects.
3. The remaining instruction files and `cycles.lht`.
4. The decoder test against the ISA files.
5. The `xfail` cases, then the runner extensions.
