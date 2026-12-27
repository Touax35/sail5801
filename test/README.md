# Tests for the LH5801 Sail model

SPDX-License-Identifier: GPL-3.0-or-later
Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)

The tests run the Sail model one instruction at a time and compare the complete machine state with the expected state. They need no window, no ROM and no keyboard.

## Run the tests

Run these commands from the root of the repository:

```bash
make test                               # build, then run all tests
make test-config                        # only the cases of the strict model
make test-config V_REGISTER=1           # only the cases of the model with the V register
make test-config TEST_ARGS="-v"         # print each test, not only the failures
make test-config TEST_ARGS="-k adc"     # run only the tests with "adc" in the name
make isa-check                          # only the instruction tables
```

`make test` does four runs:

1. The self-test of the runner. Each case in `selftest/must_fail.lht` has a wrong expectation, and the runner must reject all of them.
2. The strict model (no build option): `cases/` and `cases-strict/`.
3. The model with `V_REGISTER=1`: `cases/` and `cases-v/`.
4. The instruction tables: the decoder must give `ISA/lh5801.csv` (strict) and `ISA/lh5801v.csv` (`V_REGISTER=1`).

The runner exits with one of these statuses:

- 0 when all tests pass
- 1 when a test fails
- 2 when a test file has a syntax error

## Layout

| Path | Contents |
|---|---|
| `runner/lh5801_test.c` | The test runner. |
| `runner/lh5801_list.c` | The `main` of the instruction table program (`make list`). |
| `cases/*.lht` | Instructions of the Sharp manual. These cases must pass with each combination of options. |
| `cases-strict/*.lht` | Opcodes that are instructions only with `V_REGISTER=1`. In the strict model they must be illegal. |
| `cases-v/*.lht` | The instructions that `V_REGISTER=1` adds. Only for `V_REGISTER=1`. |
| `selftest/must_fail.lht` | Cases that the runner must reject. |
| `lh5801-regress.py` | The SDCC regression on uCsim (`make regress`). Not part of `make test`. See below. |
| `ce150_sessions.sh` | BASIC sessions on the CE-150 (`make test-ce150`). |
| `ce150_cassette.sh` | `CSAVE` and `CLOAD` sessions (`make test-ce150-cassette`). |
| `microsd_sessions.py`, `microsd_lib.py` | BASIC sessions on the microSD interface (`make test-microsd`). |
| `TESTPLAN.md` | What the tests cover and what they do not cover. |

The runner links the same files as uCsim: the generated model, `src/ucsim/lh5801_model.c`, `src/ucsim/rts_stub.c` and `src/c/cpu_mem.c`. The build output of each combination of options goes to `build/<options>/`.

## Session tests

These tests run BASIC sessions on the PC-1500 emulator without a window. They need the emulator, so SDL3 and librsvg, and the ROMs in `../lhconf/rom`. They are not part of `make test`. A test that lacks a file or a program prints `SKIP` and succeeds, so read the output.

| Command | What it checks | Needs also |
|---|---|---|
| `make test-microsd` | Directory, load, save, verify, card commands, errors, limits of the card. Each card image is checked with `fsck.fat` | `dosfstools`, `mtools` |
| `make test-ce150` | `LPRINT`, `COLOR`, `GRAPH`, `LINE`, `LF`: the colors and the box of the drawing | `python3` |
| `make test-ce150-cassette` | A program saved to a `.cmt` and a `.wav` file, then loaded | `unzip` and `../www.pc1500.com/hanoi.zip` for one more case |

To run some microSD sessions only, give their names: `test/microsd_sessions.py copy rename`.

## Write a test

A test file is a text file with the extension `.lht`. Add a new file to `cases/`, `cases-strict/` or `cases-v/` and `make test` runs it. No change to the Makefile is necessary.

```
# ADC (X): A + (X) + C -> A
test adc_x_carry_out_and_zero
  reg PC=4000 A=FF X=5000
  mem 4000: 03
  mem 5000: 01
  step
  expect A=00 T.C=1 T.Z=1 T.H=1 T.V=0 PC=4001
end
```

Before the test starts, each register is 0 and each memory byte is 00. All numbers are hexadecimal without a prefix. The step count and the cycle count are decimal.

| Line | Meaning |
|---|---|
| `test NAME` | Starts a test. |
| `xfail REASON` | The test is expected to fail. Use it for a known defect of the model. |
| `reg NAME=VALUE ...` | Sets registers and flags before the run. |
| `mem ADDR: BYTE ...` | Writes bytes to the ME0 memory before the run. |
| `mem1 ADDR: BYTE ...` | Writes bytes to the ME1 memory before the run. |
| `step` or `step N` | Runs 1 instruction or N instructions. |
| `expect NAME=VALUE ...` | Gives the registers and flags that change. |
| `expect cycles=N` | Gives the total cycle count. This check is optional. |
| `expect mem ADDR: BYTE ...` | Gives the ME0 bytes that change. `expect mem1` does the same for ME1. |
| `end` | Ends the test. |
| `# text` | A comment. |

The register names are `PC`, `S`, `X`, `Y`, `U`, `V`, `A`, `T`, `TM`, `IN`, `IR`, `PU`, `PV`, `DISP` and `HALT` (the stop state that `HLT` sets). The flag names are `T.C`, `T.IE`, `T.Z`, `T.V` and `T.H`. A flag name has the prefix `T.` because `V` alone is the V register.

### The comparison is strict

A register, a flag or a memory byte that `expect` does not list must keep its initial value. If the instruction changes something that the test does not list, the test fails. Thus a test also proves that the instruction has no other effect.

The program counter follows the same rule, so each test must give the expected `PC`.

### Where the expected values come from

Take the opcode from `ISA/lh5801.csv`. Take each expected value from the Sharp PC-1500 Technical Reference Manual (transcribed in `doc/`), not from the output of the model. A test that copies the output of the model cannot find a defect.

If the manual does not give a value (for example H and V after a shift), select data for which the question does not occur. Write that in a comment. Do not put a cycle count in a case unless you have it from the timing table of the manual: that table is not in `doc/`.

A case for an extension goes in its own directory. It must say in a comment that the behavior is not from the manual.

### Known defects

If the model is wrong, write the correct expectation and add an `xfail` line with the reason. The test run stays green. When the model is corrected, the runner reports `XPASS` and fails until you remove the `xfail` line.

## Case files

| File | Instructions |
|---|---|
| `cases/load.lht` | `LDI A`. The simplest file: use it as a template. |
| `cases/transfer.lht` | `LDA`, `LDE`, `LIN`, `LDI`, `LDX`, `STA`, `SDE`, `SIN`, `STX`, `TIN` |
| `cases/adc.lht`, `sbc.lht`, `adi.lht` | `ADC`, `SBC`, `SBI`, `ADI` |
| `cases/decimal.lht` | `DCA`, `DCS` |
| `cases/logic.lht` | `AND`, `ORA`, `EOR`, `ANI`, `ORI`, `EAI` |
| `cases/compare.lht` | `CPA`, `CPI`, `CIN`, `BIT`, `BII` |
| `cases/incdec.lht` | `INC`, `DEC` |
| `cases/shift.lht` | `ROL`, `ROR`, `SHL`, `SHR`, `DRL`, `DRR`, `AEX` |
| `cases/branch.lht`, `jump.lht` | `JMP`, `BCH`, the conditional branches, `LOP` |
| `cases/stack.lht`, `subroutine.lht` | `PSH`, `POP`, `SJP`, `RTN`, `RTI`, `VEJ`, `VMJ`, the conditional vector jumps, `ADR` |
| `cases/control.lht` | The flag and flip-flop instructions, `AM0`, `AM1`, `ITA`, `ATT`, `TTA`, `NOP`, `HLT`, `OFF` |
| `cases/interrupt.lht` | Interrupt priority, IE gating, stack frame and vectors |
| `cases/timer.lht` | The timer: one step each 64 cycles, the polynomial sequence, IR1 at 1FF, the end of `HLT` |
| `cases/illegal.lht` | Opcodes that are never instructions |
| `cases-strict/no_extension.lht` | V register opcodes and `VEJ` F8 to FE are illegal in the strict model |
| `cases-strict/no_me1_sin_lin.lht` | `SIN`, `SDE`, `LIN` and `LDE` on ME1 are illegal in the strict model |
| `cases-v/v_register.lht` | The V register instructions |
| `cases-v/me1_sin_lin.lht` | `SIN`, `SDE`, `LIN` and `LDE` on ME1 (`FD 41` to `FD 77`) |
| `cases-v/vej_interrupt_vectors.lht` | `VEJ` F8, FA, FC and FE |

## SDCC regression on uCsim

`make regress` runs `test/lh5801-regress.py --smoke`: 8 cases of SDCC's regression suite, compiled for the LH5801 and run on uCsim's `ucsim_lh5801`. It needs:

- `../ucsim5801`, built in `../ucsim5801/build` (the simulator, or `--ucsim PATH` for another one)
- The SDCC tree with the LH5801 port, built, in `../../CCLH5801` (`LH5801_SDCC_ROOT` for another place)
- Python 3 and GNU make 4 (`gmake`)

`make regress REGRESS_ARGS="--all"` runs the whole suite. `test/lh5801-regress.py --help` lists the options. The report (`lh5801.md`, `lh5801.csv`) is in `build/regression-report/`.

## Limits

- The tests use a flat memory, as uCsim does. They do not test the PC-1500 address decoder or the LH5810.
- The runner cannot change a register between two steps. It cannot raise an interrupt in the middle of a test.

`TESTPLAN.md` lists the runner extensions that remove these limits.
