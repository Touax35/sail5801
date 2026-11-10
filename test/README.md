# Tests for the LH5801 Sail model

The tests run the Sail model one instruction at a time and compare the complete machine state with the expected state. They need no window, no ROM and no keyboard.

## Run the tests

Run these commands from the root of the repository:

```bash
make test                          # build, then run all tests
make test TEST_ARGS="-v"           # print each test, not only the failures
make test TEST_ARGS="-k adc"       # run only the tests with "adc" in the name
```

`make test` does two runs:

1. The self-test of the runner. Each case in `selftest/must_fail.lht` has a wrong expectation, and the runner must reject all of them.
2. The model tests in `cases/*.lht`.

The exit status is 0 when all tests pass, 1 when a test fails, and 2 when a test file has a syntax error.

## Layout

| Path | Contents |
|---|---|
| `runner/lh5801_test.c` | The test runner. |
| `cases/*.lht` | The model tests. `make test` runs each file in this directory. |
| `selftest/must_fail.lht` | Cases that the runner must reject. |
| `TESTPLAN.md` | The list of test cases to write. |

The runner links the same files as uCsim: the generated model, `src/ucsim/lh5801_model.c`, `src/ucsim/rts_stub.c` and `src/c/cpu_mem.c`. The build output goes to `build/test/`.

## Write a test

A test file is a text file with the extension `.lht`. Add a new file to `cases/` and `make test` runs it. No change to the Makefile is necessary.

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

The register names are `PC`, `S`, `X`, `Y`, `U`, `V`, `A`, `T`, `TM`, `IN`, `IR`, `PU`, `PV` and `DISP`. The flag names are `T.C`, `T.IE`, `T.Z`, `T.V` and `T.H`. A flag name has the prefix `T.` because `V` alone is the V register.

### The comparison is strict

A register, a flag or a memory byte that `expect` does not list must keep its initial value. If the instruction changes something that the test does not list, the test fails. Thus a test also proves that the instruction has no other effect.

The program counter follows the same rule, so each test must give the expected `PC`.

### Where the expected values come from

Take each expected value from the Sharp PC-1500 Technical Reference Manual (transcribed in `doc/`), not from the output of the model. A test that copies the output of the model cannot find a defect.

### Known defects

If the model is wrong, write the correct expectation and add an `xfail` line with the reason. The test run stays green. When the model is corrected, the runner reports `XPASS` and fails until you remove the `xfail` line.

## Templates

Each file in `cases/` is a template for one type of test:

| File | Use it as a template for |
|---|---|
| `cases/load.lht` | A simple case with one instruction. |
| `cases/adc.lht` | Flag tests and addressing modes, including ME1. |
| `cases/stack.lht` | Memory writes and cases with more than one instruction. |
| `cases/branch.lht` | Control flow: taken forward, taken backward, not taken. |

## Limits

- The tests use a flat memory, as uCsim does. They do not test the PC-1500 address decoder or the LH5810.
- The runner cannot change a register between two steps. It cannot raise an interrupt in the middle of a test.

`TESTPLAN.md` lists the runner extensions that remove these limits.
