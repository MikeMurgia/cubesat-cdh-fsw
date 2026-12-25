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
| ICD-002 | Every packet exchanged between flight and ground software shall begin with a 6-octet CCSDS primary header (CCSDS 133.0-B-2) containing, in order: version (3 bits), type (1 bit), secondary header flag (1 bit), APID (11 bits), sequence flags (2 bits), sequence count (14 bits), and packet data length (16 bits), transmitted most significant bit first. | Both ends must agree on the exact bit layout; CCSDS is the industry standard and is supported by ground systems such as Yamcs. | MD-1 | T | Flight: `CcsdsPrimaryHeader.EncodesKnownHeader`, `CcsdsPrimaryHeader.DecodesKnownHeader`, `CcsdsPrimaryHeader.MaxFieldValuesRoundTrip`, `CcsdsPrimaryHeader.OversizedApidIsMaskedNotSpilled`. Ground: *(v0.3)* | Verified (flight); Open (ground) |
| ICD-003 | The packet data length field shall equal the number of octets in the packet data field, including the CRC-16 trailer, minus one. | Defined by CCSDS 133.0-B-2; the receiver uses it to find the end of each packet. | MD-1 | T | Flight: `CcsdsPrimaryHeader.EncodesKnownHeader`, `CcsdsPrimaryHeader.DecodesKnownHeader`. Ground: *(v0.3)* | Verified (flight); Open (ground) |
| ICD-004 | The sequence flags field shall be set to 0b11 (unsegmented) in every packet. | This project never splits user data across packets; a fixed value keeps both ends simple. | MD-1 | T | Flight: `CcsdsPrimaryHeader.EncodesKnownHeader`, `CcsdsPrimaryHeader.DecodesKnownHeader`. Ground: *(v0.3)* | Verified (flight); Open (ground) |

## Flight Software Requirements

| ID | Requirement | Rationale | Parent | Method | Verified by | Status |
|---|---|---|---|---|---|---|
| FSW-001 | The flight software shall compute a CRC-16 value that differs from the original value whenever any single bit of the CRC-protected data is inverted. | Radio links corrupt individual bits; the CRC is only useful if every such error is detectable. | MD-1 | T, A | T: `Crc16CcittFalse.SingleBitFlipChangesCrc`; A: see Note 1 | Verified |
| FSW-002 | The flight software shall discard without executing any command packet whose CRC-16 trailer does not match the CRC computed per ICD-001, and shall increment the command-rejected counter by one. | Executing a corrupted command could put the spacecraft in an unknown or unsafe state; the counter lets operators detect rejected commands during a pass. | MD-1, ICD-001 | T | *(command path, not yet built)* | Open |
| FSW-003 | The flight software shall provide buffered command packets for processing in the order they were received. | Command sequences sent during a pass depend on execution order; reordering could execute commands in an unsafe or unintended sequence. | MD-1 | T | RingBuffer.PopsInFifoOrder, RingBuffer.PreservesFifoOrderAcrossWraparound | Verified |
| FSW-004 | When the command buffer is full, the flight software shall discard a newly received command packet, retain all previously buffered command packets, and increment the command buffer overflow counter by one. | Previously buffered commands may already be expected by operators; overwriting them would silently lose accepted commands, while the counter lets operators detect the loss and resend. | MD-1 | T | RingBuffer.RejectsPushWhenFullAndCountsOverflow | Verified |
| FSW-005 | When the command buffer is empty and a command packet is requested, the flight software shall indicate that no command packet is available and leave the buffer contents and counters unchanged. | Processing a nonexistent command would execute garbage data; an explicit "none available" result lets the caller handle the empty case safely. | MD-1 | T | RingBuffer.PopFromEmptyReturnsNothingAndChangesNothing | Verified |
| FSW-006 | The flight software shall allocate all command buffer storage at compile time with a fixed capacity, without dynamic memory allocation. | Dynamic allocation in flight software risks memory exhaustion and fragmentation over long missions and makes timing unpredictable. | MD-1 | I | Inspected: storage is std::array<T, Capacity>; no new, malloc, or growing containers in ring_buffer.hpp | Verified |
| FSW-007 | The flight software shall identify as invalid any received packet whose primary header version field is not 0. | A non-zero version means the packet is not a CCSDS Space Packet this software understands; interpreting it could execute garbage. | MD-1, ICD-002 | T | `CcsdsPrimaryHeader.RejectsNonZeroVersion` | Verified |
| FSW-008 | The flight software shall identify as invalid any received packet whose total length does not equal the primary header size plus the packet data length field plus one. | A length mismatch indicates truncation or corruption; the packet boundaries cannot be trusted. | MD-1, ICD-003 | T | `CcsdsPrimaryHeader.RejectsPacketShorterThanLengthField`, `CcsdsPrimaryHeader.RejectsPacketLongerThanLengthField` | Verified |
| FSW-009 | The flight software shall identify as invalid any received input shorter than the 6-octet primary header. | A header cannot be read from fewer than 6 octets; reading past the input would be undefined behavior. | MD-1, ICD-002 | T | `CcsdsPrimaryHeader.RejectsInputShorterThanHeader` | Verified |

## Notes
1. **FSW-001 analysis.** The test covers all 72 single-bit errors in one 9-byte input. Detection of all single-bit errors for any input follows from CRC theory: a generator polynomial with more than one term detects every single-bit error. 