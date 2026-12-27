# Design

SPDX-License-Identifier: GPL-3.0-or-later
Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)

## Overview

Sail compiles the model to C. A top file picks the bus, and C code supplies memory, devices and the user interface.

```
                 src/sail/cpu_*.sail           the LH5801
                        |
        +---------------+------------------+
        |               |                  |
   lh5801.sail      pc1500.sail         list.sail
   bus_flat.sail    pc1500_*.sail       instruction table
        |               |
   src/ucsim        src/c (SDL3 emulator and devices)
   (uCsim, tests)
```

## Layers

| Layer | Files | Responsibility |
|---|---|---|
| CPU | `cpu_core*.sail`, `cpu_types*`, `cpu_function*`, `cpu_access`, `cpu_instruction`, `cpu_step`, `cpu_model` | Registers, decode, execute, interrupts, timer. It knows no address map |
| Disassembly and trace | `cpu_string*`, `cpu_asm*`, `cpu_debug*`, `cpu_config` | Mnemonics, options, PockEmul trace |
| Bus | `bus_flat.sail` or `pc1500_bus.sail` | `bus_data`, `bus_store`, `in_port_select` |
| Board | `pc1500_h`, `pc1500_lh5810`, `pc1500_main` | LH5810, ALL RESET, run loop |
| Host runtime | `cpu_mem.c`, `cpu_rts.c`, `lh5801_hooks.h` | Memory, hooks, pacing, host options |
| Devices | `ce150*.c`, `ce158.c`, `microsd.c` | One file or group for each device |
| User interface | `cpu_main.c`, `pc1500_view.c`, `pc1500_keys.c`, `pc1500_font.c`, `ce150_view.c` | Options, window, keyboard |

The board defines three functions and the CPU calls only them. Thus the same CPU runs on a flat bus for the tests and uCsim, and on the PC-1500 decoder for the emulator. The choice is made at build time.

## Address decoding

`pc1500_bus.sail` follows the chips of the machine: two TC40H139 and one TC40H138 decoders give the chip selects, and `decode_region` turns them into a region. The regions for the devices come first in the Y2 area (8000H-BFFFH), in this order: CE-158, CE-150, microSD, extended RAM. The CE-158 uses PV=1 and the microSD uses PV=0, so their ROMs do not overlap. The decoder also serves the instruction fetch, so bank switching works for code. This costs speed (see [PERFORMANCE.md](../../PERFORMANCE.md)).

## One step

1. Serve a pending interrupt.
2. If `HLT` stopped the CPU, advance the timer by 1 cycle and return.
3. Fetch the opcode, and a second byte after FDH.
4. Decode and execute. Advance the timer by the cycles.

The run loop (`cpu_run`) then applies the host inputs (ALL RESET, ON/BREAK), advances the clock chip output and the devices, and sleeps once each 13,000 cycles to hold 1.3 MHz.

## Threads

The window runs in the main thread and the model in a second thread. They share two things: the display buffer, and the keyboard state of `pc1500_keys.c`. Held keys and a queue of taps are combined. A tap stays down until the ROM scanned its column 24 times, then up for 24 scans. Thus typing follows the emulated speed.

The CE-150 paper is read from the window thread while the emulator thread writes it. `ce150.c` protects it with a mutex.

## Devices

A device has four parts:

1. a `lh5801_xxx()` flag that says if it is plugged in,
2. Sail declarations of its read, write and reset functions in `pc1500_h.sail`,
3. a region in `pc1500_bus.sail`,
4. a C file that holds its state.

The Sail decoder decides which address goes to the device. The C file decides what the device does. A device that needs time gets a tick function with the cycle count.

The serial registers of the PC-1500 LH5810 stay in Sail. With a CE-150 they call the cassette functions of `ce150_cmt.c`.

The microSD model is the C twin of the VHDL card model `pc1500/devices/microsd1500/tb/sd_card_model.vhd`, without its fault injection. The LH5810 register behavior in `microsd.c` is separate from the PC-1500 LH5810 of the Sail code.

## Build

Each set of options has its own directory `build/<options>/` with three models: `emu/` (no symbol prefix), `model/` (prefix `lh_`, for tests) and `list/` (instruction table). Sail runs with `-O`.

## Design decisions

| Decision | Reason |
|---|---|
| Strict manual behavior by default, extensions by option | The model is the reference for the other repositories |
| Devices in C, not in Sail | They are host behavior (files, windows, serial lines), not CPU semantics |
| Registers reached by number through `model_reg_get` and `model_reg_set` | uCsim does not depend on the names that Sail generates |
| ROM images outside the repository | One copy in `lhconf/rom` |
