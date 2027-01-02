# Decision Log

Each entry records a project decision, why it was made, and when. Entries are never deleted; a changed decision gets a new entry that supersedes the old one.

**Status:** Accepted (in effect), Proposed (working assumption, to be confirmed), Superseded

| ID | Date | Decision | Rationale | Status |
|---|---|---|---|---|
| DEC-001 | 2026-11-23 | C++20, CMake, GoogleTest/GoogleMock, gcov + gcovr, GitHub Actions, clang-tidy | Industry-standard toolchain; `std::span` enables allocation-free packet parsing; GoogleMock available for later OS and simulator mocks | Accepted |
| DEC-002 | 2026-11-23 | No dynamic memory allocation after initialization | Predictable memory use and timing; no fragmentation over long missions | Accepted |
| DEC-003 | 2026-11-23 | v0.1 is plain C++ with no RTOS; runtime choice (OS abstraction layer, Zephyr, FreeRTOS, F Prime) is made at the start of v0.2 | v0.1 modules are runtime-independent logic; v0.2 sockets force the choice | Accepted |
| DEC-004 | 2026-11-23 | Packets use the CCSDS Space Packet primary header (CCSDS 133.0-B-2) with a CRC-16 trailer | Real industry standard; supported by ground systems such as Yamcs | Accepted |
| DEC-005 | 2026-11-25 | CRC variant is CRC-16/CCITT-FALSE (see ICD-001) | Widely used CCSDS-family CRC; matches the CRC check built into Yamcs | Accepted |
| DEC-006 | 2026-11-25 | When the command buffer is full, reject the new command and count it; never overwrite buffered commands | Never silently lose a command the ground believes was accepted | Accepted |
| DEC-007 | 2026-12-09 | CI enforces at least 90% line and branch coverage on flight source code | Turns coverage into an enforced gate rather than a report | Accepted |
| DEC-008 | 2026-12-09 | Every change goes through a branch and a pull request with passing CI | Review workflow; `main` always builds and passes | Accepted |
| DEC-009 | 2026-12-11 | clang-tidy with a MISRA-inspired check subset, findings are errors; any suppression must name the specific check and state why it is safe (`NOLINTNEXTLINE(check): reason`) | Static analysis as a gate; justified, reviewable deviations only | Accepted |
| DEC-010 | 2026-12-24 | Project scope is a virtual CubeSat plus a ground segment; release ladder v0.1 to v0.6 (see README roadmap) | Target roles are satellite ground systems and mission operations software | Accepted |
| DEC-011 | 2026-12-25 | Yamcs is the working assumption for mission control; final check at the start of v0.3 | XTCE database standard, matching CRC support, Python client, lighter than alternatives | Proposed |
| DEC-012 | 2026-12-25 | Python for ground tools and test automation; C++ for flight software | Standard in ground operations; an independent Python decoder is a stronger check on the C++ encoder | Proposed |
| DEC-013 | 2026-12-25 | Restructure into a monorepo (`flight/`, `ground/`, `docs/`) and rename the repository when v0.1 closes | One CI, one interface definition, end-to-end tests in one place, without interrupting v0.1 | Accepted |
| DEC-014 | 2026-12-25 | Requirement ID prefixes `FSW-`, `GND-`, `ICD-` | Separates flight, ground and interface requirements in the verification matrix | Accepted |
| DEC-015 | 2026-12-25 | Alarms and limits are defined server-side in the XTCE mission database; consoles display them | Single source of truth for alarm logic | Accepted |
| DEC-016 | 2026-12-25 | Big-endian byte order everywhere; command fields at fixed byte offsets | CCSDS convention; packets are easy to describe in XTCE | Proposed |
| DEC-017 | 2026-12-25 | Command buffer overflow uses its own counter, separate from the command-rejected counter (see FSW-004) | Operators can tell "buffer full, resend" apart from "bad command, fix it" | Accepted |
| DEC-018 | 2026-12-25 | Test code is linted with a relaxed `flight/tests/.clang-tidy` (each relaxation has a stated reason), and the test executable is instrumented for coverage | Header-only templates are compiled into tests; without this they would be invisible to static analysis and coverage | Accepted |
| DEC-019 | 2026-12-30 | Command packet layout: opcode at octet 6, CRC-16 over all preceding octets in the final 2 octets, 64-octet maximum; C&DH commands use APID 0x100 | Fixed offsets for XTCE; fixed maximum for allocation-free queue slots | Accepted |
| DEC-020 | 2026-12-30 | v0.1 command set: NOOP, RESET_COUNTERS, SET_HK_PERIOD (1-60 s) | Minimal set that exercises a no-argument path, a state reset, and range-checked argument validation; SET_HK_PERIOD feeds v0.2 telemetry | Accepted |
| DEC-021 | 2026-12-30 | Record the reason for the most recent rejection | Operators can correct failed commands; tests prove each check rejects for the right reason, not by accident | Accepted |
| DEC-022 | 2026-12-30 | Received commands pass through the command ring buffer before dispatch | Separates fast receiving from scheduled execution, as in real flight software; makes FSW-003/004 system behavior | Accepted |
| DEC-023 | 2026-12-30 | RESET_COUNTERS zeroes the accepted, rejected and overflow counters and is not itself counted | All-zero is an unambiguous baseline; counting the reset would make a reading of 1 ambiguous; operators confirm the reset by the drop to zero (believed to match cFS convention; verify before citing) | Accepted |
| DEC-024 | 2026-12-30 | Validation order: header, length, CRC, then type, APID, opcode, arguments | Integrity before content: a corrupted packet is reported as a CRC failure, never misreported as, for example, a wrong APID caused by a flipped bit | Accepted |
| DEC-025 | 2027-01-01 | Repository renamed to cubesat-flight-ground-software; monorepo layout flight/, ground/, docs/ | Name and layout reflect the flight + ground scope (completes DEC-013) | Accepted |
| DEC-026 | 2027-01-01 | Runtime: plain C++ with a thin OS abstraction layer (clock and link interfaces, POSIX implementations) | Keeps focus on ground-relevant work; interfaces allow fake clocks and links in unit tests; trades away RTOS depth | Accepted |
| DEC-027 | 2027-01-01 | Transport: UDP, one CCSDS packet per datagram | Behaves like a radio link (packets arrive or are lost); no stream reassembly; supported by Yamcs UDP data links | Accepted |
| DEC-028 | 2027-01-01 | Single-threaded cyclic executive at 10 Hz | Deterministic and testable with a fake clock; common on small spacecraft; trades away multithreading and priority-inheritance depth | Accepted |
| DEC-029 | 2027-01-01 | Housekeeping telemetry on APID 0x101 with an 8-octet timestamp secondary header | Time-tagged telemetry; matches the 8-octet timestamp Yamcs' generic preprocessor reads. Time format (epoch, units) provisional until verified against Yamcs in v0.3 | Proposed |
| DEC-030 | 2027-01-01 | Ground harness in Python + pytest with its own independent CCSDS and CRC implementation (does not link flight code) | An independent decoder agreeing with the C++ encoder is strong evidence both are correct (confirms DEC-012) | Accepted |