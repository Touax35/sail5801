# Instruction tables

SPDX-License-Identifier: GPL-3.0-or-later
Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)

The two CSV files cannot hold a header (`make isa-check` compares them with the decoder output line by line). They are licensed under GPL-3.0-or-later, like the rest of the repository (see `LICENSE`).

Each file is the instruction table that the decoder gives for one value of `V_REGISTER`, with the manual's mnemonics. One line is `mnemonic,operands,bytes`. `INV` is an opcode that is not an instruction.

| File | Options | Contents |
|---|---|---|
| `lh5801.csv` | none | Strictly the instructions of the "Sharp pocket computer PC-1500 Technical Reference Manual". |
| `lh5801v.csv` | `V_REGISTER=1` | Adds the instructions of the 16-bit V register, `SIN`, `SDE`, `LIN` and `LDE` on ME1 (`SIN,#X,FD 41` …), and `VEJ` F8, FA, FC and FE. |

## New mnemonics

`NEW_MNEMONICS=1` changes only the disassembly. Its tables are not committed. `make list NEW_MNEMONICS=1` prints them. The new mnemonics (the old ones stay valid):

```
adc,i,B3 i     <=> ADI,A i
and,i,B9 i     <=> ANI,A i
bit,i,BF i     <=> BII,A i
cpa,i,B7 i     <=> CPI,A i
lda,i,B5 i     <=> LDI,A i
lds,ab,AA a b  <=> LDI,S ab
ora,i,BB i     <=> ORI,A i
sbc,i,B1 i     <=> SBI,A i
eor,i,BD i     <=> EAI,i
```

The committed tables use the manual's names: `EAI` for BD, and `EOR` for the exclusive OR on memory.

## Check and regenerate

Run these commands from the root of the repository:

```bash
make isa-check    # fails if the decoder does not give these tables (part of "make test")
make isa          # writes the tables of the decoder to this directory
make list V_REGISTER=1 NEW_MNEMONICS=1    # prints a table with the new mnemonics (not committed)
```

`make isa-check` does not depend on the order of the lines. `make isa` writes the lines in the order of `LC_ALL=C sort`.
