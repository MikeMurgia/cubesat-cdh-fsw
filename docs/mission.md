# Mission Context

A 3U CubeSat in a ~500 km sun-synchronous low Earth orbit (LEO) performing
transit photometry: measuring the brightness of target stars to detect the
small, periodic dip in light when a planet passes in front of its star.
A single university ground station provides about one usable 10-minute
contact per day.

This repository implements the command and data handling (C&DH) flight
software only. Other subsystems (power, thermal, attitude control, payload)
are simulated or out of scope.

## Mission Drivers and C&DH Implications

| # | Mission fact | Implication for C&DH software | Where it lands |
|---|---|---|---|
| MD-1 | One ~10-minute contact per day | Commands must be handled reliably, and the spacecraft must operate on its own between passes | v0.1–v0.3 (command validation and counters; command verification through Yamcs) |
| MD-2 | Earth blocks the target star every orbit (~90 min) | Observations must run from stored, time-tagged commands | v0.5 (onboard time-tagged command queue, pass planning) |
| MD-3 | More data is collected than one pass can downlink | Store data between passes and prioritize what is sent first (fault and health data before science data) | v0.5 (onboard storage, prioritized downlink) |
| MD-4 | Transits are detected by *when* the light dips | Keep accurate onboard time; every measurement needs an accurate timestamp | v0.2 (spacecraft time, timestamped housekeeping telemetry) |
| MD-5 | Faults may occur up to ~24 hours before the next contact | Handle failures autonomously: detect the fault, safe the spacecraft, preserve the evidence for ground diagnosis | v0.6 (limit monitoring, safe mode, incident replay) |
| MD-6 | Photometry requires stable pointing | Out of scope: allocated to the attitude determination and control subsystem (ADCS) | Not in this project |