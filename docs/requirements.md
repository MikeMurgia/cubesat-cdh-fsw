# Software Requirements: CubeSat C&DH FSW

## Conventions
- "shall" = mandatory; one "shall" per requirement
- Verification methods: T = Test, A = Analysis, I = Inspection, D = Demonstration
- IDs are permanent; retired requirements are marked, never reused
- Parent IDs refer to mission drivers in [mission.md](mission.md)

## Requirements

| ID | Requirement | Rationale | Parent | Method | Verified by | Status |
|---|---|---|---|---|---|---|
| CDH-SW-001 | The C&DH software shall compute packet CRCs using CRC-16/CCITT-FALSE (width 16, polynomial 0x1021, initial value 0xFFFF, no input or output reflection, final XOR 0x0000). | Ground and flight software must use an identical algorithm; any mismatch would cause every valid command to be rejected. | MD-1 | T | Crc16CcrittFalse.MatchesCatalogueCheckValue, Crc16CcittFalse.EmptyInputReturnsInitialValue, Crc16CcrittFalse.SingleByteMatchesReference | Verified |
| CDH-SW-002 | The C&DH software shall compute a CRC-16 value that differs from the original value whenever any single bit of the CRC-protected data is inverted. | Radio links corrupt individual bits; the CRC is only useful if every such error is detectable. | MD-1 | T, A | T: Crc16CcittFalse.SingleBitFlipChangesCrc; A: CRC theory (see note) | Verified |
| CDH-SW-003 |  | | MD-1 |  | | Open |