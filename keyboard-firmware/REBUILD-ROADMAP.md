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
| Keyboard identity and standard key reports | Stock enumeration and report descriptors were captured; the USB device descriptor is byte-confirmed between the candidate image and a live, passive `ioreg` enumeration of the user's unit (`crates/kb-core/src/usb_device.rs`). | The offline mock-endpoint pipeline emits the verified report ID 1 shape (`NkroKeyboardReport`) with true N-key rollover; `kb-core` has 120/120 passing tests (95 unit, 25 integration) and clippy passes. The byte-confirmed 18-byte device-descriptor decoder is retained in the target ELF (its disassembly reads and checks the embedded descriptor), but no bytes are read from or sent to USB. A generic allocation-free configuration-descriptor validator is host-tested against synthetic fixtures only and is not wired to the target; no actual CPro configuration/interface/endpoint descriptor bytes are known or claimed. The USB controller driver, enumeration state machine, real key delivery, reconnect, and release retry remain unimplemented; the target ELF is not flashable firmware. |
| Analog keys, threshold and rapid-trigger behavior | Candidate-static analysis of an ADC/DMA scan pipeline; the candidate image's ADC0 FIFO source (`0x400A0300`) and DMA descriptor path are leads, not live-observed key samples or physical channel assignments. Exact-part NXP pack `NXP.LPC5526_DFP.26.06.00.pack` confirms one LPADC, two result FIFOs, two DMA controllers and the expected ADC0 FIFO address/request IDs on physical MCU `LPC5526JBD100`; see [the exact-part comparison](../docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md). | Generic Rust calibration, actuation, rapid-trigger state and complete-frame scan boundary are offline only. No physical sensor pin, LPADC channel, scan-drive pin, timing, or key ordering is yet mapped for the Centerpiece Pro board; prove those from a board-specific schematic/net trace before configuring hardware. |
| Key layers and remapping | Candidate evidence and settings traces; not a complete live feature inventory. | Generic layer behavior passes offline. Confirm stock actions, default layout and remap behavior before claiming compatibility. |
| Media controls | Stock consumer-control report is present in the captured descriptor. | Six-slot report framing and `Binding::Consumer` key-wiring pass offline (independent change-detection from the keyboard report, with an explicit non-rollover overflow policy since the Consumer page defines none). It is not wired to real USB hardware yet. Verify real press/release and overflow behavior, and confirm which physical keys/usages stock firmware actually bound, before claiming parity. |
| Calibration, profiles and persistence | Candidate storage/keymap correlations and historical evidence; exact supported operations are incomplete. | A power-safe two-sector save/load fixture (`storage.rs`) and a multi-profile bank on top of it (`profiles.rs`, independent per-profile storage plus a power-safe "selected profile" record) pass offline: exact roundtrip, every single-byte corruption detected, interrupted-write and full-restart recovery for both calibration data and profile selection, and an explicit `None`/fallback-to-profile-0 (never fabricated data) when nothing valid exists. No real flash driver or migration path yet, and this is not a claim about the stock on-flash layout or whether the stock device supports multiple profiles at all. |
| Board layout and safe recovery | MCU part `LPC5526JBD100` is confirmed from physical marking; carrier silkscreen says `179311-PCB-REV-05`. Live bootloader flash geometry and read-only backup coverage are recorded. Exact silicon revision, electrical schematic/netlist, debug-port state and proven recovery path are not established. | `memory.x` uses NXP's confirmed part-specific memory layout. The NXP SDK compiles/links, and a read-only clock query is callable from Rust; this is SDK integration evidence, not hardware clock or pin-mux bring-up. Exact-part LPADC/DMA/SCT compatibility is compared in [the peripheral note](../docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md). Sensor/scan pin map and hardware recovery evidence remain open. |

Immediate offline work: continue resolving the candidate `dma_mcux_lpc_configure`
runtime records and ADC command/channel selectors. A new bounded def-use trace
pins its ABI roots: `r6=param1`, `r9=param2`, `r5=param3`, with the context
pointer loaded from `param1+4`; on the `0xdc02` branch it reads context fields
`+4` and `+8` before the INPUTMUX helper calls. At `0xdd52`, index is `sl` and
the encoded value is `load32(context+4)+param2`; at `0xdd64`, index is
`(load16(param3+2)>>5)&0x7f` and the encoded value is `load32(context+8)+sl`.
The final effective register offsets and payloads remain runtime-derived and
unresolved. The writer stores only payload bits 0–19, so these two calls cannot
set ADC0 FIFO0 request-enable bit 21 even if a destination were `INPUTMUX+0x748`;
this does not rule out another writer or indirect path. A bounded literal scan
found no absolute `0x40006740`/`0x40006748` word; one nearby `0x40006000`
reference resolves to a fixed SYSCON write, not an INPUTMUX write. Computed
and indirect writer paths remain unreviewed. The raw roots are pinned by
`tests/test_dma_dynamic_mux_call_operands.py` and the
[candidate comparison](../research/source-captures/keyboard-candidate-lpadc-dma-exact-part-crosscheck-2026-12-11.md).
A separate candidate entry at `0xd140` calculates a PINTSEL write for
selectors 0–64; it is not an ADC request route. The new-allocation branch
selects slots 0–7, but existing-map table contents/range and complete writer
coverage remain unverified. The bounded fill at `0xd0fa`–`0xd100` writes
64 bytes of `0xff` at `0x20009c1a`, while entries `0xd140`, `0xd1c8`, and
`0xd1fc` accept selector 64 and read `0x20009c5a` (the fill's exclusive end);
the `0xd1fc` path checks the mapped byte against `0xff` before using it. A
follow-up reset-startup trace found the candidate reset path calls a zero-fill
routine over `[0x20001a00,0x20009c94)`, which includes both the table base and
the selector-64 byte. Thus that byte is initialized to zero on this candidate
startup path if it executes, despite lying beyond the later `0xff` fill. This
does not establish selector-64 intent, later writes, runtime reachability, or a
defect. The generated `configure_sctimer_output_channel` label is unresolved;
physical pin mapping is also unknown. See [the startup-zero cross-check](../research/source-captures/keyboard-candidate-pintsel-table-startup-zero-crosscheck-2026-12-11.md)
and [the candidate comparison](../docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md).
A strict
candidate-image scan found no complete
configuration-descriptor chain, which does not prove descriptors are absent.
The new allocation-free validator accepts complete blobs but is tested only
with synthetic data; actual CPro configuration values remain unknown and the
validator is not wired into the target entrypoint. Seek a passive, read-only
way to capture the actual configuration descriptor without sending HID reports
or resetting the keyboard. Continue separating candidate-static leads from
live observations in the [peripheral-correlation note](../docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md).
Do not invent board pin mapping from the SDK's generic template. Any physical
device write or flash operation requires separate user approval.
