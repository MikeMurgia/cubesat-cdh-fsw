# Software Requirements

## Conventions
- "shall" = mandatory; one "shall" per requirement
- ID prefixes: `FSW-` flight software, `GND-` ground software, `ICD-` flight/ground interface
- Verification methods: T = Test, A = Analysis, I = Inspection, D = Demonstration
- Status: Verified (passing evidence exists), Open (not yet verified), Retired
- IDs are permanent; retired requirements are marked, never reused
- Parent IDs refer to mission drivers in [mission.md](mission.md)

## Interface Requirements

| ID | Requirement | Rationale | Parent | Method | Verified by | Status |
|---|---|---|---|---|---|---|
| ICD-001 | The flight and ground software shall compute packet CRCs using CRC-16/CCITT-FALSE (width 16, polynomial 0x1021, initial value 0xFFFF, no input or output reflection, final XOR 0x0000). | Ground and flight software must use an identical algorithm; any mismatch would cause every valid packet to be rejected. | MD-1 | T | Flight: `Crc16CcittFalse.MatchesCatalogueCheckValue`, `Crc16CcittFalse.EmptyInputReturnsInitialValue`, `Crc16CcittFalse.SingleByteMatchesReference`. Ground: *(v0.3)* | Verified (flight); Open (ground) |

## Flight Software Requirements

| ID | Requirement | Rationale | Parent | Method | Verified by | Status |
|---|---|---|---|---|---|---|
| FSW-001 | The flight software shall compute a CRC-16 value that differs from the original value whenever any single bit of the CRC-protected data is inverted. | Radio links corrupt individual bits; the CRC is only useful if every such error is detectable. | MD-1 | T, A | T: `Crc16CcittFalse.SingleBitFlipChangesCrc`; A: see Note 1 | Verified |
| FSW-002 | The flight software shall discard without executing any command packet whose CRC-16 trailer does not match the CRC computed per ICD-001, and shall increment the command-rejected counter by one. | Executing a corrupted command could put the spacecraft in an unknown or unsafe state; the counter lets operators detect rejected commands during a pass. | MD-1, ICD-001 | T | *(command path, not yet built)* | Open |
| FSW-003 | The flight software shall provide buffered command packets for processing in the order they were received. | Command sequences sent during a pass depend on execution order; reordering could execute commands in an unsafe or unintended sequence. | MD-1 | T | RingBuffer.PopsInFifoOrder, RingBuffer.PreservesFifoOrderAcrossWraparound | Verified |
| FSW-004 | When the command buffer is full, the flight software shall discard a newly received command packet, retain all previously buffered command packets, and increment the command buffer overflow counter by one. | Previously buffered commands may already be expected by operators; overwriting them would silently lose accepted commands, while the counter lets operators detect the loss and resend. | MD-1 | T | RingBuffer.RejectsPushWhenFullAndCountsOverflow | Verified |
| FSW-005 | When the command buffer is empty and a command packet is requested, the flight software shall indicate that no command packet is available and leave the buffer contents and counters unchanged. | Processing a nonexistent command would execute garbage data; an explicit "none available" result lets the caller handle the empty case safely. | MD-1 | T | RingBuffer.PopFromEmptyReturnsNothingAndChangesNothing | Verified |
| FSW-006 | The flight software shall allocate all command buffer storage at compile time with a fixed capacity, without dynamic memory allocation. | Dynamic allocation in flight software risks memory exhaustion and fragmentation over long missions and makes timing unpredictable. | MD-1 | I | Inspected: storage is std::array<T, Capacity>; no new, malloc, or growing containers in ring_buffer.hpp | Verified |

## Notes
1. **FSW-001 analysis.** The test covers all 72 single-bit errors in one 9-byte input. Detection of all single-bit errors for any input follows from CRC theory: a generator polynomial with more than one term detects every single-bit error. *(Add the reference you used.)*