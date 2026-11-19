# Changelog

## Unreleased

### Strict model and build options

- With no option, the model is strictly the LH5801 of the Sharp manual. Before, `cpu.sail` contained `$define V_REGISTER`, so the V register was always on.
- `V_REGISTER`, `VEJ_ON_INTERRUPT_VECTORS`, `NEW_MNEMONICS` and `LOG_LEVEL_ALL` are `make` variables (0 or 1). They are passed to Sail with `-D`. No source file is edited to change an option.
- `PSH V` (FD B8) and `POP V` (FD 3A) are instructions only with `V_REGISTER=1`. Before, they were always decoded.
- Each combination of options is built in its own directory, `build/<options>/`.

### Corrections to follow the manual

- `AM1` writes A to TM0..TM7 and 1 to TM8. Before, it set the DISP flip-flop and did not change TM.
- `TTA` sets Z when T is 00. Before, it did not change Z.
- The three interrupt requests are served as in Chapter 2, section 2-3-2: IR0 (non-maskable, FFFC), then IR1 (timer, FFFA), then IR2 (maskable, FFF8). IE gates IR1 and IR2 only. The entry clears the flip-flop of the request that it serves. Before, only IR1 was served and it stayed set.
- `cpu_init` clears IR0 to IR2 and IE, as the RESET pin does.

### PC-1500 emulator

- New key mapping and keyboard (see "PC-1500 emulator" in `README.md`). Several keys can be down at the same time, and a key stays down until its host key is released. Digits and punctuation follow the host keyboard layout. Before, only one key was kept and any other SDL event released it.
- F12 is the ON/BREAK key, on PB7 of the LH5810. A running BASIC program stops with `BREAK IN <line>`.
- Ctrl+F12 is the ALL RESET switch. The CPU resets as the RESET pin does (IE, IR0 to IR2, PU and PV reset, P loaded from FFFE and FFFF; the other registers are kept). All the LH5810 registers go to 0. The memory is kept.
- LH5810: MSK, IF and DDB registers. A rising edge of PB7 in input mode sets IF1. The INT output (IF AND MSK) drives the MI input of the CPU.
- The display looks like the PC-1500 LCD: grey-green glass in a silver bezel, dark dots, and the annunciators at their places on the glass (BUSY, SHIFT, カナ, SMALL, DE G RAD, RUN, PRO, RESERVE, DEF, I II III). Before, red dots and one line of debug text on black. The colours, the dot pitch and the places come from two photos of a real display. The matrix shows 7 rows, as the glass has; row 8 of the display memory is not drawn.
- The window shows the whole calculator, after a photo: the display in its panel and, under it, a simplified keyboard with rounded keys at their places, their shifted legends, and their host keys in blue badges. Held keys and ON are drawn pressed. The window can be resized and keeps its shape. The drawing is in `src/c/pc1500_view.c`.
- The LCD dots sit on whole screen pixels: one dot size and one pitch for the whole matrix, rounded for the window size, so that all dots and gaps are equal at any size.
- The keys can be clicked: a key stays down while the mouse button is held, as on the real keyboard.
- Text is TrueType, rasterised at the window's resolution: a condensed bold sans on the keys (Arial Narrow Bold, or Liberation Sans Narrow / DejaVu Sans Condensed on Linux), Arial Bold for the LCD legends. The fonts are the system's; `src/c/stb_truetype.h` (public domain or MIT) is vendored. Without a font the window uses SDL's debug font.

### Removed

- The timer countdown in `lh5801_model.c` (TM decreased by 1 each 16 cycles). No source in this repository gives this rule.
- The register accessor functions (`lh5801_get_pc` and so on). Nothing used them.
- `lh5801_key_matrix()`, replaced by `src/c/pc1500_keys.c`.

### Corrections to the C code

- `sprintf_hex_c` wrote the text into the 1-byte string that Sail allocates. It now reallocates the string to the necessary size.
- The JSON file functions accept a file that cannot be opened.
- The emulator stops with a message when SDL cannot create the window, the renderer or the thread.

### Tests

- `make test` runs a headless runner on text test cases (`test/cases*/*.lht`), for the strict model and for the model with the V register.
- `make isa-check` builds the instruction table for each combination of `V_REGISTER` and `NEW_MNEMONICS`, and compares it with `ISA/*.csv`.
- `make list` is headless and stops at the end of the table.
- `test/cases/interrupt.lht`: interrupt priority, IE gating, stack frame and vectors.
