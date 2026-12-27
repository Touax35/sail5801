# Application manual

SPDX-License-Identifier: GPL-3.0-or-later
Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)

This manual is for programs that use `sail5801`: a simulator that runs the CPU model, a test that drives the emulator, or a new device.

## Use the CPU model from C

The flat-bus model has no PC-1500 hardware. The functions are in `src/ucsim/lh5801_model.h` and `src/c/lh5801_hooks.h`.

| Function | Use |
|---|---|
| `lh5801_model_init` | Start the Sail runtime and fill ME0 as the emulator does |
| `lh5801_reset(pc)` | Put the CPU in a known state: P = `pc`, IN = FFH, all other registers and flip-flops 0, the timer divider and the stop state cleared. Memory stays. This is not the RESET pin, which keeps A, S, X, Y, U, V and TM, and loads P from FFFEH |
| `lh5801_step` | Run one instruction. Returns cycles, 0 for an illegal opcode, -1 for a failure |
| `lh5801_get_regs`, `lh5801_set_regs` | Exchange registers |
| `lh5801_get_halt`, `lh5801_set_halt` | The `HLT` stop state |
| `lh5801_set_mem_hooks(rd, wr)` | Send each memory access to your functions. `me` is 0 or 1 |
| `lh5801_set_in_hook(fn)` | Value of the IN port |

Set the hooks before `lh5801_model_init`, because the initialization writes memory through them. Without hooks, the model keeps its own memory.

Example:

```c
#include <stdio.h>
#include "lh5801_model.h"

static uint8_t mem[2][0x10000];
static uint64_t rd(uint64_t me, uint64_t a) { return mem[me & 1][a & 0xFFFF]; }
static void wr(uint64_t me, uint64_t a, uint64_t v) { mem[me & 1][a & 0xFFFF] = (uint8_t)v; }

int main(void)
{
    struct lh5801_regs r;
    lh5801_set_mem_hooks(rd, wr);
    lh5801_model_init();
    mem[0][0x4000] = 0xB5;          /* LDI A,42 */
    mem[0][0x4001] = 0x42;
    lh5801_reset(0x4000);
    int cycles = lh5801_step();
    lh5801_get_regs(&r);
    printf("A=%02X P=%04X cycles=%d\n", r.a, r.pc, cycles);
    return 0;
}
```

It prints `A=42 P=4002` and the cycle count.

To build it, first build the model (`make test` does), then link the same files as the test runner. Run this from the root of the repository:

```sh
S=$(opam var sail:share)/lib
cc -w -I$S -Isrc/c -Isrc/ucsim -Ibuild/strict/model $(pkg-config --cflags gmp) \
   example.c build/strict/model/cpu_sail.c src/ucsim/lh5801_model.c \
   src/ucsim/rts_stub.c src/c/cpu_mem.c $S/*.c $(pkg-config --libs gmp) -lz -lm -o example
```

`model.mk` gives the top file of this model and the functions that Sail must keep. uCsim's `Makefile.in` includes the same file. To call a new Sail function from C, add it to `LH5801_SAIL_PRESERVE` in `model.mk`.

## Drive the emulator from a script

The emulator can run without a window, so a script can test PC-1500 programs.

```sh
build/strict/cpu_sail --headless --turbo --screen \
  --type '\w\o\w\d\wNEW0\n\w\w\wPRINT 6*7\n\w\w' \
  --max-cycles 40000000 -b 0xC000,../lhconf/rom/pc1500/PC-1500.ROM
```

| Option | Use |
|---|---|
| `--type TEXT` | Type on the keyboard. The escapes are in [README.md](../../README.md#options) |
| `--max-cycles N` | End of the run |
| `--screen` | Print the display as dots at the end |
| `--dump ADDR,LEN` | Print memory at the end |

A `\w` waits about 1 million instructions, not until BASIC is ready. If a result is wrong, add `\w` or raise `--max-cycles`.

The display goes to stderr. `test/microsd_lib.py` turns the dots back into text with the character table of the ROM, and `test/ce150_sessions.sh` checks the SVG paper. Use them as patterns.

## Add a device to the emulator

1. In `src/c/`, write `mydevice.c` and `mydevice.h`: open, close, read, write and reset.
2. In `src/c/lh5801_hooks.h` and `src/c/cpu_mem.c`, add `lh5801_set_mydevice` and `lh5801_mydevice`.
3. In `src/c/cpu_rts.h`, declare the functions that Sail calls.
4. In `src/sail/pc1500_h.sail`, add the `val` lines and the region names.
5. In `src/sail/pc1500_bus.sail`, decode the address and call the functions.
6. In `src/sail/pc1500_main.sail`, call the reset function in `pc1500_all_reset`, and the tick function in `cpu_run` if the device needs time.
7. In `src/c/cpu_main.c`, add the options and refuse options that use the same addresses.
8. Add the variable to the `Makefile`, a session test in `test/`, and the documents.

`src/c/microsd.c` is a short example without a clock.

## Write a CPU test

See [test/README.md](../../test/README.md). Take each expected value from the Sharp manual, not from the model.
