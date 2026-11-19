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

### Removed

- The timer countdown in `lh5801_model.c` (TM decreased by 1 each 16 cycles) and the interrupt vectors for IR0, IR2 and IR3. No source in this repository gives these rules. The interrupt code is again the code of commit `32bf6d3`.
- The register accessor functions (`lh5801_get_pc` and so on). Nothing used them.

### Corrections to the C code

- New key mapping (see "Emulator keys" in `README.md`). Several keys can be down at the same time, a key stays down until its host key is released, and the IN port drives each strobed column (`src/c/pc1500_keys.c`). Before, only one key was kept and any other SDL event released it. `lh5801_key_matrix()` is removed.
- Digits and punctuation follow the host keyboard layout and are sent as queued taps, with SHIFT first when the PC-1500 needs it.
- When a binary image is loaded (`-b`), the first key sent is DEL, to unlock the model.
- `sprintf_hex_c` wrote the text into the 1-byte string that Sail allocates. It now reallocates the string to the necessary size.
- The JSON file functions accept a file that cannot be opened.
- The emulator stops with a message when SDL cannot create the window, the renderer or the thread.

### Tests

- `make test` runs a headless runner on text test cases (`test/cases*/*.lht`), for the strict model and for the model with the V register.
- `make isa-check` builds the instruction table for each combination of `V_REGISTER` and `NEW_MNEMONICS`, and compares it with `ISA/*.csv`.
- `make list` is headless and stops at the end of the table.
