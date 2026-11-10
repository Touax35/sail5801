# sail-lh5801: LH5801 CPU Model in Sail

![Test](https://github.com/lionel-/CCLH5801/actions/workflows/test.yml/badge.svg)

SPDX-License-Identifier: GPL-3.0-or-later  
Copyright (C) 2026 Lionel Tchernatinsky

## Prerequisites

- **Sail**: `opam install sail`
- **GMP**: `brew install gmp` (or `apt-get install libgmp-dev` on Linux)
- **SDL3**: `brew install SDL3` (or `apt-get install libsdl3-dev` on Linux)

## Usage

**Emulator:**
```bash
make clean && make && make run
```

**ISA listing** (see [ISA/README.md](ISA/README.md)):
```bash
make clean && make list | grep '^...,' | sort > lh5801.csv
```

**Tests:**
```bash
make test
```

| Key | PC-1500 Key |
|---|---|
| F1–F6 | F1–F6 |
| ↑ ↓ ← → | CURSOR |
| Return | ENTER |
| Caps Lock | SML |
| Backspace | CL |
| Tab | MODE |
| Escape | OFF |
| Left Ctrl | DEF |
| Left Cmd/Windows | RCL |
| Left Alt/Option | SHIFT |
| Caret (^) | UPDOWN |

## Reference

- [PockEmul](https://github.com/matsumo/PockEmul) — PC-1500 emulator
- [Test documentation](test/README.md)
- [Improvement plan and quality evaluation](../docs/project/issues.md)
