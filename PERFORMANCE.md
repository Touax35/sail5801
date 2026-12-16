# Performance of the Sail LH5801 model

## Status

| Step | State |
|---|---|
| 1. Sail C backend with `-O` | Done |
| 2. Throttle to 1.3 MHz instead of `SDL_Delay(0)` per instruction, `--turbo` | Done |
| 3. Pre-decoded opcode table | Next |
| 4. Chip-select table per page | Next after 3: the instruction fetch now goes through the decoder too |
| 5. Micro-cleanups (`int` → bits) | Optional |
| uCsim: `-O` in its own Sail rule | Done (see [uCsim](#ucsim)) |

`make test` (runner self-test, strict and V models) and `isa-check` pass after steps 1 and 2.

## Measurements

The numbers come from a headless loop of `lh5801_step()` on `PC-1500.ROM` (`../lhconf/rom/pc1500`): 3 million instructions, Apple Silicon, `cc -O2`. See [Benchmark](#benchmark).

| Build | Instructions/s | Real PC-1500 = ×1 (1.3 MHz) |
|---|---|---|
| Sail without `-O` (before) | 65,600 | ×0.53 |
| Same, plus `SDL_Delay(0)` per instruction, as the old `cpu_run` | 62,800 | ×0.51 |
| Sail with `-O` | 623,000 | ×5.08 |
| Same, instruction fetch through the address decoder (now) | 349,000 | ×2.84 |

On the flat bus (`src/sail/lh5801.sail`, the model of uCsim and the tests), the fetch reads the memory directly: 771,000 instructions/s, against 780,000 before the fetch change.

The standalone emulator (`make run`) holds 1.3 MHz. With `--turbo` it ran at about ×4.75 before the fetch change. Expect about half of that now.

## Causes, in order of weight

1. The Sail C backend ran without `-O`. Every temporary bit vector or integer was a GMP `lbits`/`sail_int`, with a `malloc` and a `free` each time. The profile was mostly `malloc`, `free` and `__gmpz_*`. With `-O`, Sail keeps these temporaries in reused globals (`RECREATE`) and does the 16-bit arithmetic natively. The gain is ×9.5. *Fixed (step 1).*
2. Decode is a linear chain of about 211 clauses: 133 `decode` and 78 `decode_FD` in `src/sail/cpu_instruction.sail`. Sail tries them in order for each instruction, and the invalid-opcode clauses come first. A hex-literal clause (`decode 0x30`) compiles to a native `==`. A binary or concatenation pattern (`0b0 @ 0b0 @ reg @ 0b0100`, `0b11111000`) compiles to a GMP `eq_bits`, even with `-O`. With `-O`, `decode` and `decode_FD` take about 42% of the time. *Step 3.*
3. Address decoding is modelled gate by gate on every bus access. Each read and write goes through `chip_select`, then `TC40H139`/`TC40H138`, then `decode_region`. This was about 17% with `-O`. The instruction fetch also goes through the decoder, so that it sees the PV/PU banks. Together, this costs about 44% of the speed on the PC-1500. *Step 4.*
4. `SDL_Delay(0)` after every instruction in `cpu_run` was a system call of about 0.7 µs. With `-O` an instruction takes about 1.6 µs, so the delay took about 40% of the time. There was also no real-time clock. If the model ran faster, the PC-1500 also ran too fast. *Fixed (step 2).*
5. Minor costs: `execute` returns `int` (a GMP `sail_int`), `inst_read(int)` uses `get_slice_int`. *Step 5.* (The `lh5801_flat_mem()` compare on every access is gone: the bus is chosen by the top file.)

Two Sail options do not help. With Sail 0.20.1, `--Ofixed-bits` and `--Ofixed-int` generate C that does not compile.

## Done

### 1. Sail C backend with `-O`

`Makefile`: `SAIL_FLAGS := -c -O --c-no-main --c-include cpu_rts.h $(SAIL_DEFINES)`. This covers the emulator, the test model (`lh_` prefix) and the instruction-table program.

### 2. Throttle instead of `SDL_Delay(0)` per instruction

- `src/sail/pc1500_main.sail`: `cpu_run` adds up the cycles of each instruction. When it reaches `throttle_slice` (13,000 cycles, 10 ms at 1.3 MHz), it calls `host_throttle_c(cycles)` once.
- `src/c/cpu_rts.c`: `host_throttle_c` adds the cycles to the emulated time and sleeps (`SDL_DelayNS`) while the emulation is ahead of `SDL_GetTicksNS()`. If it falls more than 100 ms behind, it drops that time. It does not run flat out to catch up. The host can be busy, or the window can be dragged.
- `--turbo` (`make run TURBO=1`, option of `src/c/cpu_main.c`) skips the sleep.
- `src/ucsim/rts_stub.c`: `host_throttle_c` does nothing in the headless builds. uCsim and the tests step the model themselves.
- `SDL_Delay()` is still called per instruction in the `LOG_LEVEL_ALL` trace loop. That mode is slow anyway, and its pace follows `pockemul.json`.

## Next: 3. Pre-decoded opcode table

Why it is safe.
- `decode` and `decode_FD` depend only on the byte, because the build options are fixed at compile time with `$ifdef`.
- All 61 `ast` constructors carry only fixed-width fields, so copying an `ast` is a plain C struct copy.
- So a table computed once from the existing clauses gives exactly the same result.

What does not change.
- The clauses in `cpu_instruction.sail` stay the one definition of the instruction set.
- `list.sail` keeps calling `decode` directly, so `make list` and `isa-check` test the clauses themselves.
- `execute` is unchanged.

Code. This touches one file, `src/sail/cpu_step.sail`: about 25 lines added and 3 changed. Put the tables before `fetch_decode_execute`:

```sail
// Decode tables. decode and decode_FD depend only on the byte, so each is
// evaluated once for the 256 values instead of scanning the clauses of
// cpu_instruction.sail (about 211) at each instruction. The clauses stay
// the definition: list.sail and isa-check call decode directly.
register decode_table    : vector(256, option(ast)) = vector_init(None())
register decode_FD_table : vector(256, option(ast)) = vector_init(None())
register decode_ready    : bool = false

val decode_init : unit -> unit
function decode_init() = {
    foreach (i from 0 to 255) {
        let b : bits(8) = get_slice_int(8, i, 0);
        decode_table[i]    = decode(b);
        decode_FD_table[i] = decode_FD(b);
    };
    decode_ready = true;
}
```

In `fetch_decode_execute`:

```sail
    if not_bool(decode_ready) then decode_init();   // first instruction only
    ...
        x = decode_FD_table[unsigned(instr)];       // was decode_FD(instr)
    } else {
        x = decode_table[unsigned(instr)];          // was decode(instr)
    };
```

- The tables fill themselves on the first instruction. So `main`, uCsim's `lh5801_model_init` and `lh5801_test` need no change, and the uCsim interface stays the same.
- In the generated C, `unsigned(instr)` must be a native `int64_t` index (range 0 to 255). Make sure that the lookup is a plain array access with no `sail_int`.
- Sail can reject `vector_init(None())` as the initial value of a register. If so, fill each table from a `vector_init` inside `decode_init` instead.

Expected gain. Decode is about 42% of the time, so about ×1.6: from about 620,000 to about 1,000,000 instructions/s headless.

## Optional

### 4. Chip-select table per page

`chip_select(me, addr)` depends only on `me`, `addr[15..11]` and `addr[8]`. Compute a table of 2 × 64 `chip_select_b` once the `ce155`/`xram` flags are known, and look it up in `bus_read`/`bus_write`. Keep `TC40H139`/`TC40H138` as the code that builds the table, so the address decoder of the service manual stays readable.

### 5. Micro-cleanups

- `inst_read : bits(16) -> bits(8)`: the offset as bits, not `int`.
- Return the cycles as `range(0, 255)` or `bits(8)` instead of `int`. This changes `lh5801_step` in `src/ucsim/lh5801_model.c`, so make sure that the uCsim interface still works.

## uCsim

uCsim does not use this Makefile's `SAIL_FLAGS`. It runs Sail itself in `../ucsim5801/src/sims/lh5801.src/Makefile.in`, and that rule now has `-O` too. uCsim builds the flat-bus model (`model.mk`), which has no address decoder. These figures were measured on a uCsim built with the V register (`LH5801_V_REGISTER=1`). Since 2026-11-20 the default build is the strict CPU.

| | Without `-O` | With `-O` |
|---|---|---|
| Model alone, headless (instructions/s) | 133,000 | 836,000 (×6.3) |
| `forth5801/cam5801` `make quick` on uCsim | 31.3 s | 6.4 s (×4.9) |

`test/lh5801-regress.py --smoke` passes (8/8), and so does `make quick`: smoke, sanity, pc1500, autoload.

After a change to the Sail model:
1. Rebuild uCsim (`make -C ../ucsim5801/build/src/sims/lh5801.src`).
2. Run its tests (`gmake -C ../ucsim5801/build/src/sims/lh5801.src/test`).
3. Run `make regress` (`test/lh5801-regress.py --smoke`).

## Benchmark

The model of the tests (`build/strict/model`) is the flat bus. To measure the PC-1500 path (the emulator's bus, with the address decoder), build `src/sail/pc1500.sail` headless with the same flags and the `model.mk` preserve list.

Build and run (bash):

```sh
SD=$(opam var sail:share)
INC="$(pkg-config --cflags gmp) -I$SD/lib -Isrc/c -Isrc/ucsim"
PRESERVE="--c-preserve fetch_decode_execute --c-preserve model_reg_get --c-preserve model_reg_set --c-preserve model_reset"
mkdir -p build/bench
SAIL_DIR=$SD $(opam var sail:bin)/sail -c -O --c-no-main --c-include cpu_rts.h --c-prefix lh_ \
   $PRESERVE -o build/bench/cpu_sail src/sail/pc1500.sail     # or src/sail/lh5801.sail
cc -O2 -w $INC -Ibuild/bench build/bench/cpu_sail.c bench.c \
   src/ucsim/lh5801_model.c src/ucsim/rts_stub.c src/c/cpu_mem.c $SD/lib/*.c \
   -lz $(pkg-config --libs gmp) -o bench
./bench ../lhconf/rom/pc1500/PC-1500.ROM 3000000
```

`bench.c` (not in the repository):

```c
#include <stdio.h>
#include <time.h>
#include "cpu_sail.h"
#include "lh5801_model.h"
#include "rts.h"

int main(int argc, char **argv)
{
  long n = argc > 2 ? atol(argv[2]) : 3000000, cyc = 0;
  lh5801_model_init();
  FILE *f = fopen(argv[1], "rb"); int c; unsigned a = 0xC000;
  while ((c = fgetc(f)) != EOF) write_mem(a++, c);
  fclose(f);
  lh5801_reset((read_mem(0xFFFE) << 8) | read_mem(0xFFFF));
  struct timespec t0, t1; clock_gettime(CLOCK_MONOTONIC, &t0);
  for (long i = 0; i < n; i++) { int r = lh5801_step(); if (r < 0) break; cyc += r; }
  clock_gettime(CLOCK_MONOTONIC, &t1);
  double s = (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;
  printf("%.0f instr/s, x%.2f real\n", n / s, cyc / s / 1.3e6);
}
```

To profile on macOS, run the benchmark with more instructions, then `sample <pid> 6`.

To measure the emulator's clock, run `make run` for a few seconds. It prints `time N` once per emulated second.
