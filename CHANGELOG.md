# Changelog

## Unreleased

### microSD interface

- The emulator can plug in the microSD interface of `pc1500/devices/microsd1500`: `--microsd`, `--microsd-card`, or `make run MICROSD=1`. Its ROM (built by `microsd1500`) is at 8000H-9FFFH (ME0, PV low, bank by PU). Its LH5810 and RAM are at 9000H-9FFFH (ME1). The card is an SDHC card on an image file.
- `make test-microsd` runs BASIC sessions on FAT32 images.
- The sessions cover the data files (`OPEN` to `DSHOW$`) and the `P` and `V` forms of `DSAVE`. `JOBS=n` sets how many run at once.
- The RAM of the interface holds any values at power-on, as on a real board.

### Removed

- The TRAMsoft Parallel/Floppy Interface (`--tram`, `TRAM=1`) and the VC 1541 drive emulation. The microSD interface replaces them.

### Documents

- New: `doc/project/` with requirements, specification, design, user guide, application manual, test report and maintenance.
- Corrected: zlib in `PREREQUISITES.md`, the timer tests, the cases with cycle counts, the LH5810 reset and `lh5801_reset`. ALL RESET does not reset the CE-158: listed as a known problem.

### CE-150

- The emulator can plug in a CE-150 color graphic printer: `--ce150`, or `make run CE150=1`. The original ROM runs at A000H-BFFFH (ME0, PV low). The LH5811 is at B000H-BFFFH (ME1). The plotter model is a port of the VHDL in `pc1500/devices/ce150`. `LPRINT`, `COLOR` and `GRAPH` work. The paper is drawn in a second window, and `--printer-svg` writes it as an SVG file. `--printer-out` writes the packets of the nano link. The cassette works too (`--tape-in`, `--tape-out`, `--tape-rate`): the LH5810 serial transmitter with the FX and FY tones, the CL1 clock and the cassette input PB2 are modelled for the CE-150 ROM. The tape is a `.cmt` file of bytes, or a `.wav` sound file as made by the Pocket-Tools. A real sound file of www.pc1500.com loads.

### CE-158

- The emulator can plug in a CE-158 RS-232C and printer interface: `--ce158`, or `make run CE158=1`. The original ROM runs at 8000H-9FFFH (ME0, PV set, bank by PU). The LH5811 and the CDP1854A UART are at D000H-DFFFH (ME1). The serial line is a pseudo-terminal, or a file (`--serial-in`, `--serial-out`). Received bytes come at 1200 baud (`--serial-baud`). There are no UART interrupts.
- PB5 of the LH5810 is now the TP output of the uPD1990AC clock chip, a 64 Hz square wave. Before, it never changed, and a ROM routine that counts its edges (the CE-158 `TERMINAL` menu) waited for ever.
- Test options: `--headless`, `--max-cycles`, `--screen`, `--dump`, `--serial-out-stop` and `--type`.

### Strict model and build options

- With no option, the model is strictly the LH5801 of the Sharp manual. Before, `cpu.sail` contained `$define V_REGISTER`, so the V register was always on.
- `V_REGISTER`, `NEW_MNEMONICS` and `LOG_LEVEL_ALL` are `make` variables (0 or 1). They are passed to Sail with `-D`. No source file is edited to change an option.
- `V_REGISTER=1` is the only CPU extension. It adds:
  - the V register instructions. `PSH V` (FD B8) and `POP V` (FD 3A) are among them. Before, they were always decoded.
  - `SIN`, `SDE`, `LIN` and `LDE` on ME1 (`FD 41` to `FD 77`), which lhTools decodes as `STI#`, `STD#`, `LDI#` and `LDD#`. The model gives them the ME0 cycle count + 4, like the other ME1 instructions.
  - `VEJ` F8, FA, FC and FE. The separate option `VEJ_ON_INTERRUPT_VECTORS` is removed.
- `ISA/` has two tables: `lh5801.csv` (strict) and `lh5801v.csv` (`V_REGISTER=1`). The `NEW_MNEMONICS` tables are no longer committed. `make list NEW_MNEMONICS=1` prints them.
- Each combination of options is built in its own directory, `build/<options>/`.
- The PockEmul trace is compiled only with `LOG_LEVEL_ALL=1`. This applies to the Sail and the C code. Before, the emulator always opened `pockemul.json`, and it printed a warning when the file was missing.

### Speed

- Sail generates the C with `-O`. The temporaries of the C backend are reused instead of a GMP allocation each. The model runs about 9.5 times faster: 623,000 instructions per second instead of 65,600 on the PC-1500 ROM (headless, Apple Silicon). See `PERFORMANCE.md`.
- The emulator no longer calls `SDL_Delay(0)` after each instruction. It runs at the 1.3 MHz of the CPU: after each slice of 13,000 cycles (10 ms) it sleeps until the host clock catches up. Before, it ran at about half the real speed. `--turbo` (`make run TURBO=1`) runs as fast as the host can, about 5 times the real speed.

### Corrections to follow the manual

- The instruction fetch goes through the address decoder, as a data read does. Before, it read the ME0 memory directly, so a program in a bank that PV/PU select (CE-158 at 8000H-9FFFH) ran from the wrong memory. On the PC-1500 the model runs at 349,000 instructions per second instead of 623,000. With flat memory (uCsim, the tests) the speed does not change.

- `AM1` writes A to TM0..TM7 and 1 to TM8. Before, it set the DISP flip-flop and did not change TM.
- `TTA` sets Z when T is 00. Before, it did not change Z.
- The three interrupt requests are served as in Chapter 2, section 2-3-2: IR0 (non-maskable, FFFC), then IR1 (timer, FFFA), then IR2 (maskable, FFF8). IE gates IR1 and IR2 only. The entry clears the flip-flop of the request that it serves. Before, only IR1 was served and it stayed set.
- `cpu_init` clears IR0 to IR2 and IE, as the RESET pin does.
- The timer counts. TM steps once every 64 CPU cycles with the polynomial rule of Chapter 2, section 2-3-1. The rule is bit 0 XOR bit 4 into bit 8, then shift right. Reaching 1FF sets IR1. 000 does not count. Before, TM only held what `AM0`/`AM1` wrote, so the timer interrupt never came. The PC-1500 ROM needs it: it waits with `AM0`, `SIE`, `HLT` at E2A2.
- `HLT` stops the CPU until an interrupt is acknowledged (IR0, or IR1 and IR2 when IE is set). The interrupt pushes the address after `HLT`. While stopped, a step fetches nothing and counts 1 cycle. A masked request does not release the CPU. `cpu_init` and the RESET pin clear the stop state. Before, `HLT` ran as `NOP`. The state is model register E (`HALT`), and the test runner can set and check it.

### PC-1500 emulator

- New key mapping and keyboard (see "PC-1500 emulator" in `README.md`). Several keys can be down at the same time, and a key stays down until its host key is released. Before, only one key was kept and any other SDL event released it.
- Characters typed on the host follow its keyboard layout. Those that need SHIFT on the PC-1500 (`! " # $ % & < > ? : , ; @ ^`) are sent as SHIFT, then the key that carries them.
- F12 is the ON/BREAK key, on PB7 of the LH5810. A running BASIC program stops with `BREAK IN <line>`.
- Ctrl+F12 is the ALL RESET switch. The CPU resets as the RESET pin does (IE, IR0 to IR2, PU and PV reset, P loaded from FFFE and FFFF). The CPU keeps the other registers. The LH5810 registers that are modelled go to 0. The memory is kept.
- Optional CE-155 8 KB RAM module: `--ce155`, or `make run CE155=1`. The PC-1500 decode then also maps RAM at 3800H-3FFFH and 4800H-5FFFH (S1 to S3). Off by default.
- Extended RAM, a development option that is not a real module: `--xram`, or `make run XRAM=1`. RAM in the open-bus ME0 areas 0000H-3FFFH, 4800H-6FFFH and 8000H-BFFFH. Off by default.
- `--load ADDR,FILE`, or `make run LOAD=ADDR,FILE`: writes FILE into memory before the first instruction. The new host hook `host_mem_ready_c` is called by `main` right after `mem_init`, so `mem_init` does not overwrite the contents. The ROM's cold start and ALL RESET keep them. Sail's `-b` loads before `mem_init`, so use it only for the ROM.
- LH5810: MSK, IF and DDB registers. A rising edge of PB7 in input mode sets IF1. The INT output (IF AND MSK) drives the MI input of the CPU.
- The window shows the whole calculator, laid out after photos of a real PC-1500. Before, it showed red dots and one line of debug text on black.
  - The LCD has the photos' colors, dot pitch and annunciator places. The dots sit on whole screen pixels, so all dots and gaps are equal at any size. The matrix shows 7 rows, as the glass has. Row 8 of the display memory is not drawn.
  - Under it, a simplified keyboard: rounded keys at their places, their shifted legends, and their host keys in blue badges. Held keys and ON are drawn pressed.
  - A click on a key presses it until the mouse button is released.
  - The window opens at 1400 x 616, can be resized and keeps its shape.
  - Text is TrueType from the system's fonts, rasterized at the window's resolution (`src/c/pc1500_font.c`, with the vendored `src/c/stb_truetype.h`, public domain or MIT). Without a font the window uses SDL's debug font.
  - The drawing moved from `cpu_main.c` to `src/c/pc1500_view.c`.

### CPU and PC-1500 split

- The Sail sources are in three parts: the LH5801 (`cpu_*.sail`), the flat bus (`bus_flat.sail`) and the PC-1500 (`pc1500_*.sail`: address decoder, LH5810, display, ALL RESET, run loop, `main`). A top file picks the bus: `lh5801.sail` (uCsim, the tests), `pc1500.sail` (the emulator), `list.sail` (the instruction table). `cpu.sail` and `cpu_bus.sail` are gone.
- The board defines `bus_data`, `bus_store` and `in_port_select`. The CPU adds the log entries (`bus_read`, `bus_write`). The RESET pin is `cpu_reset_pin`. ALL RESET is `pc1500_all_reset` (RESET pin, then the LH5810).
- The runtime switch `lh5801_flat_mem()` is no longer read: the bus is chosen at build time. `lh5801_set_flat_mem` stays, with no effect, for its callers.
- `lh5801_model_init` writes the PC-1500 start image of ME0 itself (it called the Sail `mem_init`, which is now in the PC-1500 part).
- `model.mk` gives the top file and the `--c-preserve` list of the flat-bus model, for this Makefile and for uCsim's `Makefile.in`.
- No change of behavior:
  - 3 million PC-1500 ROM instructions end in the same registers, cycle count and memory on both buses.
  - `make test` and the ISA tables pass.
  - lhconf's `sail.txt` and `sail-ce158.txt` streams are byte-identical.
  - The uCsim smoke regression passes.

### uCsim interface

- `src/ucsim/lh5801_model.c` no longer reads or writes the fields of the generated `cpu_state` (`zcpu.zPC` …). It calls `model_reset`, `model_reg_get` and `model_reg_set`, new in `src/sail/cpu_model.sail`, which take a register by number. A change in `cpu_state` no longer breaks uCsim. Sail keeps these functions with `--c-preserve` (list in `model.mk`).
- The generated C depends on the Makefile, so a change of Sail flags rebuilds it.

### Removed

- The timer countdown in `lh5801_model.c` (TM decreased by 1 each 16 cycles). No source in this repository gives this rule.
- The register accessor functions (`lh5801_get_pc` and so on). Nothing used them.

### Corrections to the C code

- `sprintf_hex_c` wrote the text into the 1-byte string that Sail allocates. It now reallocates the string to the necessary size.
- The JSON file functions accept a file that cannot be opened.
- The emulator stops with a message when SDL cannot create the window, the renderer or the thread.

### Tests

- `make test` runs a headless runner on text test cases (`test/cases*/*.lht`), for the strict model and for the model with the V register.
- `make isa-check` builds the strict and the `V_REGISTER=1` instruction tables and compares them with `ISA/*.csv`.
- `make list` is headless and stops at the end of the table.
- `test/cases/interrupt.lht`: interrupt priority, IE gating, stack frame and vectors.
