# Test plan

SPDX-License-Identifier: GPL-3.0-or-later
Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)

This file gives what the tests cover and what they do not cover. `test/README.md` gives the test format.

## Configurations

| Configuration | Options | Directories |
|---|---|---|
| Strict | none | `cases/`, `cases-strict/` |
| V register | `V_REGISTER=1` | `cases/`, `cases-v/` |

`make test` runs the two configurations and the instruction table check.

The session tests (`make test-ce150`, `make test-ce150-cassette`, `make test-microsd`) cover the PC-1500 board and some devices. See `README.md`.

## Covered

- Each instruction of the manual has a case, with the exceptions in "Not covered". For the instructions with many addressing forms, the cases do not use each register with each form: the X form has the flag cases, and the Y, U, `(ab)` and ME1 forms have one case each or less.
- The decoder gives the committed instruction tables, strict and `V_REGISTER=1` (`make isa-check`). This check covers each of the 512 opcodes.
- In the strict model, the opcodes that `V_REGISTER=1` adds are illegal: the V register instructions, `SIN`/`SDE`/`LIN`/`LDE` on ME1, and `VEJ` F8 to FE.
- With `V_REGISTER=1`, each of these opcodes has a case.
- The timer: one step each 64 CPU cycles, the polynomial sequence, IR1 at 1FF, and the end of `HLT` (`timer.lht`).

## Not covered

| Subject | Reason |
|---|---|
| Cycle counts | The timing table of the manual is not in `doc/`. Only some cases of `load.lht`, `adc.lht`, `stack.lht`, `branch.lht`, `control.lht`, `interrupt.lht` and `timer.lht` have cycle counts, and nobody compared those counts with the manual. The illegal opcodes are checked for 0 cycles. |
| H and V after `ROL`, `ROR`, `SHL`, `SHR` | `doc/05` gives no rule. The cases use data for which the model gives H=0 and V=0. |
| Flags after `ADR` | `doc/01` says "may change" and "not impacted" (contradictory). The model keeps the flags. |
| The low digit of A after `DRL` | The text in `doc/05` is not clear. |
| `LDX P` | The manual does not say which value of the program counter goes to X. |
| `ADI` to memory with C=1 | The sentence of the manual (no carry) and its operation line (`+ C`) do not agree. The cases follow the sentence. |
| `HLT` idle cycle count | The manual gives none. The model counts 1 cycle per stopped step. |
| `OFF` | The BF flip-flop is not in the model, so the runner cannot see it. |
| `ATP`, `CDV` | The data bus output and the divider are not visible to the runner. |
| `ITA` with a value other than FF | The runner connects nothing to the IN port. |
| Timer phase after `AM0`/`AM1` | The manual does not say whether loading TM restarts the φF divider. The model keeps the divider running. |
| Interrupts | `interrupt.lht` follows Chapter 2, section 2-3-2, which is not yet in `doc/`. Not tested: a request that arrives during a program, and MI from the LH5810. |
| PC-1500 address decoder, LH5810 | The runner uses a flat memory. Only the session tests use them, and they do not check each address or register. |
| CE-155, CE-158 | No test here. `lhconf` `make sail` uses them. |
| Card faults of the microSD model | The model has none. The VHDL card model has them. |
| PC-1500 emulator (keyboard, mouse, ON/BREAK, ALL RESET, window drawing) | Needs the ROM and a window. Tested by hand only. |
| Trace comparison with PockEmul (`LOG_LEVEL_ALL=1`) | Needs a reference trace and a ROM. |

To close the first lines of this table, add the missing parts of the manual to `doc/`: the status flag rules, the timing table, the figures of the shift instructions, and the interrupt description.

## Runner extensions

| Extension | Needed for |
|---|---|
| A value for the IN port | `ITA` |
| `set NAME=VALUE` between two `step` lines | An interrupt that arrives in the middle of a program |
| `bus pc1500` | The address decoder and the LH5810 |
