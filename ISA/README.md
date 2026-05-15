


** 2 ISA definitions (each with or without new mnemonics)

* lh5801.csv
  strictly compliant with mnemonics from "Sharp pocket computer PC-1500 Technical Reference Manual"

* lh5801n.csv
  strictly compliant but additional mnemonics (old mnmonics are still valid)
   adc,i,B3 i     <=> ADI,A i
   and,i,B9 i     <=> ANI,A i
   bit,i,BF i     <=> BII,A i
   cpa,i,B7 i     <=> CPI,A i
   lda,i,B5 i     <=> LDI,A i
   lds,ab,AA a b  <=> LDI,S ab
   ora,i,BB i     <=> ORI,A i
   sbc,i,B1 i     <=> SBI,A i
   xor,i,BD i     <=> EAI,i

* lh5801v.csv
  add a 16 bits V register

* lh5801vn.csv
  add a 16 bits V register (with the new mnemonics)

* How those files are generated
- edit src/cpu_list.sail and force those 2 lines
let log_use_new_mnemonic : bool = false
// $define V_REGISTER
( make clean ; make list ) | grep '^...,' | sort > lh5801.csv

- edit src/cpu_list.sail and force those 2 lines
let log_use_new_mnemonic : bool = true
// $define V_REGISTER
( cat lh5801.csv ; make clean ; make list ) | grep '^...,' | sort | uniq > lh5801n.csv

- edit src/cpu_list.sail and force those 2 lines
let log_use_new_mnemonic : bool = false
$define V_REGISTER
( make clean ; make list ) | grep '^...,' | sort > lh5801v.csv

- edit src/cpu_list.sail and force those 2 lines
let log_use_new_mnemonic : bool = true
$define V_REGISTER
( cat lh5801v.csv ; make clean ; make list ) | grep '^...,' | sort | uniq > lh5801vn.csv

