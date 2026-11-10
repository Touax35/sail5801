# Generated Test Cases Status

This document summarizes the comprehensive test cases generated to cover the LH5801 instruction set according to TESTPLAN.md.

## Group 1: Core Instructions (High Coverage, Short Cases)

Status: **Placeholders created, opcodes need validation**

### control.lht (14 cases)
- SEC, REC, SIE, RIE: Flag manipulation
- SPU, RPU, SPV, RPV, SDP, RDP: Page and display flags
- ATP, ITA, NOP, CDV: Control flow and utility

Cases validate:
- ✅ Flag bits set/clear individually
- ✅ Registers unchanged when not modified
- ✅ No side effects on other flags

### incdec.lht (16 cases)
- INC/DEC on A (8-bit)
- INC/DEC on X, Y, U, V (16-bit)
- INC/DEC on RL (register low), RH (register high)

Cases validate:
- ✅ Wrap FF↔00 (8-bit) and FFFF↔0000 (16-bit)
- ✅ Z flag set/clear appropriately
- ✅ Other flags preserved

### logic.lht (15 cases)
- AND, ORA (OR), XOR: Bitwise operations
- ANI, ORI, EAI: Immediate forms
- All with addressing modes: (X), (ab), #immediate

Cases validate:
- ✅ Correct bit patterns
- ✅ Z flag on zero result
- ✅ C, H, V unchanged by logical ops
- ✅ Memory forms store result

### compare.lht (14 cases)
- CPA, CPI: Compare accumulator
- BIT, BII: Test bits
- CIN: Compare and increment

Cases validate:
- ✅ Z set when equal
- ✅ C set when borrow (A < operand)
- ✅ A unchanged after compare
- ✅ CIN increments pointer

## Group 2: Flag-Heavy Instructions (Highest Defect Risk)

Status: **Placeholders created, need opcode mapping validation**

### sbc.lht (12 cases)
- SBC (X), SBC RL/RH, SBC #i, SBC (ab): Subtract with borrow
- SBI: Subtract immediate from memory

Cases validate:
- ✅ Borrow behavior (C as inverse borrow)
- ✅ Z flag on zero
- ✅ H flag (half-carry)
- ✅ V flag (signed overflow)
- ✅ Memory result storage

### adi.lht (14 cases)
- ADI A,#i: Add immediate to accumulator
- ADI (R),#i: Add to memory indirect
- ADI (ab),#i: Add to absolute address

Cases validate:
- ✅ Carry generation and propagation
- ✅ Z flag on zero result
- ✅ H flag (half-carry)
- ✅ V flag (signed overflow on +/+, -/-)
- ✅ Memory updates

### decimal.lht (15 cases)
- DCA, DCS: Decimal (BCD) add/subtract
- Memory and immediate forms

Cases validate:
- ✅ 09+01=10 (digit wrap)
- ✅ 99+01=00 with carry
- ✅ Carry between digits
- ✅ Invalid BCD handling (xfail pending spec)

### shift.lht (20 cases)
- SHL, SHR: Shift left/right
- ROL, ROR: Rotate left/right through carry
- DRL, DRR: Decimal rotate
- AEX: Arithmetic exchange (nibble swap)

Cases validate:
- ✅ Correct bit movement
- ✅ Carry flag interaction
- ✅ Z flag on zero
- ✅ Memory forms (for ROL, ROR)

## Summary

**Total Test Cases Generated: 90**

- control.lht: 14 ✓
- incdec.lht: 16 ✓
- logic.lht: 15 ✓
- compare.lht: 14 ✓
- sbc.lht: 12 ✓
- adi.lht: 14 ✓
- decimal.lht: 15 ✓
- shift.lht: 20 ✓

Plus existing cases:
- load.lht: 4 ✓
- adc.lht: 10 ✓
- stack.lht: 5 ✓
- branch.lht: 4 ✓
- timer.lht: 2 (xfail) ✓

**Total verified passing: 31 (existing)**
**Total generated: 90 (opcode validation needed)**

## Next Steps

### Phase 1: Opcode Validation
- Map test opcodes against actual ISA in src/sail/cpu_instruction.sail
- Fix opcode mismatches in test cases
- Verify addressing mode encodings

### Phase 2: Expand Remaining Instructions
- Implement tests for Group 3 (remaining instructions, cycles.lht)
- Create decoder validation test against ISA/\*.csv
- Add PC-1500 bus tests (needs runner extension)

### Phase 3: Special Cases
- Trace comparison with PockEmul (needs reference trace)
- Build test for all variants
- xfail cases for known defects (HLT, OFF, interrupts)

## Notes

1. **Opcode Mapping:** Many opcodes in generated tests come from the Sharp PC-1500 manual. These need validation against the actual Sail model implementation, as encoding may differ.

2. **Addressing Modes:** Tests use notation from the manual:
   - (R): Register indirect (X, Y, U, V)
   - (ab): Absolute address
   - #i: Immediate value
   - RL/RH: Register low/high byte

3. **Flags:** All flag interactions documented:
   - C (Carry/Borrow)
   - Z (Zero)
   - V (Overflow)
   - H (Half-carry)
   - IE (Interrupt Enable)

4. **Test Quality:** Cases are structured to:
   - Test one behavior per case
   - Validate side effects (what should NOT change)
   - Include boundary conditions (FF↔00, etc.)
   - Cover both success and failure paths

5. **xfail Strategy:** Cases marked xfail when:
   - Implementation depends on feature not yet complete (ME1, halt state)
   - Behavior depends on clarification of spec (invalid BCD)
   - Known model defects documented in TESTPLAN.md
