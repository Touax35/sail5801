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

`make run` needs a PC-1500 ROM in `etc/PC-1500.ROM` (or `ROM_FILE=path`). The keys of the emulator are in [Emulator keys](#emulator-keys).

## Contents

| Path | Contents |
|---|---|
| `src/sail/` | The Sail model. `cpu.sail` is the CPU, `list.sail` prints the instruction table. |
| `src/c/` | C support code and the SDL3 PC-1500 emulator: `cpu_main.c` (window, host key mapping), `pc1500_keys.c` (keyboard matrix and tap queue). |
| `src/ucsim/` | The C interface that steps the model one instruction at a time (`lh5801_model.h`). uCsim and the tests use it. |
| `doc/` | The instruction descriptions of the Sharp manual, transcribed. |
| `ISA/` | The instruction tables, one for each combination of `V_REGISTER` and `NEW_MNEMONICS`. |
| `test/` | The tests. See `test/README.md`. |

## Known differences from the manual

- `HLT` and `OFF` run as `NOP`. The halt state and the BF flip-flop are not in the model.
- The timer does not count, so it never requests an interrupt (IR1). The non-maskable (IR0), timer (IR1) and maskable (IR2) requests are served as in Chapter 2, section 2-3-2.
- The emulator has no ALL RESET key.
- The manual calls this instruction `EOR` (exclusive OR). The disassembler uses the manual name.

`test/TESTPLAN.md` lists what the tests do not verify.

## Emulator keys

The diagram follows the layout of the PC-1500 keyboard. In each key: top right, the shifted legend; middle, the PC-1500 key; bottom, the host key. An empty bottom line means that the host key is the same as the PC-1500 key. `⇧` is host Shift, `⌫` is Backspace.

```text
                ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐                                                ┌───────┐ ┌──────┐ ┌───────┐
                │   ! │ │   " │ │   # │ │   $ │ │   % │ │   & │                                                │       │ │      │ │ BREAK │
                │  F1 │ │  F2 │ │  F3 │ │  F4 │ │  F5 │ │  F6 │                                                │ SHIFT │ │ OFF  │ │   ON  │
                │     │ │     │ │     │ │     │ │     │ │     │                                                │  Tab  │ │ ⇧F12 │ │  F12  │
                └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘                                                └───────┘ └──────┘ └───────┘
┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐    ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐
│     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │    │      │ │      │ │      │ │    ? │ │   CA │
│ DEF │ │  Q  │ │  W  │ │  E  │ │  R  │ │  T  │ │  Y  │ │  U  │ │  I  │ │  O  │ │  P  │    │  7   │ │  8   │ │  9   │ │  /   │ │  CL  │
│  F9 │ │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │ │     │    │      │ │      │ │      │ │      │ │  F7  │
└─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘    └──────┘ └──────┘ └──────┘ └──────┘ └──────┘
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

### How the keys are sent

- **Held keys.** Letters, keypad digits, arrows, F1 to F11, Return, Space and Backspace hold the PC-1500 key while the host key is down. Several keys can be down at the same time.
- **Typed characters.** Digits and `. - * / + = ( ) ! " # $ % & < >` come from the text of the host keyboard layout (`SDL_EVENT_TEXT_INPUT`), so they follow AZERTY, QWERTZ and other layouts. Each character is sent as the PC-1500 key, or as SHIFT then the key when the PC-1500 needs SHIFT (`!` is SHIFT, F1).
- **ON/BREAK (F12)** is outside the key matrix. While F12 is down, the ON key level is on PB7 of the LH5810. The ROM reads it to stop a running program (`BREAK IN <line>`).
- **Host Shift** is only a modifier. It is never sent as the PC-1500 SHIFT key; Tab is the PC-1500 SHIFT key.
- **Taps are queued.** A tap holds its key until the ROM has strobed the key column 24 times, then releases it for 24 strobes. The queue follows the emulated speed and waits while the ROM does not scan the keyboard.

### Shifted legends

Tab then the key always types the shifted legend. Some legends also have a host key that sends the pair in one press.

| PC-1500 | PC-1500 keys | Host key |
|---|---|---|
| ! " # $ % & | SHIFT, F1 to F6 | `!` `"` `#` `$` `%` `&` |
| < > | SHIFT, ( ) | `<` `>` |
| DEL | SHIFT, ◄ | Delete |
| INS | SHIFT, ► | Insert |
| CA | SHIFT, CL | Tab, F7 |
| π | SHIFT, ↓ | Tab, Down |
| √ | SHIFT, ↑ | Tab, Up |
| ? : , @ ; ^ | SHIFT, / \* - = + SPACE | Tab, then the key. The host characters are not mapped. |

### Start with the ROM

After a cold start the ROM shows `NEW0?:CHECK`. Press ON (F12), then DEL (Delete), to clear it and get the prompt.

### Code

`src/c/cpu_main.c` contains the mapping (`kKeyMap[]`, `char_to_tap_actions()`). `src/c/pc1500_keys.c` contains the keyboard matrix and the tap queue, which the IN port reads.

## Reference

- PockEmul: https://github.com/matsumo/PockEmul
