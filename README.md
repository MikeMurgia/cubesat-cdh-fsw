# CubeSat C&DH Flight Software

[![CI](https://github.com/MikeMurgia/cubesat-cdh-fsw/actions/workflows/ci.yml/badge.svg)](https://github.com/MikeMurgia/cubesat-cdh-fsw/actions/workflows/ci.yml)

Command and data handling flight software for a virtual CubeSat, in C++20, no hardware required. It emphasizes requirements-driven development with verification evidence: tests, coverage, static analysis, traceability.

> **Status:** v0.1 in progress — CRC-16 module complete; ring buffer,
> CCSDS packet header, and command dispatch next. See [Roadmap](#roadmap).

## Quality gates

Every pull request must pass all of these in CI:

| Gate | Tool | Enforced |
|---|---|---|
| Compiler warnings | GCC `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion` | Warnings are errors |
| Unit tests | GoogleTest + CTest | All must pass |
| Structural coverage | gcov + gcovr | ≥ 90% line and branch on `src/` (currently 100% / 100%) |
| Static analysis | clang-tidy (MISRA-inspired check subset, see `.clang-tidy`) | Findings are errors |

## Build and test

Requires Linux (or WSL2), CMake ≥ 3.20, and a C++20 compiler.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Design decisions

| Decision | Why |
|---|---|
| C++20, no dynamic allocation after startup | Predictable memory and timing; no fragmentation over long missions |
| CCSDS Space Packet primary header | Industry-standard packet format used by real spacecraft |
| CRC-16/CCITT-FALSE on every packet | Detects transmission corruption; verified against the catalogue check value `0x29B1` |
| Reject new commands when the buffer is full | Never silently discard a command the ground believes was accepted |

## Repository layout

```
src/       flight software modules
tests/     unit tests (GoogleTest)
docs/      requirements, interface and verification documents (in progress)
```

## Roadmap

| Release | Scope |
|---|---|
| **v0.1** | CRC-16, ring buffer, CCSDS packets, command validation and counters, requirements traceability |
| v0.2 | Scheduler and rate groups, housekeeping telemetry |
| v0.3 | Python integration tests against the running software, event log, downlink queue |
| v0.4 | Fault protection, watchdog, mode manager, simulated subsystems with fault injection |
| v0.5 | Stored command sequences; full verification document set |