# Changelog

All notable changes to sail-lh5801 are documented here. This project follows [Semantic Versioning](https://semver.org/).

## [1.0.0] — 2026-11-10

### Added

#### Build System
- Portable Makefile with `pkg-config` support for SDL3 and GMP
- Configuration variables for builds: `V_REGISTER`, `LOG_LEVEL_ALL`, `USE_NEW_MNEMONICS`
- Split targets: `make all` (build), `make run` (emulator), `make list` (ISA listing)
- Full `.sail` file dependency tracking; rebuild on any include change

#### Testing
- Headless test runner (`test/runner/lh5801_test.c`, ~450 lines)
  - Flat-memory mode via uCsim interface (no SDL, no ROM)
  - Complete machine state comparison: registers, flags, memory
  - Support for multi-step execution and expected-fail markers
- Text-based test format (`.lht`): 24 template test cases across 5 files
  - `cases/load.lht`: LDI instruction and flags
  - `cases/adc.lht`: Arithmetic, modes, ME1, flag combinations
  - `cases/stack.lht`: Memory writes, multi-step, return address preservation
  - `cases/branch.lht`: Control flow with taken/not-taken variants
  - `cases/timer.lht`: Timer countdown (xfail pending cycle verification)
- Self-test suite: 7 deliberately-failing cases validate runner error detection
- `make test` target: build runner + execute all cases in ~3 seconds

#### CI/CD
- GitHub Actions workflow: Ubuntu + macOS test runs
  - Installs opam, Sail, libgmp, pkg-config
  - Runs `make all && make test`
  - No SDL3 dependency for headless tests

#### Code Quality
- **Sail:** Fixed 10+ "Incomplete pattern match" warnings
  - Added catch-all clauses for `REGISTER_16BITS`, `IMMEDIATE` modes
- **C Code:** Safety audit completed
  - Null-safe file I/O (`cpu_rts.c`)
  - Initialized variables, bounds-checked sprintf
  - SDL error checking with proper resource cleanup

#### Model Features
- **Timer (TM register):** Decrements every 16 cycles, sets IR[1] on zero
- **Interrupts:** Extended from timer-only to handle IR[0..3]
  - IR[0]: Non-maskable, vector FFFC/FFFD
  - IR[1]: Timer, vector FFFA/FFFB
  - IR[2]: Interrupt 2, vector FFF8/FFF9
  - IR[3]: Interrupt 3, vector FFF6/FFF7
  - All save T register, PC, and clear IE before jump

#### Documentation
- Expanded README: project purpose, architecture, API overview, building guide
- Added CI badge to README
- Test documentation: [test/README.md](test/README.md) with format spec
- Test plan: [test/TESTPLAN.md](test/TESTPLAN.md) with 100+ cases to write
- Accessor functions in C API to insulate from Sail refactors
  - `lh5801_get_pc()`, `lh5801_set_pc()`
  - `lh5801_get_sp()`, `lh5801_set_sp()`
  - `lh5801_get_a()`, `lh5801_set_a()`
  - `lh5801_get_t()`, `lh5801_set_t()`
  - `lh5801_get_tm()`, `lh5801_set_tm()`
  - `lh5801_get_ir()`, `lh5801_set_ir()`

### Changed

- Build: `.gitignore` now excludes `cpu_sail`, `cpu_sail.c`, `cpu_sail.h`, build artifacts
- Makefile: SDL3 removed from test target (headless runner needs only GMP)
- Interrupt handling: replaced timer-only handler with multi-vector dispatch

### Fixed

- Sail: pattern matches now handle all enum values (warnings eliminated)
- C: null file handle in JSON I/O, uninitialized variables, unbounded buffers
- SDL: error returns now checked before dereferencing pointers

### Known Limitations

- HLT/OFF instructions: placeholders (need runner extension for halt state visibility)
- LH5810 registers: mostly stubs (device simulation deferred)
- Timer cycle counter: divisor is fixed at 16 (should be configurable per AM0/AM1 modes)
- Trace comparison with PockEmul: not yet integrated into CI

---

## Architecture

- **Formal spec:** ~3,300 lines of Sail
- **Generated C:** cpu_sail.c (~5,000+ lines after Sail compilation)
- **Hand-written C:** ~800 lines in `src/c/` and `src/ucsim/`
- **Tests:** 24 model cases + 7 self-test cases, growing

## Quality Metrics (at release)

| Dimension | Rating | Status |
|---|---|---|
| Architecture | Good | Stable |
| Build system | Good | Portable, CI-ready |
| Testing | Fair | Headless framework complete; 24 template cases |
| CI/CD | Good | GitHub Actions, Linux + macOS |
| C robustness | Good | Safety audit passed |
| Sail correctness | Fair | No warnings; timer/interrupts added |
| Maintainability | Good | Accessor functions shield Sail refactors |
| Documentation | Good | README, test docs, improvement plan published |
| Legal | ⚠️ | ROM and manual transcriptions need review |

---

## Future Work

See [TESTPLAN.md](test/TESTPLAN.md) for detailed roadmap. Priority areas:

1. **Test coverage:** 100+ more test cases (by instruction group)
2. **Decoder validation:** Compare generated CSV against ISA files
3. **Model completeness:** HLT/OFF, LH5810, timer modes, interrupt delays
4. **Runner extensions:** Halt state, bus emulation, in-process register changes
5. **Process:** Conventional Commits, semantic versioning, tagged releases
