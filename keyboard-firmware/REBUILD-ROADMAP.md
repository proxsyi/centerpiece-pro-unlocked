# Goal: Fully recreate the CPro keyboard firmware

Build a clean-room replacement for the Centerpiece Pro **keyboard MCU**,
in Rust wherever practical, that preserves the verified stock keyboard
features and runs on confirmed CPro hardware. The separate display/GPU
controller is not a substitute for the keyboard MCU and is outside this
goal.

| Milestone | Work | Exit evidence |
| --- | --- | --- |
| 1. Establish the baseline | Turn verified stock behavior into a parity checklist. Separate historical observations, static leads, and unknowns. Confirm the board revision, MCU, memory layout, and evidence needed for safe bring-up. | Every supported feature has a source and a test plan; unresolved hardware facts are explicitly named. |
| 2. Finish key scanning and mapping | Use the existing Rust calibration, actuation, rapid trigger, key layers, complete-frame scan boundary, and report retries as the starting point. Add board clock/pin configuration and the physical key sensor driver only against confirmed hardware facts. | Host fixtures exercise normal, rapid-trigger and failure behavior; candidate target build links against a verified layout. |
| 3. Implement keyboard USB | Connect the tested report pipeline to real keyboard USB. Recreate verified keyboard and media controls, descriptors, enumeration and reconnect behavior. | Byte-level fixtures and approved host tests match documented stock behavior without stuck keys or missing releases. |
| 4. Restore configuration parity | Recreate verified remapping, calibration/settings, profiles, persistence and the keyboard-side companion controls. Preserve data on updates or document an explicitly agreed migration. | Black-box fixtures, restart/persistence tests and a compatibility checklist pass. Unverified behavior is not marked complete. |
| 5. Qualify supported hardware | Produce a reproducible instrumented build, review recovery readiness, and then validate on the actual revision with separate authorization. Compare stock vs replacement input, latency, stability, and supported features. | Offline tests/lints and Cortex-M33 build pass; authorized physical acceptance evidence is recorded. Keep an explicit list of any remaining gaps. |

Start from checkpoint `194ce1f` on `feature/keyboard-firmware`. Keep the
build log and checklist current. Work through each unblocked milestone, one
reviewable change at a time, and keep the tested feature branch synchronized.
Compilation or simulated input is not proof of on-device parity. Keep all
device writes and flashing behind separate authorization; continue independent
offline work while any board input or authorization is pending.
