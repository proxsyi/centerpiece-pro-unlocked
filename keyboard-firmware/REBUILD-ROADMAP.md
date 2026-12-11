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


## Baseline checklist

These are replacement statuses, not claims that the stock features were
all exercised live. Sources: [hardware and behavior map](../docs/HARDWARE-SOFTWARE-MAP.md),
[keymap evidence](../docs/KEYMAP-PERSISTENCE.md),
and [update readiness](../docs/UPDATE-READINESS.md).

| Capability | Evidence available | Replacement status and next proof |
| --- | --- | --- |
| Keyboard identity and standard key reports | Stock enumeration and report descriptors were captured. | The mock-endpoint pipeline now emits the verified report ID 1 shape (`NkroKeyboardReport`: 104-bit keyboard-usage bitmap, true N-key rollover, decoded byte-by-byte from the device's own descriptor) offline, with 96/96 host tests and a clean Cortex-M33 cross-build. Still need real USB enumeration, key delivery, idle/reconnect and release retry on the board before this row can move past "offline." |
| Analog keys, threshold and rapid-trigger behavior | Candidate paths point to analog key sampling; exact board channels and timing are unconfirmed. US Patent 12,316,314 B1 ("Hall effect keyboard," Finalmouse LLC, https://patents.google.com/patent/US12316314B1/en) independently confirms the sensing mechanism is Hall-effect/magnetic: a magnet in each keycap over a per-key magnetic field sensor on the PCB, read by a microcontroller — found after, not used to inform, this project's analog-distance-curve design. | Rust key-state simulation and complete-frame acquisition pass offline. Confirm channels/polarity and compare observed stock vs replacement key behavior. |
| Key layers and remapping | Candidate evidence and settings traces; not a complete live feature inventory. | Generic layer behavior passes offline. Confirm stock actions, default layout and remap behavior before claiming compatibility. |
| Media controls | Stock consumer-control report is present in the captured descriptor. | Six-slot report framing and `Binding::Consumer` key-wiring pass offline (independent change-detection from the keyboard report, with an explicit non-rollover overflow policy since the Consumer page defines none). It is not wired to real USB hardware yet. Verify real press/release and overflow behavior, and confirm which physical keys/usages stock firmware actually bound, before claiming parity. |
| Calibration, profiles and persistence | Candidate storage/keymap correlations and historical evidence; exact supported operations are incomplete. | A power-safe two-sector save/load fixture (`storage.rs`) and a multi-profile bank on top of it (`profiles.rs`, independent per-profile storage plus a power-safe "selected profile" record) pass offline: exact roundtrip, every single-byte corruption detected, interrupted-write and full-restart recovery for both calibration data and profile selection, and an explicit `None`/fallback-to-profile-0 (never fabricated data) when nothing valid exists. No real flash driver or migration path yet, and this is not a claim about the stock on-flash layout or whether the stock device supports multiple profiles at all. |
| Board layout and safe recovery | Observed NXP identification and stock image backup are historical evidence. Exact MCU silicon is now confirmed: `LPC5526JBD100`, read directly off the chip package in user-supplied disassembly photos (`docs/HARDWARE-SOFTWARE-MAP.md` §2.1), cross-verified against the already-confirmed 256 KiB flash size and non-secure flash-security-state readouts. This does not establish exact RAM pin mapping, production linker placement, or a tested recovery path. | `memory.x` now uses NXP's own confirmed values for this exact part (not a placeholder). A real NXP clock driver (`fsl_clock.c`, vendored and license-checked) compiles, links and is callable from `kb-mcu` offline (`CLOCK_GetCoreSysClkFreq`, read-only). Still need board-revision pin/peripheral mapping and recovery evidence before a real candidate or physical test. |

Immediate offline work: label the candidate-derived channel/pin leads
separately from observations, and attach a fixture or an explicit
physical-validation gate to each unverified row.
