# Prerequisites

This page lists what you need to install to build and run `sail5801`. Which items you need depends on the targets you use:

| Target | Needs |
|---|---|
| `make test`, `make list`, `make isa`, `make isa-check` | [Core](#core) only |
| `make run`, `make build` (the PC-1500 emulator) | Core + [Emulator](#emulator) |
| `LOG_LEVEL_ALL=1` | Core + Emulator + a [PockEmul trace](#optional) |
| `make test-microsd` | Core + Emulator, Python 3, `dosfstools` (`mkfs.fat`, `fsck.fat`), `mtools` |
| `make test-ce150`, `make test-ce150-cassette` | Core + Emulator, Python 3 |

The versions are the ones this repository is built and tested with, on macOS (Apple silicon). Older or newer versions can work but are untested.

## Core

| Dependency | Tested version | Used for |
|---|---|---|
| [opam](https://opam.ocaml.org/) and OCaml | opam switch 5.1.0, OCaml 5.5.2 | Installing Sail |
| Sail | 0.20.1 | Compiles `src/sail/*.sail` to C (`sail -c -O --c-no-main …`). Its C runtime, in `$(opam var sail:share)/lib`, comes with it: `sail.h`, `rts.c`, `sail.c`, `elf.c`, `sail_config.c`, `sail_failure.c`, and cJSON (`cJSON.c`, `cJSON.h`). |
| z3 (SMT solver) | 4.x/5.x from Homebrew | Sail calls an external SMT solver when it type-checks the model. Its cache is `sail_smt_cache/`, which git ignores. |
| GMP | 6.3.0 | Arbitrary-precision integers of the Sail C runtime |
| A C11 compiler (`cc`) | Apple clang 21 | Everything. The sources use `stdatomic.h` and `stdbool.h`. |
| GNU make | 3.81 | The Makefile |
| pkg-config | — | Finds GMP and SDL3. Without it, the Makefile falls back to `brew --prefix` for GMP. |
| POSIX tools | — | `sort` (with `LC_ALL=C`), `diff`, `grep`, `cat`. `make list`, `make isa` and `make isa-check` use them |

The Makefile finds Sail through opam: `SAIL ?= $(opam var sail:bin)/sail` and `SAIL_DIR ?= $(opam var sail:share)`. Either select the right opam switch, or pass `SAIL=` and `SAIL_DIR=` to `make`.

zlib is needed at link time only. The Makefile links `-lz`, but no source and no file of the Sail 0.20.1 runtime includes `zlib.h`. On Debian and Ubuntu, `zlib1g-dev` gives it: without it, the link stops with `cannot find -lz`. macOS has it in the Xcode command line tools.

## Emulator

| Dependency | Tested version | Used for |
|---|---|---|
| SDL3 | 3.4.20 | Window, rendering, events, threads, timing |
| librsvg and cairo | 2.63.4, 1.18.6 | The paper of the CE-150 (SVG) |
| A PC-1500 ROM | — | `../lhconf/rom/pc1500/PC-1500.ROM` (the sibling repository `lhconf`), or `ROM_FILE=path` |
| A TrueType font, found at run time | — | Labels of the keyboard picture. See below. |

`src/c/pc1500_font.c` tries these fonts in order and uses the first one it finds:

| Platform | Fonts |
|---|---|
| macOS | `Arial Narrow Bold`, `Arial Bold`, `Arial` (in `/System/Library/Fonts/Supplemental` or `/Library/Fonts`) |
| Linux | Liberation Sans (Narrow) or DejaVu Sans (Condensed), in `/usr/share/fonts/truetype/...` |
| Windows | `C:/Windows/Fonts/arial*.ttf` |

If it finds none, the labels fall back to SDL's built-in debug text.

`stb_truetype.h` (v1.26, public domain or MIT, slightly modified by Dear ImGui) is vendored in `src/c/`. You do not install it.

## Optional

| Feature | Needs |
|---|---|
| `LOG_LEVEL_ALL=1` | `pockemul.json`, a PockEmul trace to compare against instruction by instruction |
| `--load ADDR,FILE` (`make run LOAD=…`) | The binary files you pass |
| `make regress` | Python 3, GNU make 4 (`gmake`), `../ucsim5801` built, and the SDCC tree with the LH5801 port built in `../../CCLH5801` |

## Installing

### macOS (Homebrew)

```sh
xcode-select --install                 # cc, make
brew install opam gmp z3 pkg-config sdl3 librsvg
brew install dosfstools mtools        # make test-microsd only
opam init                              # once
opam switch create 5.1.0               # or any switch with a recent OCaml
eval $(opam env)
opam install sail
```

### Debian / Ubuntu

```sh
sudo apt-get install build-essential pkg-config libgmp-dev zlib1g-dev z3 opam
opam init && eval $(opam env)
opam install sail
sudo apt-get install libsdl3-dev       # emulator only. If your system has no package, build SDL3 from source
sudo apt-get install librsvg2-dev      # emulator only
sudo apt-get install fonts-liberation  # emulator labels
sudo apt-get install dosfstools mtools python3  # make test-microsd only
```

## Checking the installation

```sh
opam var sail:version        # 0.20.1
which z3                     # a path
pkg-config --modversion gmp  # 6.x
pkg-config --modversion sdl3 # 3.x, emulator only
make test                    # all tests pass. Needs no SDL and no ROM
```

## Project that reuses the model

This project builds the same headless model from `src/sail`, so it needs the [Core](#core) list only:

| Project | Builds the model with |
|---|---|
| uCsim's `lh5801` simulator | Its own Makefile in `../ucsim5801/src/sims/lh5801.src/` (its tests need GNU make 4) |
