# Maintenance

SPDX-License-Identifier: GPL-3.0-or-later
Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)

## After a change

| Change | Do |
|---|---|
| A Sail file of the CPU | `make test`. Then in `cpu5801` run `make sync-sail` and `make test`. Then `pc1500/tools/lh5801_lht.sh`. Rebuild uCsim |
| The decoder | `make isa-check`. If the change is intended, `make isa`, then read the difference |
| The PC-1500 board or a device | `make test-ce150`, `make test-microsd`, and `lhconf` `make sail` |
| The microSD ROM or card model | `make -C ../pc1500/devices/microsd1500`, then `make test-microsd` |
| A new option | Update the Makefile help, README.md, CHANGELOG.md and these documents |

The dependency order of the workspace is in `CLAUDE.md`.

## Release

The workspace has a `release` skill and a checklist in `docs/maintenance.md`. A release needs a clean work tree, all verifications passed, and documents that agree with the code. Update [test-report.md](test-report.md) with the run of the release.

## Third-party code

| Part | Where | License | Note |
|---|---|---|---|
| `stb_truetype.h` 1.26 | `src/c/` | Public domain or MIT (text at the end of the file) | A slightly modified copy (Dear ImGui). Search for `[DEAR IMGUI]` |
| Sail runtime and cJSON | From the Sail installation, not in this repository | BSD (Sail), MIT (cJSON) | |
| SDL3, librsvg, cairo, GMP | System libraries | zlib (SDL3), LGPL (librsvg, cairo, GMP) | Linked, not copied |

The files of this repository are GPL-3.0-or-later (see `LICENSE`). The ROM images are not part of it.

## Known problems and limits

| Item | Note |
|---|---|
| The `--ce158-rom*` and `--microsd-rom*` options do nothing without the device option | The emulator gives no message |
| `lh5810_read` and `lh5810_write` keep the unmodelled registers as storage | Marked `TODO` in `pc1500_lh5810.sail` |
| Cycle counts of most instructions are not checked against the manual | See `test/TESTPLAN.md` |
| ALL RESET does not reset the CE-158 | `pc1500_all_reset` (`pc1500_main.sail`) resets the CPU, the LH5810, the CE-150 and the microSD interface. `ce158.c` has no reset function. See IO-03 in `requirements.md` |
| The RESET pin and `NEW_MNEMONICS` have no test | See `requirements.md` |
| The comment in `test/lh5801-regress.py` uses an old repository name | Change when the upstream is renamed |

Open work is in [TODO.md](../../TODO.md).

## Glossary

| Term | Meaning |
|---|---|
| ME0, ME1 | The two memory spaces of the LH5801 |
| PU, PV | Two flip-flops of the CPU. The PC-1500 uses them to switch ROM banks |
| LH5810, LH5811 | I/O controller chips |
| CE-150, CE-155, CE-158 | Sharp printer and cassette, RAM module, RS-232C interface |
| Flat bus | A bus with no address decoder and no device |
| Strict model | The model with no build option |
