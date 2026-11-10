# sail-lh5801

A model of the Sharp LH5801 microprocessor, the CPU of the Sharp PC-1500 pocket computer. The model is written in [Sail](https://github.com/rems-project/sail), and the Sail compiler translates it to C.

SPDX-License-Identifier: GPL-3.0-or-later
Copyright (C) 2026 Lionel Tchernatinsky

## Strict model and extensions

With no build option, the model is strictly the LH5801 of the *Sharp pocket computer PC-1500 Technical Reference Manual*. An opcode that the manual does not give is not an instruction: the decoder gives `INV`, and the step returns 0 cycles.

Each extension is off by default. Turn it on with a `make` variable:

| Option | Effect |
|---|---|
| `V_REGISTER=1` | Adds the instructions of a fourth 16-bit register, V. In the opcodes, V has the register number 3, which the manual does not use. |
| `VEJ_ON_INTERRUPT_VECTORS=1` | Decodes F8, FA, FC and FE as `VEJ`. The manual stops `VEJ` at F6. |
| `NEW_MNEMONICS=1` | Changes the disassembly only: the immediate instructions on A get short mnemonics (`ADI A,i` becomes `adc i`). |

`LOG_LEVEL_ALL=1` is not an extension of the CPU. It makes the emulator compare each instruction with a PockEmul trace in `pockemul.json`.

The options are Sail preprocessor symbols with the same names (`sail -D V_REGISTER`). `src/sail/cpu_config.sail` describes them. Do not put a `$define` of an option in a source file.

Each combination of options has its own directory in `build/`: `build/strict`, `build/v`, `build/v-n`, and so on.

## Prerequisites

- Sail: `opam install sail`
- GMP: `brew install gmp`, or `apt-get install libgmp-dev`
- SDL3, for the emulator only: `brew install sdl3`

## Use

```bash
make test                  # all tests; needs no SDL and no ROM
make list                  # instruction table of the strict CPU, as CSV
make list V_REGISTER=1     # instruction table with the V register
make run                   # build and run the PC-1500 emulator (strict CPU)
make run V_REGISTER=1      # the same with the V register
make help
```

`make run` needs a PC-1500 ROM in `etc/PC-1500.ROM` (or `ROM_FILE=path`).

## Contents

| Path | Contents |
|---|---|
| `src/sail/` | The Sail model. `cpu.sail` is the CPU, `list.sail` prints the instruction table. |
| `src/c/` | C support code and the SDL3 PC-1500 emulator (`cpu_main.c`). |
| `src/ucsim/` | The C interface that steps the model one instruction at a time (`lh5801_model.h`). uCsim and the tests use it. |
| `doc/` | The instruction descriptions of the Sharp manual, transcribed. |
| `ISA/` | The instruction tables, one for each combination of `V_REGISTER` and `NEW_MNEMONICS`. |
| `test/` | The tests. See `test/README.md`. |

## Known differences from the manual

- `HLT` and `OFF` run as `NOP`. The halt state and the BF flip-flop are not in the model.
- The timer does not count, and only the timer interrupt request is served.
- The manual calls this instruction `EOR` (exclusive OR). The disassembler uses the manual name.

`test/TESTPLAN.md` lists what the tests do not verify.

## Emulator keys

| Host key | PC-1500 key |
|---|---|
| F1 to F6 | F1 to F6 |
| Arrow keys | Arrow keys |
| Return | ENTER |
| Caps Lock | SML |
| Backspace | CL |
| Tab | MODE |
| Escape | OFF |
| Left Ctrl | DEF |
| Left Cmd / Windows | RCL |
| Left Alt / Option | SHIFT |
| `^` | Up/down arrow key |

## Reference

- PockEmul: https://github.com/matsumo/PockEmul
