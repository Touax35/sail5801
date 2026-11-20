# Changelog

## Unreleased

### Strict model and build options

- With no option, the model is strictly the LH5801 of the Sharp manual. Before, `cpu.sail` contained `$define V_REGISTER`, so the V register was always on.
- `V_REGISTER`, `VEJ_ON_INTERRUPT_VECTORS`, `NEW_MNEMONICS` and `LOG_LEVEL_ALL` are `make` variables (0 or 1). They are passed to Sail with `-D`. No source file is edited to change an option.
- `PSH V` (FD B8) and `POP V` (FD 3A) are instructions only with `V_REGISTER=1`. Before, they were always decoded.
- Each combination of options is built in its own directory, `build/<options>/`.

### Speed

- Sail generates the C with `-O`. The temporaries of the C backend are reused instead of a GMP allocation each. The model runs about 9.5 times faster: 623,000 instructions per second instead of 65,600 on the PC-1500 ROM (headless, Apple Silicon). See `PERFORMANCE.md`.
- The emulator no longer calls `SDL_Delay(0)` after each instruction. It runs at the 1.3 MHz of the CPU: after each slice of 13,000 cycles (10 ms) it sleeps until the host clock catches up. Before, it ran at about half the real speed. `--turbo` (`make run TURBO=1`) runs as fast as the host can, about 5 times the real speed.

### Corrections to follow the manual

- `AM1` writes A to TM0..TM7 and 1 to TM8. Before, it set the DISP flip-flop and did not change TM.
- `TTA` sets Z when T is 00. Before, it did not change Z.
- The three interrupt requests are served as in Chapter 2, section 2-3-2: IR0 (non-maskable, FFFC), then IR1 (timer, FFFA), then IR2 (maskable, FFF8). IE gates IR1 and IR2 only. The entry clears the flip-flop of the request that it serves. Before, only IR1 was served and it stayed set.
- `cpu_init` clears IR0 to IR2 and IE, as the RESET pin does.

### PC-1500 emulator

- New key mapping and keyboard (see "PC-1500 emulator" in `README.md`). Several keys can be down at the same time, and a key stays down until its host key is released. Before, only one key was kept and any other SDL event released it.
- Characters typed on the host follow its keyboard layout. Those that need SHIFT on the PC-1500 (`! " # $ % & < > ? : , ; @ ^`) are sent as SHIFT, then the key that carries them.
- F12 is the ON/BREAK key, on PB7 of the LH5810. A running BASIC program stops with `BREAK IN <line>`.
- Ctrl+F12 is the ALL RESET switch. The CPU resets as the RESET pin does (IE, IR0 to IR2, PU and PV reset, P loaded from FFFE and FFFF; the other registers are kept). All the LH5810 registers go to 0. The memory is kept.
- Optional CE-155 8 KB RAM module: `--ce155`, or `make run CE155=1`. The PC-1500 decode then also maps RAM at 3800H-3FFFH and 4800H-5FFFH (S1 to S3). Off by default.
- Extended RAM, a development option that is not a real module: `--xram`, or `make run XRAM=1`. RAM in the open-bus ME0 areas 0000H-3FFFH, 4800H-6FFFH and 8000H-BFFFH. Off by default.
- `--load ADDR,FILE`, or `make run LOAD=ADDR,FILE`: writes FILE into memory before the first instruction. The new host hook `host_mem_ready_c` is called by `main` right after `mem_init`, so the contents are not overwritten, and the ROM's cold start and ALL RESET keep them. Sail's `-b` loads before `mem_init` and is only good for the ROM.
- LH5810: MSK, IF and DDB registers. A rising edge of PB7 in input mode sets IF1. The INT output (IF AND MSK) drives the MI input of the CPU.
- The window shows the whole calculator, laid out after photos of a real PC-1500. Before, it showed red dots and one line of debug text on black.
  - The LCD has the photos' colours, dot pitch and annunciator places. The dots sit on whole screen pixels, so all dots and gaps are equal at any size. The matrix shows 7 rows, as the glass has; row 8 of the display memory is not drawn.
  - Under it, a simplified keyboard: rounded keys at their places, their shifted legends, and their host keys in blue badges. Held keys and ON are drawn pressed.
  - A click on a key presses it until the mouse button is released.
  - The window opens at 1400 x 616, can be resized and keeps its shape.
  - Text is TrueType from the system's fonts, rasterised at the window's resolution (`src/c/pc1500_font.c`, with the vendored `src/c/stb_truetype.h`, public domain or MIT). Without a font the window uses SDL's debug font.
  - The drawing moved from `cpu_main.c` to `src/c/pc1500_view.c`.

### Removed

- The timer countdown in `lh5801_model.c` (TM decreased by 1 each 16 cycles). No source in this repository gives this rule.
- The register accessor functions (`lh5801_get_pc` and so on). Nothing used them.

### Corrections to the C code

- `sprintf_hex_c` wrote the text into the 1-byte string that Sail allocates. It now reallocates the string to the necessary size.
- The JSON file functions accept a file that cannot be opened.
- The emulator stops with a message when SDL cannot create the window, the renderer or the thread.

### Tests

- `make test` runs a headless runner on text test cases (`test/cases*/*.lht`), for the strict model and for the model with the V register.
- `make isa-check` builds the instruction table for each combination of `V_REGISTER` and `NEW_MNEMONICS`, and compares it with `ISA/*.csv`.
- `make list` is headless and stops at the end of the table.
- `test/cases/interrupt.lht`: interrupt priority, IE gating, stack frame and vectors.
