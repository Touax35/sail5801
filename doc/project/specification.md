# Specification

SPDX-License-Identifier: GPL-3.0-or-later
Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)

This document gives the external behavior of `sail5801`. The command line options are in [README.md](../../README.md#options). The C interface is in [application-manual.md](application-manual.md).

## CPU

The instruction set is that of the Sharp PC-1500 Technical Reference Manual, transcribed in [doc/](..). [ISA/](../../ISA/README.md) lists the decoder output for each opcode.

| State | Size | Note |
|---|---|---|
| P, S, X, Y, U | 16 bits | V exists only with `V_REGISTER=1` |
| A | 8 bits | |
| T | 8 bits | H bit 4, V bit 3, Z bit 2, IE bit 1, C bit 0 |
| TM | 9 bits | Timer |
| IN | 8 bits | Input port |
| PU, PV, DISP | 1 bit each | Flip-flops |
| IR | 4 bits | Interrupt requests IR0 to IR2 are used |
| HALT | 1 bit | Set by `HLT` |

There are two 64 KB memory spaces, ME0 and ME1. Code addresses and vectors are high byte first.

| Vector | Address |
|---|---|
| Reset | FFFEH |
| Non-maskable interrupt (IR0) | FFFCH |
| Timer interrupt (IR1) | FFFAH |
| Maskable interrupt (IR2) | FFF8H |

An interrupt pushes T, clears IE, pushes P and jumps through the vector. The model counts no cycles for this entry, because the manual gives none. The flip-flop of the served request is cleared.

The timer steps once each 64 CPU cycles: bit 0 XOR bit 4 goes to bit 8, then TM shifts right. The value 000H does not step. The value 1FFH sets IR1.

A step returns the cycle count. 0 means an illegal opcode. A negative value means that the decode failed. While `HLT` stops the CPU, a step returns 1 and fetches nothing.

Differences from the manual are in [README.md](../../README.md#known-differences-from-the-manual).

## Memory map of the PC-1500 emulator

A device row applies only when the option of the device is on. ME0 unless stated.

| Range | Use |
|---|---|
| 0000H-3FFFH | Module area. Empty. CE-155: 3800H-3FFFH is RAM |
| 4000H-47FFH | User RAM |
| 4800H-5FFFH | Empty. CE-155: RAM |
| 6000H-6FFFH | Empty |
| 7000H-77FFH | Display RAM, mirrored every 512 bytes onto 7600H-77FFH |
| 7800H-7BFFH | System RAM |
| 7C00H-7FFFH | Empty |
| 8000H-9FFFH | Empty. CE-158 ROM while PV is 1. microSD ROM while PV is 0 |
| A000H-BFFFH | Empty. CE-150 ROM while PV is 0 |
| C000H-FFFFH | System ROM |
| ME1 9000H-97FFH | microSD: LH5810, 16 registers, repeated |
| ME1 9800H-9FFFH | microSD: 2 KB RAM |
| ME1 B000H-BFFFH | CE-150: LH5811 |
| ME1 D000H-D1FFH | CE-158: LH5811 |
| ME1 D200H-D3FFH | CE-158: CDP1854A UART |
| ME1 DE00H | CE-158: interrupt identification, reads 80H |
| ME1 F000H-FFFFH | PC-1500 LH5810, register number in A0-A3 |

`--xram` also puts RAM at 0000H-3FFFH, 4800H-6FFFH and 8000H-BFFFH. It is for development only, and it is not a real module.

A read of an empty address gives FFH. A write to an empty address or to ROM has no effect.

At the start, the emulator fills ME0 with FFH from 0000H to 7C00H and with 00H from 7C01H to 7FFFH. Then it applies `--load`, clears the LH5810 and jumps through the reset vector.

## PC-1500 LH5810

| RS | Register | Access | Note |
|---|---|---|---|
| 8 | OPC | read, write | |
| AH | MSK | read, write | Write keeps bits 0-3. Read gives CL1, SD1, PB7 and IRQ in bits 7-4 |
| BH | IF | read, write | IF0 (IRQ) and IF1 (PB7) are written. IF3 (transmitter done) is set by the CE-150 cassette |
| CH | DDA | read, write | |
| DH | DDB | read, write | |
| EH | OPA | read, write | |
| FH | OPB | read, write | PB7 is the ON key when it is an input. PB5 is the 64 Hz TP wave. PB2 is the cassette input with a CE-150 |
| 0-7, 9 | others | read, write | Plain storage, not modelled. With a CE-150, RS 4 to 7 and 9 serve the cassette |

IF0 is set by a rising edge of IRQ, which is the INT output of the CE-150. IF1 is set by a rising edge of PB7 when PB7 is an input. INT is (IF AND MSK) of bits 0-3, and a rising edge of INT sets IR2 of the CPU. RESET clears registers 8 and AH to FH. Without a CE-150, registers 0-7 and 9 are plain storage, and RESET does not change them.

Without a CE-150, CL1 and SD1 read 0.

## Keyboard and display

Port A drives the eight key columns: the `IN` instruction reads the rows of the columns that DDA selects. The key matrix is in `src/c/pc1500_keys.h`. ON/BREAK is not in the matrix. It is the level of PB7.

The display is the RAM at 7600H-764FH and 7700H-774FH. The window shows a 156 by 7 dot matrix and the annunciators.

## CE-155

`--ce155` adds 8 KB of RAM: 2 KB at 3800H-3FFFH and 6 KB at 4800H-5FFFH.

## CE-158

The ROM is 16 KB in two 8 KB banks. PU chooses the bank.

| Part | Behavior |
|---|---|
| UART transmit | A byte goes to the host at once |
| UART receive | A byte arrives one character time after the previous one, at `--serial-baud` (default 1200), and not before the CPU read the previous one |
| LH5811 | Ports A and B read back output bits. PA6 and PA7 read 1. The other registers are storage |
| Not modelled | LH5811 timer and serial port, printer port, UART interrupts |

## CE-150

The ROM is 8 KB. The LH5811 drives the plotter: port C drives the two stepper motors, PB0 raises the pen, PB1 lowers it, PB2 is the home sensor, PB6 reads 0 (battery good), PB7 is the feed key, and PA5 is the PRINT switch. The paper is 58 mm wide, and the plotting range is 216 steps of 0.2 mm. The paper can go back 500 steps.

The cassette is a `.cmt` file of bytes, or a `.wav` file (PCM, 8 or 16 bits, 4000 Hz or more, first channel). Output `.wav` files are 8 bits, mono, 11025 Hz or `--tape-rate`.

Not modelled: the pen change mechanics, the paper feed mechanics, the battery and the charger. The tape does not rewind.

## microSD interface

The hardware and the BASIC commands are specified in `pc1500/devices/microsd1500/doc/SPECIFICATION.md`. This section gives what the emulator does.

| Register | Behavior |
|---|---|
| OPB (PB) | Byte to send |
| OPA (PA) | Byte received |
| OPC bit 0 | 1 selects the card |
| OPC bit 2 | Each change transfers one byte |
| OPC bit 3 | 1 clears the CRC |
| MSK bit 4 | Ready. Always 1, because a transfer takes no time here |
| MSK bit 7 | 1 when the CRC16 of the received bytes is 0 |

The card is an SDHC card in SPI mode. It accepts CMD0, CMD8, CMD13, CMD16, CMD17, CMD24, CMD55, CMD58 and ACMD41. It reports ready at the fourth ACMD41. It answers other commands with "illegal command". A card image that the host cannot write gives a write error. The speed bit PC1 has no effect.

The ROM does not support all commands of the specification yet. See the status table in `pc1500/devices/microsd1500/README.md`.

## Files of the host

| File | Read or written by |
|---|---|
| `../lhconf/rom/pc1500/PC-1500.ROM` | `make run` (`ROM_FILE=`) |
| `../lhconf/rom/ce150/CE-150.ROM` | `--ce150` |
| `../lhconf/rom/ce158/CE-158_ROM_SPV_{RPU_LOW,SPU_HIGH}.bin` | `--ce158` |
| `../lhconf/rom/microsd1500/microsd1500_{low,high}.bin` | `--microsd` |
| Card image | `--microsd-card`. The emulator changes it |
| `ce150-paper.svg`, `ce150-paper.png` | Key S in the paper window, in the current directory |
| `pockemul.json` | `LOG_LEVEL_ALL=1` only |

The default paths are relative to the current directory, so start the emulator from the root of the repository or give the paths.

## Environment variables

| Variable | Effect |
|---|---|
| `CE158_TRACE` | Print each access to the CE-158 registers on stderr |
| `CE150_TRACE` | Print accesses of the CE-150 and the cassette on stderr |
