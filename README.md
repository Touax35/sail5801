# sail-lh5801: LH5801 CPU Model in Sail

![Test](https://github.com/lionel-/CCLH5801/actions/workflows/test.yml/badge.svg)

A formal executable specification of the Sharp LH5801 8-bit microprocessor (used in the PC-1500 pocket computer), written in [Sail](https://github.com/rems-project/sail).

**Project Status:** Core CPU model complete. Timer and interrupts working. See [test/TESTPLAN.md](test/TESTPLAN.md) for coverage and missing features.

SPDX-License-Identifier: GPL-3.0-or-later  
Copyright (C) 2026 Lionel Tchernatinsky

## What is this?

This is an ISA-level simulator of the LH5801 used by the PC-1500 pocket computer. It provides:

- **Formal CPU specification** in Sail (executable, machine-checkable)
- **Instruction-accurate model** that generates C code via the Sail compiler
- **Flat-memory mode** for regression testing (uCsim interface)
- **PC-1500 bus decoder** with address mapping and display/keyboard hooks
- **Headless test runner** for automated correctness testing

The model can be used by:
- [PockEmul](https://github.com/matsumo/PockEmul) (external emulator)
- uCsim (real PC-1500 emulator)
- Your own applications (via C API)

## Prerequisites

- **Sail**: `opam install sail`
- **GMP**: `brew install gmp` (or `apt-get install libgmp-dev` on Linux)
- **SDL3**: `brew install SDL3` (or `apt-get install libsdl3-dev` on Linux)

## Usage

**Emulator:**
```bash
make clean && make && make run
```

**ISA listing** (see [ISA/README.md](ISA/README.md)):
```bash
make clean && make list | grep '^...,' | sort > lh5801.csv
```

**Tests:**
```bash
make test                   # Run all headless tests
make test TEST_ARGS="-v"    # Verbose output
make test TEST_ARGS="-k adc" # Run only tests matching 'adc'
```

## Architecture

The LH5801 is an 8-bit CPU with:
- **Registers:** A (accumulator), X/Y/U/V (16-bit), S (stack pointer), PC (program counter)
- **Flags:** T register (Carry, IE, Zero, Overflow, Half-carry)
- **Memory:** 64KB address space, with PC-1500 bus decoder for RAM/ROM/display/keyboard
- **Instructions:** 64 base opcodes + FD prefixed opcodes, 1–3 byte encoding

See [ISA/README.md](ISA/README.md) for the full instruction set.

## API

### C Interface (src/ucsim/lh5801_model.h)

```c
void lh5801_model_init(void);              /* Initialize Sail runtime */
void lh5801_reset(uint16_t pc);            /* Reset CPU with entry point */
int lh5801_step(void);                     /* Execute one instruction, return cycles */
void lh5801_get_regs(struct lh5801_regs *r);
void lh5801_set_regs(const struct lh5801_regs *r);
```

### Memory Interface (lh5801_hooks.h)

```c
void lh5801_set_display_hook(void (*fn)(uint64_t addr, uint64_t byte));
void lh5801_set_in_hook(uint64_t (*fn)(uint64_t port));
```

### Headless Testing (test/README.md)

Run CPU instructions and compare complete machine state (registers, flags, memory) against expected values. Test format is `.lht` (Lionel's HiTeste format).

## Building

### Default (emulator with SDL3 GUI)

```bash
make              # Builds cpu_sail executable
make run          # Run the emulator
make clean        # Remove build artifacts
```

### Configuration

```bash
make LOG_LEVEL_ALL=1      # Enable detailed trace output to stdout
make V_REGISTER=1         # Include V register in ISA listing (default: 9 registers)
```

### Emulator Keyboard Mapping

| Host Key | PC-1500 Key |
|---|---|
| F1–F6 | F1–F6 |
| ↑ ↓ ← → | Cursor keys |
| Return | ENTER |
| Caps Lock | SML |
| Backspace | CL |
| Tab | MODE |
| Escape | OFF |
| Left Ctrl | DEF |
| Left Cmd/Windows | RCL |
| Left Alt/Option | SHIFT |
| Caret (^) | UPDOWN |

## Development

- **Source:** `src/sail/` — Sail model
- **C API:** `src/ucsim/lh5801_model.c` — Interface to generated model
- **Tests:** `test/cases/` — Regression test cases (`.lht` format)
- **ISA:** `ISA/` — Machine-generated instruction listing

See [docs/project/issues.md](../docs/project/issues.md) for quality evaluation and improvement roadmap.

## References

- [PockEmul](https://github.com/matsumo/PockEmul) — Reference emulator
- [Sail](https://github.com/rems-project/sail) — ISA specification language
- [Sharp PC-1500](https://en.wikipedia.org/wiki/Sharp_PC-1500) — Pocket computer
