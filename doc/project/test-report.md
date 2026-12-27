# Test report

SPDX-License-Identifier: GPL-3.0-or-later
Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)

## Run of 2026-12-24

The run uses commit d24fbfd of `sail5801`, on macOS (Apple silicon).

| Command in `sail5801` | Result | Detail |
|---|---|---|
| `make clean`, `make build` | pass | |
| `make test` | pass | 7 self-test cases, 351 strict cases, 362 cases with the V register, both instruction tables |
| `make test-ce150` | pass | 6 sessions, about 6.5 minutes |
| `make test-ce150-cassette` | pass | 3 cases, about 5.5 minutes |
| `make test-config` | pass | |
| `make test-microsd` | pass | about 3 minutes |
| `make isa-check` | pass | |
| `make regress` | pass | 8 smoke cases on uCsim |

uCsim was not built again from a clean tree for this run.

## Traceability

[requirements.md](requirements.md) names the evidence for each requirement. These requirements have no automatic test in this repository:

| Requirements | How they can be verified |
|---|---|
| CPU-07 | Add cases. The runner needs a way to drive the RESET pin |
| CPU-08 | Compare the cycle counts with the timing table of the manual |
| BLD-02 | Compare the output of `make list NEW_MNEMONICS=1` with a reference file |
| BUS-03, IO-02, MSD-03, EMU-05 | Add session or runner cases |
| IO-03, EMU-03, EMU-04, UCS-03 | By hand |
| CE155-01, CE158-01 | Add sessions. Today only other repositories use them |

## Limits of the evidence

- The session tests compare the display, the paper or a card image. They do not compare each register of a device.
- A session test prints `SKIP` and succeeds when a ROM or a program is missing.
- No test compares the emulator with a real PC-1500. `lhconf` is made for that, and no hardware run was done.
