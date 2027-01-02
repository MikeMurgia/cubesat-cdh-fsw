# CubeSat Flight and Ground Software

[![CI](https://github.com/MikeMurgia/cubesat-flight-ground-software/actions/workflows/ci.yml/badge.svg)](https://github.com/MikeMurgia/cubesat-flight-ground-software/actions/workflows/ci.yml)

Command and data handling (C&DH) flight software for a virtual CubeSat, in C++20 with no hardware required, growing into the full spacecraft-to-ground command and telemetry chain: a simulated radio link, Yamcs mission control, and an operator console. The emphasis is requirements-driven development with verification evidence: tests, coverage, static analysis, and traceability from mission need to requirement to passing test.

> **Status:** v0.1 complete (flight software core). Ground segment
> planned from v0.2 onward. See [Roadmap](#roadmap).

## What v0.1 does

A received command packet flows through one validation chain before anything executes:

```
receive ─► command queue (fixed-size ring buffer; full → overflow counter)
        ─► CCSDS primary header ─► length ─► CRC-16 ─► telecommand type ─► APID
        ─► opcode ─► arguments ─► execute (accepted +1)
           any failure → discard, rejected +1, reason recorded
```

| Opcode | Command | Arguments |
|---|---|---|
| `0x01` | `NOOP` | none |
| `0x02` | `RESET_COUNTERS` | none (zeroes all command counters; not itself counted) |
| `0x03` | `SET_HK_PERIOD` | 1 octet, 1–60 seconds |

## Quality gates

Every pull request must pass all of these in CI:

| Gate | Tool | Enforced |
|---|---|---|
| Compiler warnings | GCC `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion` | Warnings are errors |
| Unit tests | GoogleTest + CTest (34 tests) | All must pass |
| Structural coverage | gcov + gcovr | ≥ 90% line and branch on `flight/src/` (currently 100% / 100%) |
| Static analysis | clang-tidy, MISRA-inspired check subset (see `.clang-tidy`), applied to flight code and tests | Findings are errors; any suppression names the check and states why |

## Build and test

Requires Linux (or WSL2), CMake ≥ 3.20, and a C++20 compiler.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Documentation

| Document | Contents |
|---|---|
| [Mission context](docs/mission.md) | The virtual mission and the drivers that shape the software |
| [Requirements](docs/requirements.md) | 21 flight and interface requirements, each traced to a test or inspection |
| [Decision log](docs/decisions.md) | Project decisions and the reasons behind them |

## Design decisions

| Decision | Why |
|---|---|
| C++20, no dynamic allocation after startup | Predictable memory and timing; no fragmentation over long missions |
| CCSDS Space Packet primary header | Industry-standard packet format used by real spacecraft and ground systems |
| CRC-16/CCITT-FALSE on every packet | Detects transmission corruption; verified against the catalogue check value `0x29B1` |
| Reject new commands when the buffer is full, with a dedicated overflow counter | Never silently discard a command the ground believes was accepted; operators can tell "buffer full" from "bad command" |
| Check integrity before content (CRC before APID and opcode) | A corrupted packet is reported as corrupted, never misreported as, say, a wrong APID caused by a flipped bit |
| Record the reason for every rejection | Operators know how to fix a failed command; each test proves it was rejected for the right reason |

Full list with dates: [docs/decisions.md](docs/decisions.md).

## Repository layout

```
flight/src/     flight software modules (C++20)
flight/tests/   flight unit tests (GoogleTest)
ground/         ground software and integration tests (Python, from v0.2)
docs/      mission context, requirements, decision log
```

## Roadmap

| Release | Scope |
|---|---|
| **v0.1** | CRC-16, command ring buffer, CCSDS packet header, command validation and counters, requirements traceability |
| v0.2 | Spacecraft on a simulated radio link: CCSDS packets over a socket, housekeeping telemetry, Python integration tests |
| v0.3 | Mission control: Yamcs with an XTCE mission database, automated command sequences, end-to-end tests |
| v0.4 | Operator console (React/TypeScript) on the Yamcs API: telemetry display, alarms |
| v0.5 | Contacts and autonomy: contact windows, onboard storage with prioritized downlink, time-tagged commands |
| v0.6 | Anomalies: fault injection, onboard limit monitoring and safe mode, incident replay and written anomaly report |