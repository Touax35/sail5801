# Requirements

SPDX-License-Identifier: GPL-3.0-or-later
Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)

These requirements were written in December 2026 from the code and the tests, after the code. They describe what `sail5801` does and must continue to do. The project owner has not yet approved them.

The column "Verified by" names the evidence. "none" means that no test in this repository covers the requirement. "manual" means that a person checks it by hand. [test-report.md](test-report.md) has the results.

## Scope

`sail5801` is a model of the Sharp LH5801 CPU in the Sail language, and an emulator of the PC-1500 that runs the model. The model is the reference for the instruction set in the workspace.

## CPU model

| ID | Requirement | Verified by |
|---|---|---|
| CPU-01 | With no build option, the model must execute only the instructions of the Sharp Technical Reference Manual. | `test/cases/`, `test/cases-strict/`, `make isa-check` |
| CPU-02 | An opcode that is not an instruction must give 0 cycles and change no register except the program counter. | `test/cases/illegal.lht`, `test/cases-strict/` |
| CPU-03 | Each instruction must change the registers, flags and memory as the manual says, and nothing else. | `test/cases/*.lht` |
| CPU-04 | The model must serve IR0, then IR1, then IR2. IE must gate IR1 and IR2 only. | `test/cases/interrupt.lht` |
| CPU-05 | The timer must step once each 64 CPU cycles with the polynomial rule of the manual, and set IR1 at 1FFH. | `test/cases/timer.lht` |
| CPU-06 | `HLT` must stop the CPU until an interrupt is acknowledged. | `test/cases/control.lht` |
| CPU-07 | The RESET pin must clear IE, IR0 to IR2, PU, PV and the stop state, and load P from FFFEH and FFFFH. | none |
| CPU-08 | The model must return the cycle count of each instruction. | part: `load.lht`, `adc.lht`, `stack.lht`, `branch.lht`, `control.lht`, `interrupt.lht`, `timer.lht`. The counts are not compared with the manual |

## Build options

| ID | Requirement | Verified by |
|---|---|---|
| BLD-01 | `V_REGISTER=1` must add the V register instructions, `SIN`, `SDE`, `LIN` and `LDE` on ME1, and `VEJ` F8H to FEH. It must be the only extension of the CPU. | `test/cases-v/`, `make isa-check` |
| BLD-02 | `NEW_MNEMONICS=1` must change the disassembly only. | none |
| BLD-03 | Each combination of options must build in its own directory, without a change to a source file. | `make test` (two combinations) |
| BLD-04 | The committed instruction tables must be the tables that the decoder gives. | `make isa-check` |

## PC-1500 board

| ID | Requirement | Verified by |
|---|---|---|
| BUS-01 | The emulator must decode the ME0 and ME1 spaces as [specification.md](specification.md) "Memory map" says. | part: the session tests |
| BUS-02 | The instruction fetch must go through the address decoder, so that a program runs from the bank that PV and PU select. | `make test-ce150`, `make test-microsd` |
| BUS-03 | A read of an address with no device must give FFH. A write to it must have no effect. | none |
| IO-01 | The emulator must model the LH5810 ports, the interrupt registers MSK and IF, and the INT output to the CPU. | part: the session tests |
| IO-02 | PB5 must be a 64 Hz square wave (the TP output of the clock chip). | none |
| IO-03 | ALL RESET must reset the CPU, the LH5810 and the plugged devices, and keep the memory. | manual. Not met for the CE-158, see [maintenance.md](maintenance.md#known-problems-and-limits) |
| KEY-01 | The keyboard matrix must give the key rows of the column that port A drives. Several keys can be down. | part: the session tests type on it |
| KEY-02 | ON/BREAK must be a level on PB7. | part: the session tests start with ON |

## Emulator

| ID | Requirement | Verified by |
|---|---|---|
| EMU-01 | The emulator must run the original PC-1500 ROM to the BASIC prompt. | `make test-ce150`, `make test-microsd` |
| EMU-02 | It must run without a window, type a text, stop after a number of cycles and report the display and memory. | the session tests |
| EMU-03 | Without `--turbo`, it must run at the 1.3 MHz of the CPU. | manual |
| EMU-04 | The window must show the display, the annunciators and the keyboard, and accept host keys and mouse clicks. | manual |
| EMU-05 | A bad option or a missing ROM must stop the emulator with a message. | none |

## Devices that can be plugged in

| ID | Requirement | Verified by |
|---|---|---|
| CE155-01 | `--ce155` must add RAM at 3800H-3FFFH and 4800H-5FFFH. | none in this repository |
| CE158-01 | `--ce158` must run the original CE-158 ROM and give a serial line to the host. | none in this repository. `lhconf` `make sail-ce158` |
| CE150-01 | `--ce150` must run the CE-150 ROM. `LPRINT`, `COLOR`, `GRAPH` and `LF` must draw on the paper. | `make test-ce150` |
| CE150-02 | `CSAVE` and `CLOAD` must work with a `.cmt` file and with a `.wav` file. | `make test-ce150-cassette` |
| MSD-01 | `--microsd` must run the microSD ROM with an SDHC card on an image file. | `make test-microsd` |
| MSD-02 | A file that the emulator writes on the card must leave a sound FAT32 volume. | `make test-microsd` (`fsck.fat`) |
| MSD-03 | `--microsd` and `--ce150` must each refuse `--xram`. | none |

## Interface for other programs

| ID | Requirement | Verified by |
|---|---|---|
| UCS-01 | A C program must be able to step the model one instruction, read and set the registers and the stop state, without access to the generated C structures. | `make test` (the runner uses this interface) |
| UCS-02 | A C program must be able to take over the memory and the IN port through hooks. | `make test` |
| UCS-03 | uCsim must build the same model from `model.mk`. | manual: `make regress` |

## Quality

| ID | Requirement | Verified by |
|---|---|---|
| QA-01 | `make test` must need no window and no ROM. | `make test` |
| QA-02 | Each source file must have an SPDX license line. | the release check script |
| QA-03 | The ROM images must be read from `../lhconf/rom`. The repository must hold no ROM. | the release check script |
