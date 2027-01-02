# User guide: the PC-1500 emulator

SPDX-License-Identifier: GPL-3.0-or-later
Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)

## Install and build

1. Install the programs of [PREREQUISITES.md](../../PREREQUISITES.md).
2. Put the repository `lhconf` next to `sail5801`. It holds the ROM images.
3. In `sail5801`, run `make`.

## Start

```sh
make run
```

The window shows `NEW0?:CHECK`. Press F12 (ON), then Delete. Type `NEW0` and press Return. `NEW0` clears the memory and lets the ROM measure it.

To stop a BASIC program, press F12. For the ALL RESET switch, press Ctrl+F12. To quit, close the window.

The host keys are in [README.md](../../README.md#keys). You can also click the keys of the picture. Tab is the PC-1500 SHIFT key.

## Plug in devices

Add the variable to `make run`.

| Device | Command |
|---|---|
| CE-155 RAM module | `make run CE155=1` |
| CE-150 printer and cassette | `make run CE150=1` |
| CE-158 RS-232C | `make run CE158=1` |
| microSD interface | `make run MICROSD=1 MICROSD_CARD=card.img` |
| Run as fast as possible | `make run TURBO=1` |
| Put a file into memory | `make run LOAD=0x3800,prog.bin` |

The CE-150 and the CE-158 can be plugged in together. The CE-150 and the microSD interface cannot be used with `XRAM=1`.

## CE-150 printer

The paper shows in a second window. Type `LPRINT "HELLO"`, `COLOR 2`, or `GRAPH` with `LINE`. Press S in the paper window to save the paper as SVG and PNG. Hold the mouse button on FEED to feed paper.

For the cassette, add `--tape-out FILE.wav` or `--tape-in FILE.wav` to the command line, then use `CSAVE` or `CLOAD`. A tape does not rewind. To read a file again, restart the emulator.

## CE-158 serial line

The emulator prints the name of a pseudo-terminal. `make run` also links it to `/tmp/pc1500-ce158.tty`. Open it with `screen /tmp/pc1500-ce158.tty`. In BASIC:

```
SETCOM 1200,8,N,1
OUTSTAT 0
SETDEV CO
PRINT# "HELLO"
```

## microSD card

1. Make a card image with a FAT32 volume. This needs `dosfstools`:

   ```sh
   mkfs.fat -F 32 -n PC1500 -C card.img 40960
   ```

2. To put files on it, use `mcopy -i card.img FILE ::NAME` (package `mtools`).
3. Start `make run MICROSD=1 MICROSD_CARD=card.img`.

The emulator changes the image. Keep a copy if you need the old content.

| Command | Use |
|---|---|
| `DIR` | List the card. With no program in memory, `DIR` stores the list as a program |
| `DSAVE "NAME"` | Save the program. An existing name gives ERROR 131 |
| `DLOAD "NAME"` | Load a program |
| `DSAVE M "NAME";&4600,&4602` | Save memory |
| `DLOAD M "NAME"` | Load memory |
| `DCMD "S:NAME"` | Delete |
| `DCMD "R:NEW=OLD"` | Rename |
| `DCMD "C:NEW=OLD"` | Copy |
| `DFRE` | Free blocks of 256 bytes |
| `DSTAT$` | Result of the last command |
| `DSAVE V "NAME";A,B$,N(*)` | Save variables. `DLOAD V` loads them |
| `DSAVE P "NAME"` | Save the active program module. `DLOAD P` adds a module |
| `OPEN 1,5,"NAME,S,W"` | Open data file 1 for writing. `R` reads and `A` appends |
| `OPEN 1,5,"NAME,L,80"` | Open a file with records of 80 bytes. `DRECPOS 1,20,1` goes to record 20 |
| `PRINT #-15,1,A$,B` | Write |
| `INPUT #-15,1,A$,B` | Read |
| `CLOSE 1` | Close. A file that you wrote must be closed, or its new data is lost |

Names have the form 8.3. The full list of commands is in `pc1500/devices/microsd1500/doc/SPECIFICATION.md`.

## Problems

| Symptom | Cause and fix |
|---|---|
| `cannot open the ... ROM` | Start from the root of `sail5801`, with `lhconf` next to it. Or give the path with the ROM option |
| `TERMINAL` gives ERROR 51 | You did not type `NEW0` after the start |
| ERROR 132 | The microSD slot is empty. Give `MICROSD_CARD` |
| `make` cannot find Sail | Run `eval $(opam env)`, or pass `SAIL=` and `SAIL_DIR=` |
| The window has a plain 8 by 8 font | No TrueType font was found. See PREREQUISITES.md |
