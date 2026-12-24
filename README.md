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
| `src/c/` | The SDL3 PC-1500 emulator: The files are:<br>`cpu_main.c`: window, events, host key mapping, and the host options (`--ce155`, `--ce158`, `--xram`, `--turbo`, `--load`, `--headless`, `--type`).<br>`ce158.c`: the CE-158 ROM, UART and serial link.<br>`ce150.c`, `ce150_view.c`: the CE-150 ROM, LH5811, plotter model and paper window.<br>`microsd.c`: the card of the microSD interface.<br>`pc1500_view.c`: drawing of the display and the keyboard.<br>`pc1500_font.c`: TrueType text, with the vendored `stb_truetype.h` (public domain or MIT).<br>`pc1500_keys.c`: key matrix, tap queue, ON and ALL RESET.<br>`cpu_rts.c`: hooks between the model and the emulator. |
| `src/ucsim/` | The C interface that steps the model one instruction at a time (`lh5801_model.h`), and the stubs of the emulator's host functions (`rts_stub.c`). uCsim and the tests use it. See [uCsim interface](#ucsim-interface). |
| `doc/` | The instruction descriptions of the Sharp manual, transcribed. |
| `ISA/` | The instruction tables: `lh5801.csv` (strict) and `lh5801v.csv` (`V_REGISTER=1`). |
| `microsd/` | The ROM of the microSD interface: LH5801 sources and the image `microsd1500.rom`. |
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

- A CE-158 RS-232C and printer interface (`--ce158`, or `make run CE158=1`). See "CE-158" below.
- A CE-150 color graphic printer (`--ce150`, or `make run CE150=1`). See "CE-150" below.
- A microSD interface with a FAT32 card (`--microsd IMAGE`, or `make run MICROSD=IMAGE`). See "microSD interface" below.

The LH5810 serial receiver, the printer (except with a CE-150) and the battery indicator are not emulated. With a CE-150 the serial transmitter, the F and G registers and the CL1 clock are (cassette, see "CE-150" below). Of the uPD1990AC clock chip, only its TP output is: a 64 Hz square wave on LH5810 PB5. The ROM counts its edges to measure time. The date and the time are not emulated.

### Options

The emulator takes these options before the Sail options (`-b`, ...):

| Option | `make run` variable | Effect |
|---|---|---|
| `--ce155` | `CE155=1` | Plug in the CE-155 RAM module |
| `--xram` | `XRAM=1` | Extended RAM: 0000H-3FFFH, 4800H-6FFFH and 8000H-BFFFH (development option) |
| `--ce150` | `CE150=1` | Plug in the CE-150 (color graphic printer). Not with `--xram` |
| `--ce150-rom FILE` | `CE150_ROM=FILE` | The 8 KB CE-150 ROM. The default is `../lhconf/rom/ce150/CE-150.ROM` |
| `--ce150-feed FROM,TO` | | Hold the paper feed key from cycle FROM to cycle TO. For a test without a window |
| `--ce150-hold CHAR` | | With `--ce150-feed`: hold the PC-1500 key CHAR from 2 million cycles before the feed key to 2 million cycles after it. `--ce150-hold 0` gives the pen exchange mode |
| `--ce150-print-off` | | The PRINT switch starts on the dot side |
| `--ce150-remote-off` | | The REMOTE switch starts OFF |
| `--printer-svg FILE` | `CE150_SVG=FILE` | Write the paper as an SVG file at exit |
| `--tape-in FILE` | | The cassette that `CLOAD` reads: a tape file (`.cmt`) or a sound file (`.wav`, found by its RIFF header) |
| `--tape-out FILE` | | The cassette that `CSAVE` writes: a `.wav` sound file if the name ends in `.wav`, else a `.cmt` tape file. Written at exit |
| `--tape-rate N` | | Sample rate of a `.wav` output. The default is 11025 |
| `--printer-out FILE` | | Write the plotter packets of `pc1500/devices/ce150/doc/CE150_link.md` to FILE (`-` is stdout) |
| `--ce158` | `CE158=1` | Plug in the CE-158 (RS-232C). The serial line is a pseudo-terminal |
| `--ce158-rom-low FILE` | `CE158_ROM_LOW=FILE` | The 8 KB low bank of the CE-158 ROM (PU = 0). The default is `../lhconf/rom/ce158/CE-158_ROM_SPV_RPU_LOW.bin` |
| `--ce158-rom-high FILE` | `CE158_ROM_HIGH=FILE` | The 8 KB high bank of the CE-158 ROM (PU = 1). The default is `../lhconf/rom/ce158/CE-158_ROM_SPV_SPU_HIGH.bin` |
| `--ce158-rom FILE` | `CE158_ROM=FILE` | One 16 KB image, low bank then high bank, in place of the two banks. Use it for a patched image such as `../lhconf/rom/ce158-patched-birt-bd6a84a/CE-158_ROM_PJA.bin` |
| `--serial-pty LINK` | `CE158_LINK=LINK` | Serial line on a pseudo-terminal. `LINK` is a symbolic link to it |
| `--serial-in FILE` | | Bytes that the CE-158 receives first, before the host link |
| `--serial-out FILE` | | Write the bytes that the CE-158 sends to FILE (`-` is stdout) |
| `--serial-baud N` | | Receive speed of the serial line. The default is 1200 |
| `--microsd IMAGE` | `MICROSD=IMAGE` | Plug in the microSD interface with this card image, or without a card if IMAGE is `none`. Not with `--xram` |
| `--microsd-rom FILE` | `MICROSD_ROM=FILE` | The ROM of the interface. The default is `microsd/microsd1500.rom` |
| `--microsd-read-only` | | The card refuses each write |
| `--turbo` | `TURBO=1` | Run as fast as the host can. Without it, the CPU runs at its 1.3 MHz clock |
| `--load ADDR,FILE` | `LOAD=ADDR,FILE ...` | Write FILE into memory (ME0) at ADDR before the first instruction. Up to 8 |

For tests without a window there are more options:

| Option | Effect |
|---|---|
| `--headless` | No window. The emulator runs until `--max-cycles` or until you stop it |
| `--max-cycles N` | Stop after N CPU cycles |
| `--screen` | With `--max-cycles`: print the display as dots at the end |
| `--dump ADDR,LEN` | With `--max-cycles`: print LEN bytes of ME0 from ADDR at the end. Up to 8 |
| `--serial-out-stop N` | Stop when the CE-158 has sent N bytes |
| `--type TEXT` | Type TEXT on the keyboard. See below |

In the `--type` text:

| Escape | Effect |
|---|---|
| `\n` | ENTER |
| `\o` | Hold ON for a short time |
| `\d` | DEL (SHIFT, then LEFT) |
| `\i` | INS (SHIFT, then RIGHT) |
| `\l` | LEFT |
| `\r` | RIGHT |
| `\c` | CL |
| `\m` | SML (small letters on or off) |
| `\p` | MODE (RUN or PRO) |
| `\v` | RESERVE mode on or off (SHIFT, then MODE) |
| `\1` to `\6` | F1 to F6 |
| `\w` | Wait about 1 million instructions |
| `\s` | Make the `--serial-in` bytes available. If the text has `\s`, the CE-158 receives nothing from the file before it. That is what a host does when it sends after a command has started |

A wait counts from the time a key is queued, not from the time BASIC runs the command. Put a few `\w` after a command that must start before the next step. In `TERMINAL` mode, put `\w\w` between two keys.

After a cold start the ROM shows `NEW0?:CHECK`. Type `\w\o\w\d\wNEW0\n\w` first: wait, press ON, wait, press DEL, wait, then `NEW0`. `NEW0` makes the ROM measure the memory. Without it BASIC has little free memory, and `TERMINAL` stops with ERROR 51.

Sail's own `-b ADDR,FILE` loads before the model's memory initialization, which fills 0000H-7FFFH. So use `-b` only for the ROM. `--load` writes after that initialization, so the contents are in RAM when the CPU starts. The ROM's cold start and ALL RESET leave them in place. For example, `forth/cam5801-12` (`make sail`) puts CamelForth at 3800H this way, and you start it from BASIC with `CALL &3800`.

### CE-158

`--ce158` plugs in a Sharp CE-158. The CE-158 ROM is the original 16 KB image (two 8 KB banks). The CPU sees one bank at 8000H-9FFFH (ME0) while the PV flip-flop is set. The PU flip-flop chooses the bank. The CE-158 LH5811 is at D000H-D1FFH (ME1) and its CDP1854A UART is at D200H-D3FFH (ME1).

These BASIC commands of the CE-158 were checked on the emulator: `SETCOM`, `OUTSTAT`, `SETDEV`, `PRINT#`, `CSAVE M`, `CLOAD M` and `TERMINAL` (both directions).

The serial line is a pseudo-terminal. The emulator prints its name. With `make run CE158=1` it is also at `/tmp/pc1500-ce158.tty` (`CE158_LINK=` changes that). Open it with any terminal program, for example `screen /tmp/pc1500-ce158.tty`. Or use `lhconf/tools/ce158link.py --no-modem`. The pseudo-terminal has no modem lines. The emulated cable holds CTS, DSR and CD on.

A session on the emulator, after a cold start:

```
make run CE155=1 CE158=1
(F12 for ON, then Delete for DEL)
NEW0
SETCOM 1200,8,N,1
OUTSTAT 0
SETDEV CO
PRINT# "HELLO"
```

The text goes out on the pseudo-terminal. For a terminal, type `TERMINAL`. Wait for the menu `Terminal: Ent Aut Quit`, then press F4 ("Ent"). The PC-1500 sends XON (11H). Then each key goes to the host, and each byte from the host shows on the display.

To load a program, type `SETDEV CI` and `CLOAD M`, then send a `CSAVE M` image (for example one made by `lhcom`, see `lhconf`). When the header has an entry address, `CLOAD M` starts the program after the load.

What is modelled, and what is not:

- A byte that the CPU writes to the UART goes to the host at once.
- A byte from the host arrives one character time (10 bits) after the one before. The speed is 1200 baud, or `--serial-baud N`. `SETCOM` does not change it. A byte never arrives before the CPU has read the one before, so the host cannot overrun the UART. The timing matters: the ROM reads the data register while it waits, to drop old bytes.
- The LH5811 timer, its own serial port, the printer (Centronics) port and the UART interrupts are not modelled. The CE-158 ROM polls, so the commands above do not need them.
- The handshake lines read as good: CTS, CD and DSR are on, the battery is good. The baud select inputs PA6 and PA7 read 1. The ROM copies them to SETDEV at its start, and its send routine needs them.
- Set `CE158_TRACE=1` in the environment to print every access to D000H-DFFFH on stderr.

The test of the CE-158 ROM, `lhconf` (`make sail-ce158`), runs on this emulator.

### CE-150

`--ce150` plugs in a Sharp CE-150. Its ROM is at A000H-BFFFH (ME0) while the PV flip-flop is low. Its LH5811 is at B000H-BFFFH (ME1). It can be plugged in together with the CE-158. It cannot be plugged in with `--xram`, because both use 8000H-BFFFH.

The plotter model is a port of the VHDL in `pc1500/devices/ce150`. Port C of the LH5811 drives two stepper rings, the carriage (X) and the paper (Y). A pulse on PB1 lowers the pen and a pulse on PB0 raises it. The ROM tests the home sensor on PB2. The color comes from a model of the pen revolver. The facts and their status are in `pc1500/devices/ce150/doc/CE150_connections.md`.

A session after a cold start:

```
make run CE150=1
(F12 for ON, then Delete for DEL)
NEW0
COLOR 2
LPRINT "HELLO"
```

The CE-150 is drawn in a second window, "CE-150", in the colors of the PC-1500 window. The pen stays on one line at the slot of the printer, and only the carriage moves along it. The paper moves under the pen: a feed pushes it out of the slot, a reverse feed pulls it back. The BASIC command `LF n` feeds n lines, and `LF -n` pulls the paper back. The FEED key only feeds forward. The paper is 58 mm wide (290 plotter steps of 0.2 mm, as in the Sharp service manual). The ROM keeps the pen in a range of 216 steps (43.2 mm, 36 characters of the smallest size), with 5 mm of blank paper on the left and 9.8 mm on the right. The paper can go back by 10 cm (500 steps), as on the real printer. Ink beyond the edge is not shown. Press S in that window to save `ce150-paper.svg` and `ce150-paper.png` in the current directory. With `--headless`, use `--printer-svg FILE`. The test of the printer without a window:

```
build/strict/cpu_sail --headless --turbo --ce150 --printer-svg a.svg \
  --type '\w\o\w\d\wNEW0\n\w\w\wLPRINT "A"\n\w\w\w\w\w\w\w\w' \
  --max-cycles 60000000 -b 0xC000,../lhconf/rom/pc1500/PC-1500.ROM
```

What is modelled, and what is not:

- The ROM, the LH5811 registers, the plotter, the pen up and down, the color, the home sensor and PB6 (battery good).
- The three controls of the case, drawn in the CE-150 window. Hold the mouse button on FEED to feed the paper. Click the PRINT switch or the REMOTE switch to move it.
  - The FEED key is PB7 of the LH5811. It reads 0 when released and 1 when pressed (10K pull-down, the key to the supply: Sharp service manual, circuit diagram). A rising edge sets IF1. INT is IF and MSK, and it goes to the IRQ input of the LH5810 of the PC-1500, which sets IF0 and raises the maskable interrupt. The ROM does the rest: it feeds the paper while the key is held. The pen exchange mode of the manual works the same way: hold the `0` key of the PC-1500 and press FEED, the pen holder goes to the left margin, rotates and stops at the right margin. FEED again selects the next pen, and CL with FEED leaves the mode.
  - The PRINT switch is PA5, 1 in position P. In position P, a manual calculation in RUN mode is printed. On the dot side it is not. `LPRINT`, `LLIST` and `LINE` print in both positions.
  - The REMOTE switch is OFF or ON. When it is OFF, the PC-1500 does not control the relay of the tape recorder, so the tape runs for the data as if you played it by hand.
- The cassette. See "Cassette" below.
- Not modelled: the pen change and paper feed mechanics (the ROM drives the motors), the battery and the charger.
- `make test-ce150` runs six sessions without a window (`LPRINT`, `COLOR 2`, `COLOR 3`, `GRAPH` with `LINE`, `LF 2` and `LF -2`) and checks the colors and the box of the paper. It takes about 3 minutes and needs the ROMs.
- Set `CE150_TRACE=1` in the environment to print every access to B000H-BFFFH on stderr.

#### Cassette

`CSAVE` and `CLOAD` work with a CE-150. The CE-150 ROM does both in software, with the serial transmitter of the PC-1500 LH5810:

- `CSAVE` writes each byte to the L register (F006H). The transmitter sends 1 start bit, 8 data bits and 2 stop bits. With F6 set, the output is the tone FX (2.5 kHz) for a 1 and the tone FY (1.25 kHz) for a 0. The model takes the bytes at the L register.
- `CLOAD` reads the cassette input on PB2 (F00FH bit 2) and times the pulses with the clock input CL1 (bit 7 of F00AH). On the PC-1500 CL1 is tied to the serial clock output CL0. The model makes both: PB2 from the tape, and CL1 as the divided clock that RS4 (F004H) resets.
- The tape motor is a relay on PA1 (start) and PA2 (stop). The tape moves only while the motor runs, and it does not rewind. Start a new session to read a file again.

The tape file has two levels. The lower level is the tape of bytes, the `.cmt` file: the header `CMT1`, G and F (6 bytes), then 3 bytes for each byte of the tape. These are the number of idle bit times before the byte (16 bit, low byte first) and the byte. The idle times keep the long tone before the first block (about 8 seconds on a CSAVE). The upper level is the sound file, the `.wav` file. This is the format of the Pocket-Tools (`WAV2BIN`, `BIN2WAV`) and of the library of www.pc1500.com. See the page "how to transfer programs to/from a PC". The model reads 8 and 16 bit PCM from 4000 Hz up and uses the first channel. It writes 8 bit mono at 11025 Hz or `--tape-rate`. A sound file that was recorded with a sound card needs a clean signal. A very noisy file may give bytes that the ROM refuses, so use WAV2BIN and BIN2WAV to clean it, as the page says.

```
build/strict/cpu_sail --headless --turbo --ce150 --tape-out prog.wav \
  --type '\w\o\w\d\wNEW0\n\w\w\w10 PRINT "HI"\n\w\wCSAVE "X"\n\w\w\w\w\w\w\w\w' \
  --max-cycles 100000000 -b 0xC000,../lhconf/rom/pc1500/PC-1500.ROM
make run CE150=1   (add --tape-in FILE.wav to the command line to CLOAD a program)
```

`make test-ce150-cassette` saves a program to a `.cmt` file and to a `.wav` file, loads each in a new session, and compares the program memory. If `../www.pc1500.com/hanoi.zip` is there, it also loads that sound file. `CE150_TRACE=1` prints the writes to the serial registers and the motor relay.

### microSD interface

`--microsd IMAGE` plugs in a microSD interface. It is a design of its own, not a Sharp product. BASIC gets commands to save and load files on a FAT32 card. The names and the arguments follow the floppy interface of TRAMsoft.

```
truncate -s 64M card.img
mkfs.fat -F 32 -s 1 -n PC1500 card.img
make run MICROSD=card.img
```

A PC can read and write the image too, for example with mtools (`mcopy -i card.img PROG.BAS ::`), but not while the emulator runs.

| Command | Effect |
|---|---|
| `DSAVE "name"` | Save the program. In RESERVE mode, save the reserve memory |
| `DSAVE M "name",begin,end[,start]` | Save memory |
| `DLOAD "name"` | Load a program, or in RESERVE mode the reserve memory |
| `DLOAD M "name"[,begin]` | Load memory. Without `begin`, a file with a start address then runs |
| `DVERIFY` | As `DLOAD`, but compare with the memory |
| `DCHAIN "name"[,line]` | In a program: load another program and run it. The variables stay |
| `DIR` | Show the files one by one: ENTER for the next, another key to stop |
| `DIR$ n` | The line of file n. 0 is the volume label, and the line after the last file is the free space |
| `DFRE 0` | The free space in KB |
| `DSTAT$` | The result of the last command, such as `62,FILE NOT FOUND,18,00` |
| `DCMD "S:name"`, `DCMD "R:new=old"` | Delete files, rename a file. `S:` takes `*` and `?` |
| `DCMD "I"`, `DEFDISK 0` | Start the card again. Accepted, no effect |

Names are 8.3 names in the root folder. An error is one of ERROR 128 (other file type, or DVERIFY found a difference), 129 (not enough memory), 130 (reading), 131 (writing) and 132 (no card). `DSTAT$` tells more. Files start with the 27-byte header that the CE-158 uses.

The hardware, in `src/sail/pc1500_microsd.sail`:

| Addresses | Contents |
|---|---|
| ME0 8000H-99FFH, PV low | ROM (6.5 KB): `microsd/`. The table of the commands is at 8800H, table number 15 |
| ME0 9A00H-9FFFH, PV low | RAM (1.5 KB): two sector buffers and the variables |
| ME1 C000H-CFFFH | An LH5810. A serial port for the card is connected to its ports |

These addresses are free beside a CE-150 and a CE-158. The serial port sends the byte of port B when PC2 changes and gives the answer on port A. PC0 selects the card, PC1 is the high speed, PC3 clears the CRC, CL1 tells that the CRC is right, and IRQ that the byte is done. In the model a byte takes no time.

The card (`src/c/microsd.c`) is an SDHC card in SPI mode. It knows CMD0, 8, 13, 16, 17, 24, 55, 58, 59 and ACMD41.

`make test-microsd` runs BASIC sessions without a window and checks the display and the card image (`fsck.fat`). It takes about 3 minutes and needs the PC-1500 ROM, dosfstools and mtools. To build the ROM again after a change, run `make -C microsd`. It needs `as5801` and `aslink` of ASLH5801.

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
