# Instruction tables

Each file is the instruction table that the decoder gives for one combination of build options. One line is `mnemonic,operands,bytes`. `INV` is an opcode that is not an instruction.

| File | Options | Contents |
|---|---|---|
| `lh5801.csv` | none | Strictly the instructions of the "Sharp pocket computer PC-1500 Technical Reference Manual". |
| `lh5801n.csv` | `NEW_MNEMONICS=1` | The table above, and a second line with the new mnemonic for each instruction that has one. |
| `lh5801v.csv` | `V_REGISTER=1` | Adds the instructions of the 16-bit V register. |
| `lh5801vn.csv` | `V_REGISTER=1 NEW_MNEMONICS=1` | The V register and the new mnemonics. |

The new mnemonics (the old ones stay valid):

```
adc,i,B3 i     <=> ADI,A i
and,i,B9 i     <=> ANI,A i
bit,i,BF i     <=> BII,A i
cpa,i,B7 i     <=> CPI,A i
lda,i,B5 i     <=> LDI,A i
lds,ab,AA a b  <=> LDI,S ab
ora,i,BB i     <=> ORI,A i
sbc,i,B1 i     <=> SBI,A i
xor,i,BD i     <=> EAI,i
```

The manual names the exclusive OR `EOR`. The tables contain `XOR` for the same opcodes.

## Check and regenerate

Run these commands from the root of the repository:

```bash
make isa-check    # fails if the decoder does not give these tables (part of "make test")
make isa          # writes the tables of the decoder to this directory
make list V_REGISTER=1 NEW_MNEMONICS=1    # prints the table of one combination
```

`make isa-check` does not depend on the order of the lines. `make isa` writes the lines in the order of `LC_ALL=C sort`.
