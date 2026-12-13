

// SEC (SEt Carry)
// Sets the carry flag.
// No change takes place in flags.
// Format
//   SEC
// Operation
//   1 → C

// REC (REset Carry)
// Rescts the carry flag.
// No change takes place in flags.
// Format
//   REC
// Operation
//   0 → C

// CDV (Clear DiVider)
// Clears the internal divider. In other words, since the CPU clock is supplied through thedivider, it makes clock reset by the CDV instruction.
// Format
//   CDV
// Operation
//   0 → divider

// ATP (Acc To Port)
// The contents of the accumulator are sent on the data bus. As the clock P$ is sent out from the CPU at this moment, it may be used for the clock of the latch IC to comprise an output port.
// No change takes place in flags.
// NOTE: Though data is output with high state of OD (output disable) during memory write. OD is low state in the case of the ATP instruction.
// Format
//   ATP
// Operation

// SPU (Set PU)
// Sets the general purpose flipflop PU.
// No change takes place in flags.
// Format
//   SPU
// Operation
//   1 → PU

// RPU (Reset PU)
// Resets the general purpose flipflop PU.
// No change takes place in flags.
// Format
//   RPU
// Operation
//   0 → PU

// SPV (Set PV)
// Sets the general purpose flipflop PV.
// No change takes place in flags.
// Format
//   SPV
// Operation
//   1 → PV

// RPV (Reset PV)
// Resets the general purpose flipflop PV.
// No change takes place in flags.
// Format
//   RPV
// Operation
//   0 → PV

// SDP (Set DisP)
// Sets the LCD on off control flipflop DISP.
// Format
//   SDP
// Operation
//   1 → DISP
// On pattern signal is generated from the CPU internal LCD backplate signal lines (HO~H7).

// RDP (Reset DisP)
// Resets the LCD on/off control flipflop DISP.
// Format
//   RDP
// Operation
//   0 → DISP
// Off pattern signal is generated from the CPU internal LCD backplate signal lines (HO~H7).

// ITA (In To Acc)
// The contents of the input port (INO~IN7) are transferred to the accumulator.
// Only the flag Z changes.
// Format
//   ITA
// Operation
//   IN0~7 → Accumulator

// SIE (Set IE)
// Sets the interrupt enable flag IE. After this, it becomes ready for maskable interrupt and timer interrupt acknowledge.
// No change takes place in other flags.
// Format
//   SIE
// Operation
//   1 → IE

// RIE (Reset IE)
// Resets the interrupt enable flag IE. After this, maskable interrupt and timer interrupt are disabled.
// No change takes place in other flags.
// Format
//   RIE
// Operation
//   0 → IE

// AM0 (Acc to Tm and 0)
// The contents of the accumulator are transferred to the timer register (TM). Since the timer register consists of 9 bits, the accumulator contents are transferred to the low order 8 bits of the register and "O" is entered in the highest order bit.
// No change takes place in other flags.
// Format
//   AM0
// Operation
// A → TM (TM0~TM7)
// 0 → TM8

// AM1 (Acc to Tm and 1)
// Same as AM0, but "1" is entered in the highest order bit.
// No change takes place in other flags.
// Format
//   AM1
// Operation
//   A → TM (TM0~TM7)
//   1 → TM8

// NOP (No Operation)

// HLT (HaLT)
// Stops CPU opcration. (Only the divider is in operation.)
// Released from stop by interrupt.
// No change takes place in lags.

// OFF
// BF flipflop reset instruction.
// No change takes place in flags.


