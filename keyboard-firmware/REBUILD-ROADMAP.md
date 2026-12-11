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
| Keyboard identity and standard key reports | Stock enumeration and report descriptors were captured; the USB device descriptor is also now byte-confirmed between the candidate firmware image and a live, passive `ioreg` enumeration of the user's unit (`crates/kb-core/src/usb_device.rs`). | The mock-endpoint pipeline now emits the verified report ID 1 shape (`NkroKeyboardReport`: 104-bit keyboard-usage bitmap, true N-key rollover, decoded byte-by-byte from the device's own descriptor) offline, with 103/103 host tests (94 unit; 3 hid-framing, 1 media-binding, 2 scan-source, 3 simulation integration) and a clean Cortex-M33 cross-build. The verified 18-byte USB device descriptor is decoded/validated in `kb-core` but not yet wired into `kb-mcu`, and the configuration/interface/endpoint descriptors, USB controller driver, and enumeration state machine do not exist yet. Still need real USB enumeration, key delivery, idle/reconnect and release retry on the board before this row can move past "offline." |
| Analog keys, threshold and rapid-trigger behavior | Candidate-static analysis of an ADC/DMA scan pipeline; the candidate image's ADC0 FIFO source (`0x400A0300`) and DMA descriptor path are leads, not live-observed key samples or physical channel assignments. Exact-part NXP pack `NXP.LPC5526_DFP.26.06.00.pack` confirms one LPADC, two result FIFOs, two DMA controllers and the expected ADC0 FIFO address/request IDs on physical MCU `LPC5526JBD100`; see [the exact-part comparison](../docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md). | Generic Rust calibration, actuation, rapid-trigger state and complete-frame scan boundary are offline only. No physical sensor pin, LPADC channel, scan-drive pin, timing, or key ordering is yet mapped for the Centerpiece Pro board; prove those from a board-specific schematic/net trace before configuring hardware. |
| Key layers and remapping | Candidate evidence and settings traces; not a complete live feature inventory. | Generic layer behavior passes offline. Confirm stock actions, default layout and remap behavior before claiming compatibility. |
| Media controls | Stock consumer-control report is present in the captured descriptor. | Six-slot report framing and `Binding::Consumer` key-wiring pass offline (independent change-detection from the keyboard report, with an explicit non-rollover overflow policy since the Consumer page defines none). It is not wired to real USB hardware yet. Verify real press/release and overflow behavior, and confirm which physical keys/usages stock firmware actually bound, before claiming parity. |
| Calibration, profiles and persistence | Candidate storage/keymap correlations and historical evidence; exact supported operations are incomplete. | A power-safe two-sector save/load fixture (`storage.rs`) and a multi-profile bank on top of it (`profiles.rs`, independent per-profile storage plus a power-safe "selected profile" record) pass offline: exact roundtrip, every single-byte corruption detected, interrupted-write and full-restart recovery for both calibration data and profile selection, and an explicit `None`/fallback-to-profile-0 (never fabricated data) when nothing valid exists. No real flash driver or migration path yet, and this is not a claim about the stock on-flash layout or whether the stock device supports multiple profiles at all. |
| Board layout and safe recovery | MCU part `LPC5526JBD100` is confirmed from physical marking; carrier silkscreen says `179311-PCB-REV-05`. Live bootloader flash geometry and read-only backup coverage are recorded. Exact silicon revision, electrical schematic/netlist, debug-port state and proven recovery path are not established. | `memory.x` uses NXP's confirmed part-specific memory layout. The NXP SDK compiles/links, and a read-only clock query is callable from Rust; this is SDK integration evidence, not hardware clock or pin-mux bring-up. Exact-part LPADC/DMA/SCT compatibility is compared in [the peripheral note](../docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md). Sensor/scan pin map and hardware recovery evidence remain open. |

Immediate offline work: reconcile the candidate's DMA request helper and
input-mux effects against the exact-part LPC5526 definitions, including the
two dynamic INPUTMUX writes in the cataloged `dma_mcux_lpc_configure` path,
then trace ADC command/channel selectors. The candidate's FCTRL0/RESFIFO0
register fields and 72-transfer descriptor shape now correlate with the
exact-part SDK; this does not identify physical sensor nets or prove runtime DMA.
Keep candidate-derived facts separate from live observations in the
[peripheral-correlation note](../docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md).
Do not invent board pin mapping from the SDK's generic template. Any
physical device write or flash operation requires separate user approval.
