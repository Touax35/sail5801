# sail5801

A model of the Sharp LH5801 microprocessor, the CPU of the Sharp PC-1500 pocket computer. The model is written in [Sail](https://github.com/rems-project/sail), and the Sail compiler translates it to C.

SPDX-License-Identifier: GPL-3.0-or-later
Copyright (C) 2026 Lionel Tchernatinsky

## Strict model and extensions

With no build option, the model is strictly the LH5801 of the *Sharp pocket computer PC-1500 Technical Reference Manual*. An opcode that the manual does not give is not an instruction: the decoder gives `INV`, and the step returns 0 cycles.

Each extension is off by default. Turn it on with a `make` variable:

| Option | Effect |
|---|---|
| `V_REGISTER=1` | Adds the instructions of a fourth 16-bit register, V. In the opcodes, V has the register number 3, which the manual does not use. Also adds `SIN`, `SDE`, `LIN` and `LDE` on ME1 (`FD 41` to `FD 77`: `SIN #X` … `LDE #V`), and decodes F8, FA, FC and FE as `VEJ` (the manual stops `VEJ` at F6). |
| `NEW_MNEMONICS=1` | Changes the disassembly only: the immediate instructions on A get short mnemonics (`ADI A,i` becomes `adc i`). |

`LOG_LEVEL_ALL=1` is not an extension of the CPU. It makes the emulator compare each instruction with a PockEmul trace in `pockemul.json`.
Without this option, the trace code is not compiled, and the emulator does not open `pockemul.json`.

The options are Sail preprocessor symbols with the same names (`sail -D V_REGISTER`). `src/sail/cpu_config.sail` describes them. Do not put a `$define` of an option in a source file.

Each combination of options has its own directory in `build/`: `build/strict`, `build/v`, `build/v-n`, and so on.

## Prerequisites

- Sail: `opam install sail`, and the z3 SMT solver that Sail calls
- GMP: `brew install gmp`, or `apt-get install libgmp-dev`
- SDL3, for the emulator only: `brew install sdl3`

[PREREQUISITES.md](PREREQUISITES.md) has the full list. It gives the versions, which targets need what, the run-time font of the emulator, and install commands for macOS and Debian/Ubuntu.

## Use

```bash
make test                  # all tests. Needs no SDL and no ROM
make list                  # instruction table of the strict CPU, as CSV
make list V_REGISTER=1     # instruction table with the V register
make run                   # build and run the PC-1500 emulator (strict CPU)
make run V_REGISTER=1      # the same with the V register
make run CE155=1 LOAD=0x3800,prog.bin   # with a CE-155 module, prog.bin at 3800H
make regress               # SDCC smoke regression on ../ucsim5801
make help
```

`make run` needs a PC-1500 ROM. It reads `../lhconf/rom/pc1500/PC-1500.ROM`, or the path in `ROM_FILE=`. See [PC-1500 emulator](#pc-1500-emulator).

## Contents

| Path | Contents |
|---|---|
| `src/sail/` | The Sail model, in three parts. The LH5801: `cpu_*.sail` (`cpu_core_h.sail` and `cpu_core.sail` list them. `cpu_model.sail` has the functions that C hosts call). The buses: `bus_flat.sail`, and the PC-1500 in `pc1500_*.sail` (address decoder, LH5810, display, ALL RESET, run loop). The top files: `lh5801.sail` (LH5801 on the flat bus), `pc1500.sail` (the emulator), `list.sail` (the instruction table). |
| `model.mk` | The top file and the `--c-preserve` list of the flat-bus model, read by this Makefile and by uCsim's `Makefile.in`. |
| `src/c/` | The SDL3 PC-1500 emulator: The files are:<br>`cpu_main.c`: window, events, host key mapping, and the `--ce155`, `--xram`, `--turbo` and `--load` options.<br>`pc1500_view.c`: drawing of the display and the keyboard.<br>`pc1500_font.c`: TrueType text, with the vendored `stb_truetype.h` (public domain or MIT).<br>`pc1500_keys.c`: key matrix, tap queue, ON and ALL RESET.<br>`cpu_rts.c`: hooks between the model and the emulator. |
| `src/ucsim/` | The C interface that steps the model one instruction at a time (`lh5801_model.h`), and the stubs of the emulator's host functions (`rts_stub.c`). uCsim and the tests use it. See [uCsim interface](#ucsim-interface). |
| `doc/` | The instruction descriptions of the Sharp manual, transcribed. |
| `ISA/` | The instruction tables: `lh5801.csv` (strict) and `lh5801v.csv` (`V_REGISTER=1`). |
| `test/` | The tests. See `test/README.md`. |
| `PERFORMANCE.md` | Speed of the model: measurements, causes, what was done and the next steps. |

## Known differences from the manual

- `OFF` runs as `NOP`: the BF flip-flop is not in the model.
- `HLT` stops the CPU until an interrupt is acknowledged (IR0, or IR1 and IR2 when IE is set). The manual gives no cycle count for a stopped CPU. The model counts 1 cycle per step.
- The timer TM steps once every 64 CPU cycles and sets IR1 when it reaches 1FF, as in Chapter 2, section 2-3-1. Here φF = crystal / 128, and CPU clock = crystal / 2. The model does not count the cycles of the interrupt entry, because the manual gives none. The three interrupt requests are served as in section 2-3-2.
- The manual calls this instruction `EOR` (exclusive OR). The disassembler uses the manual name.

`test/TESTPLAN.md` lists what the tests do not cover.

## uCsim interface

`ucsim_lh5801` (in `../ucsim5801/src/sims/lh5801.src`) builds the flat-bus model from this directory (`SAIL_MODEL_DIR`, top file and options from `model.mk`). It links the generated `cpu_sail.c`, `src/ucsim/lh5801_model.c`, `src/ucsim/rts_stub.c` and `src/c/cpu_mem.c`, as the strict CPU by default. `LH5801_V_REGISTER=1` in its `Makefile.in` builds it with `V_REGISTER`.

| Function | File | Use in uCsim |
|---|---|---|
| `lh5801_model_init`, `lh5801_reset`, `lh5801_step`, `lh5801_get_regs`, `lh5801_set_regs` | `src/ucsim/lh5801_model.h` | Start, reset, one instruction, register exchange |
| `lh5801_get_halt`, `lh5801_set_halt` | `src/ucsim/lh5801_model.h` | The `HLT` stop state (uCsim does not use it. The test runner does) |
| `lh5801_set_mem_hooks`, `lh5801_set_in_hook` | `src/c/lh5801_hooks.h` | Memory and IN port reads go to uCsim |
| `lh5801_set_flat_mem(1)` | `src/c/lh5801_hooks.h` | No effect: the flat-bus model has no address decoder |
| `lh5801_key_matrix` | `src/c/lh5801_hooks.h` | IN port value for uCsim's `KEY` register |

- `lh5801_model.c` calls only Sail functions: `fetch_decode_execute`, and `model_reset`, `model_reg_get` and `model_reg_set` from `src/sail/cpu_model.sail` (registers by number). It never reads the fields of the generated `cpu_state`. Nothing in the model calls them, so `model.mk` lists them for `--c-preserve`. A new one goes there.
- `lh5801_step` serves a pending interrupt request first (IR0, or IR1 and IR2 when IE is set), then runs the instruction at the vector. The cycles it returns are those of the instruction. After `HLT`, a step that acknowledges no interrupt fetches nothing and returns 1.
- `rts_stub.c` stands in for the emulator's host functions. Its `host_poll_c` returns 0: no ON key, no ALL RESET. Its `host_mem_ready_c` does nothing: uCsim loads its image itself.
- The flat bus has no PC-1500 hardware: no address decoder, no LH5810, no display. The IN port hook always receives 00 as the column select, so `lh5801_key_matrix` never reports a key (uCsim's `KEY` register has no effect). This was already so before the CPU/board split.
- `lh5801_model_init` writes the PC-1500 start image (FF, and 00 at 7600H-7FFFH) through the memory hooks, as the emulator's `mem_init` does.

After a change to these files or to the Sail model, do these steps:

1. Rebuild uCsim: run `make -C ../ucsim5801/build/src/sims/lh5801.src`. The first time, configure it with `../configure` in `../ucsim5801/build`.
2. Run its tests: `gmake -C ../ucsim5801/build/src/sims/lh5801.src/test`. They need GNU make 4 (macOS's `make` 3.81 rejects `-Otarget`). A test that fails prints its difference from `baseline/`.
3. Run the SDCC smoke regression on it: `make regress` (`test/lh5801-regress.py --smoke`). The report is in `build/regression-report/`. It takes the compiler and the test cases from the SDCC tree in `../../CCLH5801`. It takes the simulator from `ucsim5801`. `LH5801_SDCC_ROOT` and `--ucsim PATH` change these places.

`make test` does not build uCsim, and does not run `make regress`.

## PC-1500 emulator

`make run` opens a window with a picture of the PC-1500 and runs the ROM on the Sail CPU.

### Emulated hardware

- The keyboard: the LH5810 port A drives the key columns and the CPU reads the rows on its IN port.
- The ON/BREAK key, on PB7 of the LH5810.
- The LH5810 port registers (DDA, DDB, OPA, OPB, OPC) and interrupt registers (MSK, IF). The LH5810 INT output drives the MI input of the CPU.
- The ALL RESET switch. It resets the CPU and the LH5810, and keeps the memory.
- The display memory (7600H-764FH, 7700H-774FH): the 156 x 7 dot matrix and the annunciators.

Optional, off by default:

- A CE-155 8 KB RAM module (`--ce155`, or `make run CE155=1`). It adds RAM at 3800H-3FFFH (module area) and 4800H-5FFFH (S1 to S3 of the address decoder). With the internal 4000H-47FFH, RAM then runs from 3800H to 5FFFH.
- Extended RAM (`--xram`, or `make run XRAM=1`). This is a development option, not a real module. It puts RAM in the open-bus ME0 areas 0000H-3FFFH, 4800H-6FFFH (S1 to S5) and 8000H-BFFFH. RAM then runs from 0000H to 6FFFH, plus 16 KB at 8000H. `forth/forthsh` (`make sail`) uses it.

The LH5810 serial interface, the clock chip, the printer and the battery indicator are not emulated.

### Options

The emulator takes these options before the Sail options (`-b`, ...):

| Option | `make run` variable | Effect |
|---|---|---|
| `--ce155` | `CE155=1` | Plug in the CE-155 RAM module |
| `--xram` | `XRAM=1` | Extended RAM: 0000H-3FFFH, 4800H-6FFFH and 8000H-BFFFH (development option) |
| `--turbo` | `TURBO=1` | Run as fast as the host can. Without it, the CPU runs at its 1.3 MHz clock |
| `--load ADDR,FILE` | `LOAD=ADDR,FILE ...` | Write FILE into memory (ME0) at ADDR before the first instruction. Up to 8 |

Sail's own `-b ADDR,FILE` loads before the model's memory initialization, which fills 0000H-7FFFH. So use `-b` only for the ROM. `--load` writes after that initialization, so the contents are in RAM when the CPU starts. The ROM's cold start and ALL RESET leave them in place. For example, `forth/cam5801-12` (`make sail`) puts CamelForth at 3800H this way, and you start it from BASIC with `CALL &3800`.

### Window

- The display is at the top, the keyboard under it, laid out after photos of a real PC-1500. The look is simplified: flat colors, plain rounded keys, no maker's logo.
- The LCD has the colors of the photos. Each annunciator (BUSY, SHIFT, カナ, SMALL, DE G RAD, RUN, PRO, RESERVE, DEF, I II III) is at its place on the glass. The dots sit on whole screen pixels, so all dots and gaps are equal at any window size.
- Each key shows its shifted legend above it and, in a blue badge, its host key when that is not the legend.
- A click on a key presses it until the mouse button is released, as a finger on the real key. A key is drawn pressed while it is down, from the host keyboard or the mouse.
- The window opens at 1400 x 616, can be resized and keeps its shape.
- The text uses the system's TrueType fonts: Arial Narrow Bold on the keys and Arial Bold on the LCD. On Linux it uses Liberation Sans or DejaVu Sans (package `fonts-liberation` or `fonts-dejavu`). Without any of them the window uses SDL's built-in 8 x 8 font.

### Start

After a cold start or an ALL RESET the ROM shows `NEW0?:CHECK`. Press ON (F12), then DEL (Delete), to get the prompt.

### Keys

The diagram follows the layout of the PC-1500 keyboard. Each key shows the shifted legend at the top right, the PC-1500 key in the middle, and the host key at the bottom. An empty bottom line means that the host key is the same as the PC-1500 key. `⇧` is host Shift, `⌫` is Backspace.

```text
┌─────┐         ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐                                                ┌───────┐ ┌──────┐ ┌───────┐
│     │         │   ! │ │   " │ │   # │ │   $ │ │   % │ │   & │                                                │       │ │      │ │ BREAK │
│ DEF │         │  F1 │ │  F2 │ │  F3 │ │  F4 │ │  F5 │ │  F6 │                                                │ SHIFT │ │ OFF  │ │   ON  │
│  F9 │         │     │ │     │ │     │ │     │ │     │ │     │                                                │  Tab  │ │ ⇧F12 │ │  F12  │
└─────┘         └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘                                                └───────┘ └──────┘ └───────┘
        ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐    ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐
        │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │    │      │ │      │ │      │ │    ? │ │   CA │
        │  Q  │ │  W  │ │  E  │ │  R  │ │  T  │ │  Y  │ │  U  │ │  I  │ │  O  │ │  P  │    │  7   │ │  8   │ │  9   │ │  /   │ │  CL  │
        │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │    │      │ │      │ │      │ │      │ │  F7  │
        └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘    └──────┘ └──────┘ └──────┘ └──────┘ └──────┘
      ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐              ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐
      │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │              │      │ │      │ │      │ │    : │ │      │
      │  A  │ │  S  │ │  D  │ │  F  │ │  G  │ │  H  │ │  J  │ │  K  │ │  L  │              │  4   │ │  5   │ │  6   │ │  *   │ │ MODE │
      │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │              │      │ │      │ │      │ │      │ │  F8  │
      └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘              └──────┘ └──────┘ └──────┘ └──────┘ └──────┘
         ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐           ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐
         │     │ │     │ │     │ │     │ │     │ │     │ │     │ │   < │ │   > │           │      │ │      │ │      │ │    , │ │  DEL │
         │  Z  │ │  X  │ │  C  │ │  V  │ │  B  │ │  N  │ │  M  │ │  (  │ │  )  │           │  1   │ │  2   │ │  3   │ │  -   │ │  ◄   │
         │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │           │      │ │      │ │      │ │      │ │ ← ⌫  │
         └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘           └──────┘ └──────┘ └──────┘ └──────┘ └──────┘
┌─────┐ ┌──────┐ ┌─────┐ ┌───────────────┐ ┌─────┐ ┌─────┐ ┌────────┐                      ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐
│     │ │      │ │     │ │             ^ │ │   π │ │   √ │ │        │                      │      │ │      │ │    @ │ │    ; │ │  INS │
│ SML │ │  ⇕   │ │ RCL │ │     SPACE     │ │  ↓  │ │  ↑  │ │ ENTER  │                      │  0   │ │  .   │ │  =   │ │  +   │ │  ►   │
│ F10 │ │ ⇧F10 │ │ F11 │ │               │ │     │ │     │ │ Return │                      │      │ │      │ │      │ │      │ │  →   │
└─────┘ └──────┘ └─────┘ └───────────────┘ └─────┘ └─────┘ └────────┘                      └──────┘ └──────┘ └──────┘ └──────┘ └──────┘
```

Keys outside the diagram: Ctrl+F12 is the ALL RESET switch.

- Held keys. Letters, keypad digits, arrows, F1 to F12, Return, Space and Backspace hold the PC-1500 key while the host key is down. Several keys can be down at the same time.
- Typed characters. Digits and `. - * / + = ( ) ! " # $ % & < > ? : , ; @ ^` come from the text of the host keyboard layout, so they follow AZERTY, QWERTZ and other layouts. A character that needs SHIFT on the PC-1500 is sent as SHIFT, then the key.
- Host Shift is a modifier only. Tab is the PC-1500 SHIFT key.
- Mouse. A click on a key of the picture holds it while the button is down.
- Taps are queued. Each one stays down until the ROM scans its key column 24 times, then stays up for 24 scans.

Tab then a key types its shifted legend. Some legends also have a host key that sends the pair:

| PC-1500 | PC-1500 keys | Host key |
|---|---|---|
| ! " # $ % & | SHIFT, F1 to F6 | `!` `"` `#` `$` `%` `&` |
| < > | SHIFT, ( ) | `<` `>` |
| DEL | SHIFT, ◄ | Delete |
| INS | SHIFT, ► | Insert |
| CA, π, √ | SHIFT, CL / ↓ / ↑ | — |
| ? : , @ ; ^ | SHIFT, / \* - = + SPACE | `?` `:` `,` `@` `;` `^` |

## Reference

- PockEmul: https://github.com/matsumo/PockEmul
