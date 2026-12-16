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
| Keyboard identity and standard key reports | Stock enumeration and report descriptors were captured; the USB device descriptor is byte-confirmed between the candidate image and a live, passive `ioreg` enumeration of the user's unit (`crates/kb-core/src/usb_device.rs`). | The offline mock-endpoint pipeline emits the verified report ID 1 shape (`NkroKeyboardReport`) with true N-key rollover; the host-only companion decoder covers candidate request report ID 3 and response report ID 4/marker `0xF1`; the pure handler supports only zero-argument normal Ping/Version, remains disconnected from USB, and deliberately zero-fills undeclared response bytes rather than reproducing the captured suffix. `kb-core` has 146/146 passing tests (98 unit, 48 integration), and Clippy passes. The Version response text transcription was corrected against the original Rita terminal output; both captured reports are 64 bytes. The byte-confirmed 18-byte device-descriptor decoder is retained in the target ELF (its disassembly reads and checks the embedded descriptor), but no bytes are read from or sent to USB. A generic allocation-free configuration-descriptor validator is host-tested against synthetic fixtures only and is not wired to the target. Round 290 adds candidate-static evidence that the conditional `HID_0` callback queues the 152-byte report descriptor and writes `iInterface=1`/`wDescriptorLength=152` into the configuration template after `usb_enable`, under the recorded startup-copy assumption. The raw report-descriptor bytes match the passive IOKit capture; no live configuration descriptor or final host-visible bytes are known or claimed. The USB controller driver, enumeration state machine, real key delivery, reconnect, and release retry remain unimplemented; the target ELF is not flashable firmware. |
| Analog keys, threshold and rapid-trigger behavior | Candidate-static analysis of an ADC/DMA scan pipeline; the candidate image's ADC0 FIFO source (`0x400A0300`) and DMA descriptor path are leads, not live-observed key samples or physical channel assignments. Exact-part NXP pack `NXP.LPC5526_DFP.26.06.00.pack` confirms one LPADC, two result FIFOs, two DMA controllers and the expected ADC0 FIFO address/request IDs on physical MCU `LPC5526JBD100`; see [the exact-part comparison](../docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md). | Generic Rust calibration, actuation, rapid-trigger state and complete-frame scan boundary are offline only. No physical sensor pin, LPADC channel, scan-drive pin, timing, or key ordering is yet mapped for the Centerpiece Pro board; prove those from a board-specific schematic/net trace before configuring hardware. |
| Key layers and remapping | Candidate evidence and settings traces; not a complete live feature inventory. | Generic layer behavior and a checked runtime `set_binding` API pass host tests; a held key reflects its new binding on the next report, while out-of-range coordinates are rejected. `Matrix::persistent_settings` exposes borrowed actuation/binding arrays to the existing offline `ProfileBank`; a host integration test saves and reloads a remapped binding. Transient key/active-layer state is excluded, and the core is not connected to a companion protocol or real flash. Stock default-layout/remap parity remains unestablished; confirm stock actions and behavior before claiming compatibility. |
| Media controls | Stock consumer-control report is present in the captured descriptor. | Six-slot report framing and `Binding::Consumer` key-wiring pass offline (independent change-detection from the keyboard report, with an explicit non-rollover overflow policy since the Consumer page defines none). It is not wired to real USB hardware yet. Verify real press/release and overflow behavior, and confirm which physical keys/usages stock firmware actually bound, before claiming parity. |
| Calibration, profiles and persistence | Candidate storage/keymap correlations and historical evidence; exact supported operations are incomplete. | A power-safe two-sector save/load fixture (`storage.rs`) and a multi-profile bank on top of it (`profiles.rs`, independent per-profile storage plus a power-safe "selected profile" record) pass offline: exact roundtrip, every single-byte corruption detected, interrupted-write and full-restart recovery for both calibration data and profile selection, and an explicit `None`/fallback-to-profile-0 (never fabricated data) when nothing valid exists. The remapped-settings integration test also roundtrips a live `Matrix` binding through `ProfileBank`. No real flash driver or migration path yet, and this is not a claim about the stock on-flash layout or whether the stock device supports multiple profiles at all. |
| Board layout and safe recovery | MCU part `LPC5526JBD100` is confirmed from physical marking; carrier silkscreen says `179311-PCB-REV-05`. Live bootloader flash geometry and read-only backup coverage are recorded. Exact silicon revision, electrical schematic/netlist, debug-port state and proven recovery path are not established. | `memory.x` uses NXP's confirmed part-specific memory layout. The NXP SDK compiles/links, and a read-only clock query is callable from Rust; this is SDK integration evidence, not hardware clock or pin-mux bring-up. Current-tree verification on 2026-12-14 passed 146/146 `kb-core` tests, both Clippy gates, and the Cortex-M33 release build; inspected ELF architecture is `armv8-m.main`. This remains build evidence only, not board execution or parity. Exact-part LPADC/DMA/SCT compatibility is compared in [the peripheral note](../docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md). Sensor/scan pin map and hardware recovery evidence remain open. |

Prior checkpoint, Round 251: traced candidate `r0` from the second
range-dispatch call through `z_init_static_threads` and into `main` on the
hash-pinned image. The initializer's input is not consumed on the bounded
paths before the scheduler-unlock tail path; `main` passes the resulting live
`r0` to `SystemCoreClockUpdate`, whose resolved `TBH`/`TBB` routes overwrite
it before use. `main` has one bounded return path that returns zero; the
alternate path loops. The candidate entry then clears bit 0 at `0x2000511c`
and preserves the return. Added candidate-static raw reconstruction at
`0x13a08`, size 44 bytes, while keeping its literal pool outside the function
extent. Updated the earlier regression and added hash-pinned tests/capture.
Round 251 focused tests 6/6; full serial Python suite 392/392; progress
1,034/1,034, 15/38 historically live-confirmed commands, 259,584/262,144
readable flash bytes, 0/10 write-class operations; treemap 21 modules.
A pre-existing manifest order inversion at `0x84f8` then `0x833c` remains
untouched; local new-row order is pinned. No Rust inputs changed; latest
Rust gates remain Round 238 (`kb-core` 120/120, clippy with warnings denied,
Cortex-M33 release build and ELF checks). This is candidate-static only, not
proof of thread execution, exact scheduler return semantics, or hardware
behavior.

Round 252 corrects the prior `DMA_Init` trace: literal `0x22a20` at `0x100bc`
is a pointer to a table whose first halfword is `0x14`. For DMA0 index 0,
`DMA_Init` writes `1 << 20` to `SYSCON.AHBCLKCTRLSET[0]` at `0x40000220`,
resets DMA0 using PRESETCTRL bit 20, sets `DMA0.SRAMBASE` to `0x20001c00`,
and enables `DMA0.CTRL`. The previous claim of a zero write to FCCLKSEL6 at
`0x400002c8` was a pointer/table misread and is withdrawn. This bounded path
does not access INPUTMUX and does not resolve the ADC0 FIFO0 request route.
Added image-pinned regression and evidence capture, and corrected affected
reference docs. Focused Round 252 tests 5/5; the final serial Python suite
passed 397/397. No Rust behavior or hardware state changed.

Round 254 narrowed the direct lookup and generic-dispatch evidence on the
hash-pinned candidate. Its bounded device registry contains DMA object
`0x1e218` (`dma-controller@82000`), but the three decoded direct
`device_get_binding` callsites request `HID_0` or `EXT_POWER`. The separate
`0x1900e` dispatcher loads API slot `+0x10`; its sole decoded direct caller is
an LFS-storage path whose settings-record object remains dynamic. DMA table
slot `0x223ec+0x10` is null, so that path would not invoke configure slot 0 if
passed the DMA object. The two known direct callers of dispatcher `0x1858`
select the separate PWM object/table instead. These static boundaries do not
resolve computed/indirect dispatch or runtime invocation. Round 254 regression
coverage passed 3/3 focused tests and 18/18 combined Round 214/252/253/254
tests; the final serial Python suite passed 406/406. Progress remains
1,034/1,034 definitions, 15/38 historically live-confirmed commands,
259,584/262,144 readable flash bytes, 0/10 write-class operations; treemap
has 21 modules. No Rust inputs changed; supplemental Round 254 Rust host tests (120/120), clippy, Cortex-M33 release build, and ELF disassembly checks passed. This remains build/static-artifact evidence, not on-device parity.

Round 255 adds two candidate-static PWM method-table wrappers at `0x192c4`
and `0x192ca` (fixed 100%/0% arguments to the existing percentage setter),
with exact six-byte spans and hash-pinned regression coverage. Focused
Round 255 tests passed 4/4; combined Round 234/235/255 tests 6/6; the final
serial Python suite passed 410/410. Progress is 1,036/1,036 named definitions;
the 15/38 historically live-confirmed, 259,584/262,144 readable-flash, and
0/10 write-class metrics are unchanged; treemap remains 21 modules. No Rust
inputs changed, so Rust gates were not rerun; Round 254 remains the latest
supplemental host/clippy/Cortex-M33 ELF verification. Static table references
do not establish method invocation or device behavior.

Round 256 classifies candidate object word `0x1e218` at `0x24e88` as the
argument in DMA0 IRQ-template pair `(0x1e218, 0x18dcf)`, distinct from API
slot `0x223ec[0]` (`0xdae4`). The conditional startup-copy mapping places the
pair at RAM `0x2000124c`; the exact-part vector wrapper selects slot 1 and
loads the argument/handler before `BLX r3`. The bounded IRQ stub reads object
context `+4` and tail-branches to `DMA_IRQHandle`; its three dynamic callback
sites do not directly target dispatcher `0x1858` or configure entry `0xdae4`.
This classifies a candidate-static data/consumer path only; it neither proves
startup/IRQ/callback execution nor excludes other computed/indirect routes.
Round 256 focused regression group passed 28/28; final serial Python suite
passed 411/411. Progress remains 1,036/1,036 definitions, 15/38 historical
live-confirmed commands, 259,584/262,144 readable flash bytes, and 0/10
write-class operations; treemap has 21 modules. No Rust inputs changed, so
Rust gates were not rerun; Round 254 remains the latest supplemental
host/clippy/Cortex-M33 ELF verification. No USB/HID access, reset, write,
erase, flash, parity test, or hardware action occurred.

Round 257 adds a host-only integration regression for the existing
`Matrix::scan_and_submit_all` path. A scripted source delivers keyboard and
consumer-control samples, fails one frame, then delivers releases; the test
checks that the incomplete frame submits neither report and that both output
streams resume correctly on later complete frames. This is mock-scan/mock-sink
evidence only: it does not implement or verify physical scanning or the USB
device driver.

Round 258 adds a candidate-static ABI/dataflow cross-check for the DMA API
table `0x223ec`. The hash-pinned dispatcher `0x1858` uses slot `+4` for its
first indirect call, leaves that call's fifth stack value unestablished, and
later invokes slot 0 with `r2` sourced from an arithmetic temporary; configure
candidate `0x0dae4` dereferences `r2` as a pointer. This is not proof of an
invalid API call or of runtime execution. The bounded direct callers and
existing manager example still do not establish that DMA object `0x1e218`
reaches this dispatcher, and other computed/indirect routes remain open.
Evidence is in `tests/test_dma_api_dispatch_abi_round258.py` and
`research/source-captures/keyboard-candidate-dma-api-dispatch-abi-round258-2026-12-12.md`.
Focused 2/2 and final serial Python 413/413 passed. `kb-core` 121/121,
clippy with warnings denied, Cortex-M33 release build/ELF checks, progress
1,036/1,036, and treemap 21 modules also passed. No Rust behavior or hardware
state changed.

Next offline focus: continue the bounded caller/object provenance audit for
API slot `0x223ec[0]` without treating table membership or the IRQ-template
pair as invocation evidence; separately continue the effective ADC0 FIFO0
request-enable writer audit. Keep actual CPro configuration descriptors,
physical scan mapping, protected-tail recovery, real USB enumeration/report
delivery, and authorized on-device parity open. No USB/HID access, reset,
write, erase, flash, or parity operation occurred. Separate approval remains
required before hardware write or flash.

Round 216 followed up one
path at `0xd1c8`–`0xd1ec`: it passes `r0=0x40004000` to helper `0x10384`; the
nearby `MLA` computes a separate record pointer in `r3`. The bounded helper
compares the passed base and accesses offsets 0, 8, 12, 20, 24, 28, and 32 plus
a separate literal-loaded table pointer, so this specific call path does not
access `INPUTMUX+0x748`. This does not complete the writer census; other
callers, computed/indirect aliases and runtime setup remain open. The
image-pinned Round 216 tests and capture are
`tests/test_dma_syscon_indexed_table_round216.py` and
`research/source-captures/keyboard-candidate-syscon-helper-path-round216-2026-12-11.md`;
the full forced-Thumb listing contains exactly two direct transfers to the
helper (`BL 0xd1ac`, tail `B.W 0xd1ec`). Focused 4/4 and full Python 324/324
passed. No Rust/build inputs changed; Round 215 remains the latest Rust-gate
checkpoint. Round 217's full-image byte scan finds no exact stored words for
helper `0x10384` or Thumb entry `0x10385`; this only rules out those exact
four-byte forms and does not exclude relative/split constants, computed
addresses, or register-indirect routes. See
`tests/test_dma_syscon_helper_pointer_words_round217.py` and
`research/source-captures/keyboard-candidate-syscon-helper-pointer-words-round217-2026-12-11.md`;
focused 1/1 and full Python 325/325 passed. Round 218 then resolved the
bounded helper's base comparison against the exact-part LPC5526 PINT map:
`PINT_BASE_NS=0x40004000` selects candidate table `0x200079b8`, while any other
base selects `0x200079d8`; helper offsets match PINT registers in
`PERI_PINT.h`. Both known direct callsites (`0xd1ac`, `0xd1ec`) pass `r3=0` and
store zero at the selected dynamic slot if reached. This is not proof of
registration, runtime dispatch, board pin mapping, or ADC DMA request routing.
Evidence: `tests/test_pint_callback_table_round218.py` and
`research/source-captures/keyboard-candidate-pint-callback-slot-round218-2026-12-11.md`;
focused 3/3 and full Python 328/328 passed. Round 219 then resolved exact
occurrences of table words 0x200079b8/0x200079d8 to literal pools at
0x10378/0x10380 and 0x103c8/0x103cc. The bounded 0x10318 routine passes the
0x200079b8 table to a raw byte-fill helper with zero and length 32 on its
0x40004000 path. Its other-base branch's STRD same-register memory effect is
left unresolved. Of two decoded BL transfers to 0x10318, 0xc70e is within a
bounded caller and 0xd0f6 falls in manifest gap [0xd06a,0xd10c); do not count
the latter as a confirmed caller. See
`tests/test_pint_callback_table_init_round219.py` and
`research/source-captures/keyboard-candidate-pint-callback-init-round219-2026-12-11.md`;
focused 4/4 and full Python 332/332 passed. No reset execution, callback
registration, complete table extent, board pin mapping, or ADC DMA request
routing is established. No Rust/build inputs changed; Round 215 remains the
latest Rust-gate checkpoint. Continue computed/indirect writer routes and ADC
request selection without inventing board mappings. A new bounded def-use trace
pins its ABI roots: `r6=param1`, `r9=param2`,
`r5=param3`, with the context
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
A separate phase-1 callback trace characterizes candidate entry `0xd998` over
the 74-byte manually bounded instruction span `[0xd998,0xd9e2)`. Branches reach
loop blocks through `0xd9e0` despite a return path at `0xd9c6`; the following
NOP at `0xd9e2` has unassigned ownership, and the `0xd9e4` literal is outside
the span. The manifest status is `raw-reconstructed`. The callback performs
two `0xff` buffer fills, calls `DMA_Init` using candidate base `0x40082000`,
performs a fixed SYSCON write, and returns zero. The associated dispatcher sets candidate bit 0 at `0x20001469`, then calls
wrapper `0x17b88`, a 32-byte `guard_work_item_on_flag8_then_tailcall_handler`.
When its bit-8 guard passes it tail-calls the separately bounded `0xa15c`
handler. Neither address resolves the ADC request route or proves runtime
invocation. Follow-up static analysis locates `0x223ec` at object offset `+8`
of candidate object `0x1e218`; its first two Thumb-tagged entries point to
`0xdae4` and `0xda4c`. Generic dispatcher `0x1858` calls table slots `+0` and
`+4`, but its two recognized direct call sites are reached through manager
object `0x1e608`, whose bounded child array selects `0x1e5d8` with a different
table (`0x22518`). This does not show `0x1858` receives `0x1e218`. A separate
data record at `0x24e88` points to `0x1e218` followed by callback pointer
`0x18dcf`; stub `0x18dce`, if passed that object, forwards candidate base
`0x40082000` to `0x10220`. Ownership, callback registration, invocation, and
any connection to `0xdae4` remain unresolved. See the [phase-1 callback
evidence](../research/source-captures/keyboard-candidate-phase1-dma-callback-2026-12-11.md),
the [instance/table cross-check](../research/source-captures/keyboard-candidate-dma-instance-api-table-2026-12-11.md),
the Round 200 tail-call split note, and `tests/test_dma_api_dispatch_table_round201.py`.
Round 210 corrects the call at `0x3210` in `[0x31e0,0x3260)`: literal
`0x3270` is `0x0e000013`, so packed writer `0x1ac06` targets
`DMA0_ITRIG_INMUX[1]=19` (`SCT0 DMA request 0`), not `SCT0_INMUX[1]` as
previously interpreted. This exact-part input-trigger mux is separate from
`DMA0_REQ_ENA_SET` at `INPUTMUX+0x748`; ADC0 FIFO0 request-enable bit 21 and
runtime routing remain unverified. The six direct `BL` decodings to `0x1ac06`
are now bounded to cataloged extents, but computed/indirect writer paths and
runtime invocation remain open. Continue tracing the dynamic records at
`0xdae4` and audit alternate direct, computed, and indirect writes to
`INPUTMUX+0x748`/bit 21. Do not copy unverified behavior into Rust or invent
board pin mapping from the SDK's generic template. Any physical device write
or flash operation requires separate user approval.

Round 213 cross-checks the candidate DMA object/table references against the generic
`0x1858` dispatcher. Exact word scans found no stored `0x1858`/`0x1859` pointer;
object `0x1e218` occurs at `0x1e00c` and `0x24e88`, its table pointer `0x223ec`
only at `0x1e220`, and the table's first entries are `0xdae5`/`0xda4d`. The
whole-image forced-Thumb pass yielded two direct `BL` decodings to `0x1858`, at
`0x19274`/`0x192b4`, in separate cataloged PWM methods; each loads the dispatch
object from an indexed array immediately before the call. The previously traced
manager example selects `0x1e5d8` with table `0x22518`, not `0x1e218`/`0x223ec`.
This narrows known static references only and does not exclude computed or
indirect routes, establish record ownership, or prove runtime invocation. Added
the image-pinned Round 213 test and capture; 3/3 focused and 315/315 Python tests
passed at that checkpoint. Round 214 follows up the owner/consumer path below.
No Rust behavior changed; no hardware or parity evidence.

Round 214 traces the candidate IRQ template into its static consumer. If the
candidate reset copy executes, image `[0x23c3c,0x2553c)` maps to SRAM
`[0x20000000,0x20001900)` and places the table base at `0x20001244`. The
template word at image `0x24e80` is zero (not the table-base address); the
following pair at `0x24e88`/`0x24e8c` is argument `0x1e218` and handler
`0x18dcf`. Exact-part `DMA0_IRQn=1` maps to vector offset `0x44`, pointing to
wrapper `0xc198`; the wrapper subtracts 16 from IPSR, scales by eight, and
loads DMA0 slot 1 at `0x2000124c`. The bounded generic writer uses stride-eight
argument/handler pairs; its only observed direct caller selects slot 12 with
different values. The DMA0 route remains candidate-static and conditional:
reset-copy execution, table writes/overwrites, IRQ firing, callback invocation,
effective ADC request routing, and physical pin/channel mapping are not proven.
An intermediate expectation that image word `0x24e80` was `0x20001244` failed
against the pinned bytes; the final regression pins the actual zero word and
keeps it distinct from the relocated table-base literal.

Added the image-pinned Round 214 test and capture. Combined focused tests 12/12
and full Python suite 319/319 pass; progress is 1,030/1,030 named definitions
and treemap 21 modules (bookkeeping only). Rust inputs unchanged and Rust gates
not rerun; Round 211 is the prior verified Rust checkpoint. No device access,
reset, write, erase, flash, parity test, staging, commit, or push. Next offline:
continue the computed/indirect INPUTMUX writer audit and trace remaining
conditional setup/consumer paths without promoting static evidence into Rust.

Round 212 refines the conditional `0xdae4` dynamic-context path: candidate
object `0x1e218` points to context `0x223d8`, whose image `+4`, `+8`, and
`+13` fields are zero. If that object is supplied to the configure entry, its
`+4` guard returns `-6` before either packed mux call. On branches passing the
guards, the first writer's `sl` index starts at zero and is bounded by the
context count byte. A full forced-Thumb scan found no direct `BL` to `0xdae4`,
but indirect dispatch and runtime use remain unresolved. Added the focused
Round 212 characterization test and capture; 4/4 focused and 312/312 Python
tests pass. No Rust behavior changed; this does not establish any runtime
route. Round 213 follows up the dispatch lead above; the record owner/consumer,
callback path, computed/alternate-base writer audit for `INPUTMUX+0x748`, and
all physical pins/channels remain unresolved. Device writes/flash stay behind
separate approval.

Round 211 cross-checks all five exact `0x40006000` literal words in the pinned
candidate and their ten PC-relative loads against bounded callers. The 11 direct
`BL` decodings to `0x1abf8`, `0x1ac06`, and `0x1ac14` are accounted for in the
current cataloged extents: two helpers ignore the passed base and write fixed
SYSCON registers; `0xd140`'s packed path has offset `0xc0 + 4*r4`, below
`INPUTMUX+0x748` even under the conservative full-byte index bound; the
`0xdae4` dynamic helper payload is limited to bits 0–19 and cannot set request
bit 21. This bounds known literal-base call paths only; computed and indirect
writer paths, runtime invocation, and effective ADC request routing remain
unresolved. Added `tests/test_dma_inputmux_base_literal_audit_round211.py` and
`research/source-captures/keyboard-candidate-inputmux-base-literal-audit-round211-2026-12-11.md`.
Round 211's next-step note is followed up by Round 212 above: the candidate
context guards and slot bound are now characterized, while indirect dispatch,
computed/alternate-base writer paths, and ADC request routing remain unresolved.
No unverified behavior is copied to Rust; physical pin mapping remains
unassigned, and device writes/flash still require separate approval.

Round 203 adds a bounded candidate-static method at `0x18d8e` that maps a
signed-byte channel index into `0x130`-byte slots, marks a slot active, and
starts its transfer handle. The accompanying `DMA_Init` and `DMA_IRQHandle`
source signatures now reflect bounded raw register-flow evidence. This does not
prove table ownership, complete ABI equivalence, runtime dispatch, or ADC
request routing; keep auditing those paths offline before any Rust port.

Round 204 bounds the candidate LPADC command setup sites: `0x2368` selects
records `0x20000990`, `0x200009b4`, and `0x200009d8` for command slots 1–3 only
when its second argument is 9; otherwise it applies slot 1 from `0x200009fc`.
Fixed paths `0x1fa4` and `0x245c` use slots 1–3 with the first three records.
These are SRAM pointers; record values, producers, runtime selection, and
physical channel mapping remain open. Continue bounded producer/writer tracing;
do not translate command IDs into board pins. See
`research/source-captures/keyboard-candidate-lpadc-command-records-round204-2026-12-11.md`
and `tests/test_lpadc_command_record_selectors_round204.py`.

Round 205 identifies two further candidate-static consumers: `0x2ee4` applies
command slot 1 from `0x200009fc`, while `0x32a8` applies slots 1–3 from
`0x20000990` and computed offsets 36/72. The raw caller `kscan_adc_init`
reaches `0x32a8` on its zero-state-byte branch; the reader at `0x2fdc` calls
`0x2ee4` after conditional checks. These do not resolve record contents,
writers, physical channels, or runtime execution. Continue with the offline
record producer/writer census before any Rust board-channel configuration. See
`research/source-captures/keyboard-candidate-lpadc-additional-record-consumers-round205-2026-12-11.md`
and `tests/test_lpadc_additional_record_consumers_round205.py`.

Round 206 derives the candidate's initial templates from the startup data copy:
the reset path calls `z_data_copy` to copy image range `[0x23c3c,0x2553c)` to
SRAM `[0x20000000,0x20001900)`. This initializes the four known 36-byte LPADC
records with candidate-static `+4` words `0,2,3,0`, matching the exact-part
SDK's `channelNumber` field offset. This is an initial image-template finding,
not evidence of live values or a complete writer audit. Continue bounded
direct/computed writer tracing and seek a safe passive observation path; do
not infer physical channels or pins from these values. See
`research/source-captures/keyboard-candidate-lpadc-record-initial-values-round206-2026-12-11.md`
and `tests/test_lpadc_record_initial_values_round206.py`.

Round 220 checked a distinct candidate startup zero-fill interval `[0x20001a00,0x20009c94)` and confirmed it is disjoint from the LPADC record extent `[0x20000990,0x20000a20)`. The four record templates lie in the initialized-data copy interval `[0x20000000,0x20001900)`; the zero-fill finding for the nearby PINTSEL table must not be applied to LPADC records. This is conditional candidate-startup evidence only. Added an image-pinned interval assertion and source capture; focused Round 206 module 4/4 and full Python 333/333 passed. No Rust/build inputs changed; no device operation or parity evidence. Later record writers and runtime values remain unresolved.
The exact little-endian pointer-word occurrences are regression-pinned, but
this does not establish computed aliases or any writer set.

Round 207 traces one conditional DMA IRQ callback argument path: if stub
`0x18dce` receives object `0x1e218`, it enters `0x10220` with `r0=0x40082000`
and `r3=0x223d8`; a nonzero event callback can receive the saved `r3` as its
fifth argument. This does not prove object registration, stub/IRQ execution, or
that `0xdae4` runs, and does not resolve ADC request routing. Continue bounded
producer/consumer tracing and dynamic request-writer analysis; keep all board
channels and pin mappings unassigned. See
`research/source-captures/keyboard-candidate-dma-instance-api-table-2026-12-11.md`
and `tests/test_dma_irq_stub_context_round207.py`.

Round 208 adds candidate-static DMA callback-registration evidence: bounded
`DMA_CreateHandle` and `DMA_IRQHandle` paths use a shared 23-pointer-per-instance
table at `0x20007900`; `DMA_SetCallback` at `0x1ab50` stores callback/user-data
words at the handle start. Two direct setup sites are bounded, at `0x1af4` and
`0xdbba`; the `0xdae4` site passes Thumb callback `0x18d47` and context, while
the `0x1a50` setup conditionally passes `0x1cf5` or null. The candidate target
`0x1cf4` was initially thought to overlap the diagnostic extent; Round 209
supersedes that preliminary boundary interpretation. Raw literal and control-
flow review now bounds `0x1b40` as `[0x1b40,0x1cf4)` (436 bytes) and catalogs
callback candidate `0x1cf4` as `[0x1cf4,0x1d04)` (16 bytes, including its
aligned literal at `0x1d00`). Its zero-`r2` path returns with incoming `r0`
unchanged; the nonzero path loads `0x20001650` and tail-branches to
`z_impl_k_sem_give` at `0x14098`. At the `0x1a50` setup, entry `r3` is preserved
in `r8`, which selects callback `0x1cf5` or null before `DMA_SetCallback`.
The C-like source model preserves incoming `r0` on the zero-`r2` path and uses
`extraout_r0` for the nonzero tail target, whose existing source declaration is
`void`; the three candidate IRQ callback sites discard callback `r0` and model
saved incoming `r3` as argument five. This resolves only the source/manifest
boundary; setup execution, runtime registration/dispatch, physical mapping,
and ADC request routing remain unproven. Next offline action: continue the
dynamic DMA request-writer audit;
keep all board channels and pin mappings unassigned pending evidence. See the
Round 209 section in
`research/source-captures/keyboard-candidate-dma-instance-api-table-2026-12-11.md`
and the Round 208/207 regression tests.

Round 221 bounded the remaining literal-load decodings to non-INPUTMUX peripheral
bases. The pinned candidate's forced-Thumb screen found three `0x40009000`
loads and one `0x40008000` load alongside the ten `0x40006000` loads already
covered in Round 211. The exact-part SDK identifies those former bases as
CTIMER1 and CTIMER0. Bounded CTIMER1 paths configure timer descriptors or touch
`CTIMER1+4`; the bounded CTIMER0-base routine classifies candidate addresses
without stores through that base. This classifies only those literal-based
paths; it is not a computed/indirect writer census and does not establish
runtime use or resolve ADC0 FIFO0 request-enable routing. Added a hash-pinned
test and source capture; focused 2/2 and full Python 335/335 passed. No Rust
inputs changed, no hardware operation, no staging, commit, or push.

### Round 222 — Candidate packed-helper pointer/direct-transfer census

For pinned image SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`, the whole-image unaligned byte scan finds no exact 32-bit pointer words for helper entries `0x1abf8`/`0x1abf9`, `0x1ac06`/`0x1ac07`, or `0x1ac14`/`0x1ac15`. Forced-Thumb transfer decoding finds eleven direct `BL` decodings to these helpers, matching the bounded Round 211 callsites; it finds no unconditional `B`, `B.N`, or `B.W` transfer to them. These negative screens cover only exact stored words and decoded direct transfers: computed/relative/split addresses, indirect dispatch, decode-boundary errors, and runtime reachability remain open. This does not resolve effective ADC0 FIFO0 request-enable routing. Added a hash-pinned test and source capture; focused 2/2 and full Python 337/337 passed. Rust inputs unchanged; no hardware operation, staging, commit, or push.

Round 223 has bounded one callback-table path without resolving the full
indirect-call target census. The pinned whole-image forced-Thumb listing has
226 `BLX` decodings; the current manifest crosswalk places 172 in single-owner
extents, 52 in gaps, and 2 in overlaps. These are candidate decodings only, not
proof of boundaries, reachability, or execution. In `[0x3324,0x344a)`, twelve
`BLX r3` sites resolve through a candidate static object to cataloged targets
`0x19066`, `0x1915a`, or `0x1916c`, not the three INPUTMUX helpers. The five
bounded direct-helper caller extents have no `BLX` decodings. See
`research/source-captures/keyboard-candidate-blx-callback-table-helper-exclusion-round223-2026-12-11.md`
and `tests/test_blx_callback_table_helper_exclusion_round223.py`. Focused tests
3/3 and full Python 340/340 pass; progress and treemap regenerate to 1,030/1,030
named definitions and 21 modules. The other indirect sites, gap/overlap cases,
mutable callback slots, and computed/relative target routes remain unresolved;
two independent read-only provenance reviews are pending. No Rust inputs changed,
and no device/HID access, reset, write, erase, flash, parity test, staging,
commit, or push occurred.

Round 224 bounded the known DMA IRQ callback path. `DMA_IRQHandle`
`[0x10220,0x102e8)` has three conditional `BLX` sites whose target register is
loaded from callback word 0 of a DMA handle record. The candidate table-base
literal at `0x102e8` is `0x20007900` and the loop is bounded to 23 entries.
`DMA_SetCallback` stores callback and user-data words at the handle start. The
two bounded direct registration paths select null or Thumb entry `0x1cf5`
(`0x1cf4`), and Thumb entry `0x18d47` (`0x18d46`); these known values are not
one of the three INPUTMUX helpers. This does not prove setup/IRQ execution or
exclude computed, indirect, or later handle-slot writes. See
`research/source-captures/keyboard-candidate-dma-callback-targets-from-irq-dispatch-round224-2026-12-12.md`
and `tests/test_dma_callback_targets_from_irq_dispatch_round224.py`.

Round 225 reconciled the whole-image BLX counting methods. Forced-Thumb objdump
instruction-start parsing reproduces 226 candidate `BLX` decodings; the raw
even-offset halfword signature mask finds 256 matches, of which 30 are embedded
in the second halfword of decoded 32-bit instructions. The Round 223 manifest
crosswalk remains 172 single-owner extents, 52 gaps and 2 overlaps. An
independent read-only review did not exhaustively trace target provenance for
the candidate sites; it noted callback-shaped decodings at `0x1d1e4` and
`0x1d962` without identifying their targets. This count reconciliation does not
complete the indirect target census, establish boundaries/reachability, resolve
ADC0 FIFO0 routing, or establish runtime behavior. See
`research/source-captures/keyboard-candidate-blx-halfword-vs-decoder-round225-2026-12-12.md`
and `tests/test_blx_halfword_signature_vs_decoder_round225.py`. Focused tests
5/5 and 2/2 respectively; full Python suite 347/347. Rust inputs unchanged;
no device operation, staging, commit, or push.

Round 226 follows the two Round 225 callback-shaped leads. The `0x1d1e4` site
in `[0x1d164,0x1d1f0)` loads a dynamic target through fields `[r0+8]` and
`[that_pointer+28]`; the bounded conditional route enters through
`route_context_state_callback` and a tail wrapper. The `0x1d962` site in
`z_impl_k_timer_stop` `[0x1d952,0x1d98c)` loads its target from the timer
object's `+0x24` and passes the timer pointer in `r0`. In the Round 226 manifest
snapshot, the only decoded direct `BL` to that function, at `0x18bf4`, fell in a
gap and remained a lead. Round 227 supersedes that boundary interpretation;
callback values, registration, or runtime invocation remain unestablished, and
neither path is attributed to an INPUTMUX helper. Focused tests 2/2; full Python
suite 349/349 at that checkpoint. Rust inputs unchanged; no device operation,
staging, commit, or push. See
`research/source-captures/keyboard-candidate-blx-callback-site-provenance-round226-2026-12-12.md`
and `tests/test_blx_callback_site_provenance_round226.py`.

Round 227 resolves the `0x18bf4` manifest gap by extending
`process_lpadc_conversion_result_and_signal_completion` from the old 210-byte
extent to `[0x18b1e,0x18c02)` (228 bytes). Branches at `0x18b9c` and `0x18ba8`
reach `0x18bea`; when `[r4+0x90]` is nonzero, `0x18bf0` passes `r4+0x10` to
`z_impl_k_timer_stop` at `0x18bf4`. The transfer at `0x18c00` returns to the
function's common epilogue. This is a bounded candidate call path, not proof of
execution or callback contents. The four-byte span `[0x18c02,0x18c06)` is left
unassigned; its bytes resemble a zero-return leaf and `0x18c03` appears as a
Thumb-tagged word at `0x223bc`, but table use is unresolved. The raw
`LDAEX`/`STLEX` loop at `0x18bd4`–`0x18be4` replaces the decompiler's bad-data
halt with a labeled pseudocode-only decrement abstraction and signed `BGT`
gate. See `research/source-captures/keyboard-candidate-lpadc-timer-stop-caller-extent-round227-2026-12-12.md`
and `tests/test_lpadc_timer_stop_caller_extent_round227.py`; focused tests 3/3
and the full Python suite 350/350 passed. No Rust behavior, hardware state, or
runtime/parity claim changed.

Next offline: trace candidate writers/registrations for the nested object
`+8` / `+28` chain and timer `+0x24` field; investigate the possible entry at
`0x18c02` only after resolving the pointer-table use. Continue the broader BLX
target census, computed/indirect `INPUTMUX+0x748` writers, LPADC record
producers, ADC0 FIFO0 route, physical scan map, and target USB descriptor work.
Keep static candidate paths separate from runtime evidence. Do not translate an
unverified route into Rust behavior. Any physical device write or flash still
requires separate user approval.

Round 230 narrows one LPADC computed-table base using candidate registry row
`[0x1e590,0x1e5a8)`: its `+0x10` word is `0x200002e0`, and its `+8` pointer
`0x223b0` begins with Thumb pointers to the bounded parser `0x1889e` and
consumer `0x18a04`. If those methods receive this same row, their 15 candidate
slots span `[0x20000394,0x200005b0)`, distinct from the four known records;
the corresponding startup-copy template is zero. This is static association
and initial-template evidence only. Same-row dispatch, runtime execution,
later writes and the complete direct/computed/bulk/DMA/indirect writer census
remain open. The Round 229 `0x200008dc` alias is not supported for this
identified row. See the Round 230 capture and regression test; continue
bounded dispatch and writer provenance before translating any behavior into
Rust. The serial Python suite passed 357/357; two earlier background runs
passed with discrepant counts (302 and 308), cause unresolved. No hardware
operation, reset, write, erase, flash, parity, staging, commit or push.

Round 231 follows the bounded table-shaped data lead. At candidate offsets
`0x223bc` and `0x223c0`, words `0x18c03` and `0x18ca5` clear to entries at
`0x18c02` and `0x18ca4`. Each entry consists of exactly `movs r0,#0; bx lr`
over four bytes, with adjacent cataloged code beginning at `0x18c06` and
`0x18ca8`. Added `return_zero_0x18c02` and `return_zero_0x18ca4` to the manifest
and source, plus image-pinned tests and a capture. The entries are not evidence
of a complete table layout, dispatcher, execution, or relation to a runtime
ADC object. The older Round 227 regression's expectation that `0x18c02` was
unowned was updated to reflect the newly cataloged leaf; its timer-stop extent
and caller evidence remain unchanged.

Verification: focused Round 231 tests 3/3; combined Round 227/231 tests 4/4;
full `python3 -m unittest discover -s tests` 360/360. One earlier full-suite
run failed because of that stale Round 227 ownership assertion; after the
regression update, the full suite passed. Progress reports 1,032/1,032 named
functions, 15/38 normal-mode commands historically live-confirmed,
259,584/262,144 flash bytes hash-verified, and 0/10 write-class hardware
operations; treemap regenerated with 21 modules at commit `92ea77d`. The two
previous background runs' 302/308 counts remain unexplained. No Rust inputs
changed and Rust gates were not rerun (Round 215 remains the latest checkpoint).
No hardware/HID access, reset, write, erase, flash or parity operation; mixed
worktree preserved; no staging, commit, or push.

## Previous offline checkpoint — Round 264 (2026-12-13)

Round 263's bounded Ping/Version handler remains host-only and disconnected from
USB. Round 264 corrected response-tail and pointer-provenance claims using the
hash-pinned candidate builder and complete checked-in Ping, Version, Keycal, and
Keylut frames. The candidate builder writes the header and declared payload but
does not initialize its unused local area; this does not establish the values or
origin of bytes observed on the wire. The captured Ping/Version suffix is shared
only between those two frames; Keycal's undeclared bytes differ and Keylut has no
undeclared tail. This is static/capture analysis, not runtime padding semantics
or parity.

Round 264 focused regression: 3/3; final serial Python suite: 416/416;
`git diff --check`: passed. No Rust inputs changed, so Round 263 remains the
latest verified Rust gate: `kb-core` 146/146, Clippy and scoped rustfmt clean,
Cortex-M33 release ELF verified as ARM EABI5 / `armv8-m.main` (entry `0x7c1`,
text 7,868 / data 4 / BSS 8). These checks do not prove USB wiring or device
behavior.

Next offline action: trace candidate `report_queue_submit` at `0x4324` and its
bounded downstream copy/length path to determine what report length that
candidate path submits. Keep any conclusion conditional on candidate control
flow; buffer-tail origin and execution remain unproved. Then continue exact USB
configuration-descriptor and board-specific scan/ADC mapping research without
inventing hardware facts. Actual configuration/interface/endpoint descriptors,
physical mapping, protected-tail recovery, complete USB delivery, and authorized
on-device parity remain open. No USB/HID access, reset, write, erase, or flash
occurred; separate approval remains required for device write/flash.

## Prior offline checkpoint — Round 267 (historical; 2026-12-13)

Round 267 pinned candidate thread-entry order: phase 3, helper `0x1dcbe`, then
phase 4. Phase-3 row `0x1e1a0` reaches gated initializer `0xa9a4` and walker
`0xab78`; the following row targets unclassified gap candidate `0xcad4`. Phase-4
row `0x1e1d8` reaches `0x9670` → `usb_enable` `0xa9cc`, which stores callback
pointer `0x96bc` at candidate context `0x20007370+0x20`; the next row
`0x1e1e0` conditionally registers the `HID_0` descriptor through `0x7e7c` and
`0xd044`.

The raw candidate dataflow now links the successful walker result to two later
consumers. First, `0xab78` returns descriptor base `0x200016c8`; `0xa9a4`
forwards it to `0xa978`, which stores it at `0x20007370+0x24`, and `usb_enable`
loads that field and reads bytes `+1` and `+7` for its descriptor-type/EP0-MPS
check. Second, the walker and `usb_enable` use the same RAM interface-row range
`[0x200017ac,0x200017f4)`: the walker writes endpoint addresses to endpoint-pair
records at `+4`, and `usb_enable` iterates those rows with stride `0x24`, passing
each pair's callback and address to `usb_dc_ep_set_callback` `0xd918`. That
setter conditionally stores the callback pointer in the indexed endpoint slot.
This establishes candidate-static pointer/field/call-argument linkage only; it
does not prove startup-copy execution, phase callback success, runtime SRAM
contents, configuration-descriptor delivery, enumeration, or host-visible
endpoint/report mapping. Phase-dispatch callback register values not explicitly
initialized remain unknown, and `0xcad4` remains unclassified.

Round 266's conditional template model still yields interface ordinals 0/1/2,
configuration length 107, and endpoint candidates `0x81`, `0x82`, `0x01`,
`0x83`, `0x02`; it is not runtime or host-visible evidence. Exact spans and
limits for both rounds are recorded in their source captures.

Round 267 focused regression: 6/6; related Round 246/266/267 regressions:
15/15. Final serial Python suite: 433/433. `python3 tools/progress.py` reports
1,038/1,038 named definitions, 15/38 live-confirmed normal commands,
259,584/262,144 readable flash bytes, and 0/10 write-class operations;
`python3 tools/treemap.py` reports 21 modules. No Rust inputs changed; Round 263
remains the latest verified Rust gate: `kb-core` 146/146, Clippy and scoped
rustfmt clean, Cortex-M33 release ELF verified as ARM EABI5 / `armv8-m.main`
(entry `0x7c1`, text 7,868 / data 4 / BSS 8). No device operation was performed.

Next offline action: trace the candidate control-request/descriptor-response
path from the stored descriptor pointer and registered callbacks to any
configuration-descriptor transfer, keeping static references distinct from
runtime execution and host observation. Keep the Rust USB transport unwired
until driver, descriptor, and board facts are independently established.
Continue separate scan/ADC mapping and protected-tail recovery work. Actual USB
configuration-descriptor capture, physical scan mapping, protected-tail
recovery, complete USB delivery, and authorized on-device parity remain open.
No USB/HID access, reset, write, erase, or flash occurred; separate approval
remains required for device write/flash.

## Previous offline checkpoint — Round 268 (superseded by Round 269, 2026-12-13)

Round 268 traces the candidate ADC/DMA setup through the separate trigger
configuration. In `[0x1fa4,0x2062)`, candidate code enables ADC0 FIFO0 DMA,
submits 72 transfers through `0x1a50`, and configures DMA0 channel 21. The
DMA channel-enable write is DMA0 `ENABLESET` bit 21 at base `+0x20`, not the
INPUTMUX request-enable register. The caller also invokes `0x15e2c` with
`(ADC0,1,0,0)`; this sets ADC0 `TCTRL[6]` to `0x01000001` (CMD1 and
hardware-trigger enable). Exact-part `fsl_inputmux_connections.h` maps ADC0
FIFO0 request-enable bit 21 to DMA0 channel 21. These are distinct register
layers; the bounded candidate path does not establish a write to
`INPUTMUX.DMA0_REQ_ENA_SET` bit 21. Exact words for the encoded signal ID and
absolute request-enable addresses were not found, but computed, split,
aliased, dynamic, and indirect paths remain open. The pinned capture and
5-test regression are in `research/source-captures/` and `tests/`. The focused
regression passed 5/5, the final serial Python suite passed 438/438, and
progress reports 1,038/1,038 named definitions with 21 treemap modules.

No Rust inputs changed, so Round 263 remains the latest verified Rust gate.
This is candidate-static analysis only: it does not prove startup execution,
ADC conversion, DMA transfer, physical key mapping, or runtime request routing.
No USB/HID access, reset, write, erase, or flash occurred; separate approval
remains required for device write/flash.

Next offline action: continue tracing candidate writers or helper routes to
`INPUTMUX.DMA0_REQ_ENA_SET` bit 21, following raw base/offset/payload dataflow
and any candidate-specific callers. Do not equate the DMA channel enable,
ADC FIFO DMA enable, or `TCTRL[6]` setup with inputmux request-enable. Keep
physical scan mapping, USB configuration-descriptor delivery, protected-tail
recovery, and authorized on-device parity open.

## Current offline checkpoint — Round 269 (2026-12-13)

Round 269 extended the bounded INPUTMUX search to the exact LPC5526 secure
alias. The pinned image has no exact little-endian secure-alias base/request
words; a forced-Thumb full-image screen found no PC-relative literal value in
`0x50000000..0x5000ffff`, no screened `MOVW` immediate component, and no
`MOVT` decoding (158 `MOVW` decodings). The exact-part header maps secure
`INPUTMUX_BASE=0x50006000` and non-secure `INPUTMUX_BASE_NS=0x40006000`, with
`DMA0_REQ_ENA_SET` at `+0x748`. Focused regression: 3/3; the final serial
Python suite passed 441/441. Generated progress remains 1,038/1,038 named
definitions with 21 treemap modules. This screen does not exclude arithmetic,
split/aliased, dynamic, or indirect address construction and is not a candidate
writer census; no request-route, runtime, physical mapping, or hardware-parity
claim is added.

No Rust inputs changed, and no USB/HID access, reset, write, erase, or flash
occurred. The device-write/flash boundary remains unchanged.

### Round 270: bounded direct indexed-helper calls

Pinned helper `0x1ac06` and four relevant caller spans to the candidate image.
A full forced-Thumb listing decodes six direct `BL` callsites. Fixed calls at
`0x3210`, `0x61a2`, and `0x61ac`, plus the bounded output-channel call at
`0xd198`, address below `INPUTMUX.DMA0_REQ_ENA_SET` (`0x40006748`). The two
`dma_mcux_lpc_configure` calls at `0xdd52` and `0xdd64` have dynamic address
bounds that include the register, but helper payload masking limits the stored
value to bits 0..19 and cannot set request-enable bit 21. This is neither proof
of helper invocation nor a complete writer census; indirect calls, bypass
writers, dynamic/aliased bases, and alternate instruction boundaries remain
open. Regression `tests/test_inputmux_direct_writer_bounds_round270.py` pins
image, manifest extents, span hashes, raw operands, guards, and computed bounds;
focused tests passed 6/6 and the serial Python suite passed 447/447.

Next offline action: continue candidate-specific bounded analysis of writers
that bypass `0x1ac06`, including computed/aliased INPUTMUX bases and indirect
dispatch. Keep caller reachability and MMIO effects unresolved until proven
from bounded raw instructions and def-use; a pointer-shaped table entry is not
invocation evidence. The ADC0 FIFO0 request route, physical scan mapping, USB
delivery, protected-tail recovery, and on-device parity remain open.

No Rust inputs changed or Rust gates rerun in this round; the device-write/flash
boundary remains unchanged.

### Round 271 — candidate DMA0 enable-set bit and KSCAN literal-pool boundary

Raw code in `[0x31e0,0x3260)` resolves a direct store to DMA0 `ENABLESET` bit 1
at `0x40082020`; it is distinct from bit 21 and from the INPUTMUX request-enable
register at `0x40006748`. The same function's separate indexed-helper path
targets `DMA0_ITRIG_INMUX[1]`. In `[0x6154,0x63cc)`, PC-relative loads and the
branch at `0x63a2` identify `[0x63a4,0x63cc)` as literal/data rather than a
reachable sequence of the forced-Thumb `STR`-looking decodings. Two actual
stores at `0x6370`/`0x637e` use pointer literals `0x200063e4`/`0x200063e0`, with
object ownership still unresolved. The ADC0 FIFO0 request-enable bit-21 route
and other computed/indirect writer paths remain open. The literal-pool finding
is bounded to direct/fall-through paths; indirect entry into the interval is
not audited. Focused regression 3/3; full-suite and generated-metric
verification are recorded in the build log.

### Round 272 — candidate DMA channel configuration register crosswalk

In `dma_mcux_lpc_configure`, the bounded raw path at `0xdd24` indexes
`CHANNEL[n].CFG` from bits 5–11 and ORs bit 1 (`HWTRIGEN`) when the base is
DMA0 and the channel is valid. The path at `0xdd46` splits the same field into
group/index and ORs the corresponding bit in `COMMON[group].ENABLESET`; for
valid LPC5526 channels 0–22 this is `COMMON[0]`. A separate conditional store at
`0xde52` sets `CFG.PERIPHREQEN` bit 0 using a dynamic unsigned-byte channel
index. These remain candidate-static and conditional: object/base provenance,
upstream bounds, and function invocation are not established. The separate
INPUTMUX helper calls at `0xdd52`/`0xdd64` use base `0x40006000`, but do not prove
a write to request-enable bit 21. Candidate ADC0 FIFO0 routing remains
unresolved. Focused regression 2/2; the final suite and generated metrics are
recorded in the build log. No Rust inputs or device state changed.

### Round 273 — candidate DMA channel-clear paths and signed-index boundary

The selected paths at `0xdc4e` and `0xdd08` both clear `DMA_CHANNEL_CFG.HWTRIGEN`
bit 1 with `BIC #2`, conditional on base/index arithmetic resolving to a valid
LPC5526 channel. Neither bounded path shows an explicit `0..22` channel check.
The helper `0x18ca8` uses `base+0x28+4*(index[7:5])` and sets bit
`index[4:0]`; for valid DMA0 channels this targets `COMMON[0].ENABLECLR`, not
`ENABLESET`. A conditional `-1` path at `0xdd08` requires selector equality
(`r9 == r2`); under the DMA0-base assumption it calculates helper address
`0x40082044` (`COMMON[0].RESERVED_4`) and CFG address `0x400823f0` in the
pre-channel `RESERVED_1` gap. A mismatch skips both operations. These are
candidate-static calculations, not observed invalid runtime input or MMIO
effects. Candidate data contains a possible DMA0-base chain through
`0x1e218`/`0x223d8`, but object-to-entry invocation, runtime base/index values,
all-writer coverage, and ADC0 FIFO0 request routing remain unproved.

Evidence capture: `research/source-captures/keyboard-candidate-dma-channel-cfg-clear-round273-2026-12-13.md`.
Regression: `tests/test_dma_channel_cfg_clear_round273.py`.
Focused regression: 4/4. Final serial Python suite: 456/456. Generated progress:
1,038/1,038 named definitions, 15/38 historically live-confirmed normal
commands, 259,584/262,144 readable flash bytes, 0/10 write-class operations;
treemap 21 modules. `git diff --check` and progress JSON validation passed.
No Rust inputs changed or Rust gates rerun. No USB/HID access, reset, write,
erase, flash, parity operation, or hardware access occurred.

Round 274 bounded five selected halfword-indexed scaled stores. The conservative
`0..255` index intervals end at `0x4000061c` or `0x4000063c`, below
`INPUTMUX.DMA0_REQ_ENA_SET` at `0x40006748`; this excludes only those five store
instructions and does not complete the computed/indirect writer census.

Next offline action: continue bounded computed/indirect DMA and INPUTMUX writer
analysis from the first untraced edge. Do not treat this five-site exclusion or
the bounded object/table relationships as a complete writer or invocation
census. The object `0x1e218` to dispatcher `0x1858` to configure slot `0xdae4`
edge remains unproved. Effective ADC0 FIFO0 routing, physical scan mapping, USB
delivery, protected-tail recovery, and authorized on-device parity remain open.
Separate approval remains required before device write or flash.

Round 275 resolved a nearby but unrelated direct-lookup lead: the two
`device_get_binding` calls in gap `[0x81b2,0x827c)` load the string
`EXT_POWER`, not the DMA object's name. Their bounded candidate code spans and
literal pools are recorded in
`research/source-captures/keyboard-candidate-ext-power-lookup-gap-round275-2026-12-13.md`;
tagged words at `0x20a08`/`0x20a0c` do not establish callback-table ownership or
invocation. This does not close the DMA-object-to-dispatcher edge or the ADC0
FIFO0 request-enable writer audit. Continue from the next untraced computed or
indirect DMA/INPUTMUX edge; do not revisit this direct EXT_POWER lead without a
new caller or dataflow hypothesis.

Round 276 screens the DMA registry's exact name-pointer word: `0x23aff` occurs
only at record `0x1e218`, and the NUL-terminated name bytes occur only at that
string address. This narrows exact stored-pointer references only; it does not
exclude constructed or runtime lookup arguments, nor establish lookup, dispatch,
or invocation. See the Round 276 capture and regression. Computed/indirect DMA
API dispatch and effective ADC0 FIFO0 `INPUTMUX.DMA0_REQ_ENA_SET` routing remain
unresolved.

## Round 277 — candidate filesystem-type registration callback (2026-12-13)

Cataloged the bounded candidate registry routine `[0xca6c,0xcab6)` and its
8-byte phase-3 wrapper `[0xcad4,0xcadc)` as raw-reconstructed entries. Row
`0x1e1a8` statically points to the wrapper; it supplies type ID 1 and operations
pointer `0x222ec`, then branches to the routine. The routine attempts the global
mutex lock (ignoring its return value), calls `fs_type_get`, and uses two
8-byte registry slots rooted at `0x200075c0`. Its bounded returns are `-120`
for a matching entry with a non-null operations pointer, `-28` when both
operation-pointer fields are occupied, or 0 after storing the pair in an
available slot; explicit paths call the unlock helper. The candidate word at
`0x22318` is Thumb pointer `0x0000cc91` to `lfs_storage_mount_or_format` at
`0xcc90`. This resolves the static target's prior “unclassified” label only;
startup execution, callback dispatch, lock success, SRAM contents, successful
registration, mount success, and storage I/O remain unverified. The Round 277
capture pins the raw extents, adjacent literal pools, target row, and bounded
callee behavior. Regression: `tests/test_filesystem_type_registration_gap_round277.py`;
the Round 267 phase-order test and Round 139 mutex callsite census were updated.

Round 277 focused tests: 3/3; combined Round 139/267/277 focused tests: 20/20;
final serial Python suite: 465/465. Progress: 1,040/1,040 named definitions,
15/38 historically live-confirmed normal commands, 259,584/262,144 readable
flash bytes, and 0/10 write-class operations; treemap 21 modules. Progress JSON
validation and `git diff --check` passed. No Rust inputs changed, so no Rust
gates were rerun. No USB/HID access, reset, write, erase, flash, parity, or
other hardware operation occurred.

## Round 278 — trace the candidate EP0 configuration-descriptor response path (2026-12-13)

On the pinned 153,296-byte candidate image (SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`), added an
image-pinned regression for the conditional setup-to-endpoint-write chain. On a
nonzero phase-3 descriptor-walker result, `0xa978` stores the descriptor pointer
and standard handler `0xa541` at USB context offsets `+0x24`/`+0x28`, plus
interface-request hook `0xa285` at `+0x18`. The registered EP0 callback `0xa884`
reads an 8-byte setup packet and calls dispatcher `0xa394`; modeled
`bmRequestType=0x80` selects the standard handler at `+0x28`. Handler `0xa540`
can find configuration descriptor type 2/index 0 in the registered descriptor
chain, publish its pointer and `wTotalLength`, and return to the callback's
`wLength` clamp. The response path then reaches `usb_write` `0x17c4c`, endpoint
wrapper `0xd77c`, controller table slot `0x22348`, and selected Thumb method
`0x1b336`. Under the conditional Round 266 complete-walk row model, the
interface hook does not select a callback for configuration `wIndex=0`; the
modeled configuration length 107 depends on that walk rewriting the template.

These are candidate-static instruction, table, and argument links only. They do
not prove startup-copy execution, setup reception, callback invocation,
controller acceptance/completion, host receipt, or enumeration; no Rust USB
transport is wired. Exact disjoint spans, image/range hashes, raw transfer
limits, and unresolved runtime conditions are recorded in
`research/source-captures/keyboard-candidate-usb-ep0-configuration-response-round278-2026-12-13.md`.
The focused regression is `tests/test_usb_ep0_configuration_response_round278.py`.

Round 278 focused tests: 6/6. Final serial suite, generated progress/treemap,
JSON validation, and whitespace checks are recorded in `BUILD-LOG.md` after the
final verification run. No Rust inputs changed, so no Rust gates were rerun. No
USB/HID access, reset, write, erase, flash, parity, or other hardware operation
occurred.

Next offline action: trace candidate method `0x1b240` through its endpoint
priming/completion path. Validate any IP3511 source correspondence against
LPC5526-specific headers/reference material and preserve the raw register/argument
flow; do not infer target hardware from generic family code. Keep Rust USB
transport unwired until the controller path, board facts, and host-visible
descriptor behavior are independently established. Physical scan mapping,
effective ADC0 FIFO0 routing, protected-tail recovery, complete USB delivery,
and authorized on-device parity remain open. Separate approval remains required
before device write or flash.

## Round 279 — characterize candidate endpoint priming/completion and USB1 high-speed device selection (2026-12-13)

Continuing the Round 278 chain on the same pinned image, `0x1b336` stores the
request into the endpoint-state record and branches to transaction `0x1b240`;
internal row 1 (EP0-IN) takes the control arm to `0x1b15c`, which performs the
`DATABUFSTART` range test through `[[context+0x160]+12]` and calls
endpoint-prime `0x1afc0`. `0x1afc0` writes the ACTIVE command word to
`[[context+0x164] | index<<3 | odd<<2]` with speed-dependent length shift
(`<<11` HS form when `[context+0x16b]` is nonzero, else `<<16`); completion
`0x1b37c` clears list entries to `0x40000000` and writes `INTSTAT` at
`[base+0x20]`. The mode-6 initializer (`0x10aa0`) stores `0x40094000` at global
context `+0x2cc` and speed byte 1 at `+0x2d7`; downstream `+0x160/+0x164/+0x16b`
accesses resolve there via context `base+0x16c`. Exact-part LPC5526 headers
identify `0x40094000` as `USBHSD_BASE_NS` / USB1 high-speed device controller,
IRQ 47; the NXP LPC55S2x/LPC552x data sheet lists USB1's high-speed host/device
interface and a USB1 device controller (§7.23.2.1). The mode-4 arm stores
`0x40084000` (`USB0_BASE_NS`, full-speed USB0 device, IRQ 28). Both are device
controllers; mode 6 is not a host-only path. Although the register offsets
coincide, `DATABUFSTART` masks differ (`0xFFC00000` USB0; `0xFFFFFFFF` USBHSD);
`EPLISTSTART` has the same combined `0xFFFFFF00` mask, partitioned by USBHSD
into programmable/fixed portions `0x000FFF00` / `0xFFF00000`. The candidate's
software 4 MiB buffer range check alone does not prove a register mismatch. Startup execution and exact register-level
compatibility remain unproved. The `0x1b956` ISR candidate remains unnamed (Round
31 ABI rejection).

Candidate-static scheduling evidence only: no controller acceptance, interrupt
completion, bus delivery, host receipt, or enumeration is proved, and no Rust
USB transport is wired. Exact spans, hashes, and limits are recorded in
`research/source-captures/keyboard-candidate-usbhsd-endpoint-prime-completion-round279-2026-12-13.md`.
The focused regression is `tests/test_usbhsd_endpoint_prime_completion_round279.py`.

Round 279 focused tests: 7/7. Final serial suite, generated progress/treemap,
JSON validation, and whitespace checks are recorded in `BUILD-LOG.md` after the
final verification run. No Rust inputs changed, so no Rust gates were rerun. No
USB/HID access, reset, write, erase, flash, parity, or other hardware operation
occurred.

## Round 280 — bound candidate mode-6 DATABUFSTART initialization (2026-12-13)

The mode-6 initializer `[0x10aa0,0x10b32)` selects USBHSD base `0x40094000`,
sets speed byte `context+0x16b` to 1, and calls default-state routine `0x1b0da`.
The exact LPC5526 register header places `DATABUFSTART` at controller offset
`0x0c`. Within `[0x1b0da,0x1b15c)`, the zero-speed branch at `0x1b120` reaches
the sole base-relative `+0x0c` store at `0x1b158`; the nonzero-speed path loads
`[controllerBase+0x0c]` into `r3` at `0x1b122`, then `movs r3,#0` at `0x1b124`
replaces that value before common register writes. Thus this routine does not
program `DATABUFSTART` for the mode-6 speed value. A second decoded direct
callsite is at `0x1b922`; the later
buffer selector reads base `+0x0c` at `0x1b1ae` for its 4 MiB software-window
check.

This establishes only one bounded initializer path, not the effective register
value, the complete set of direct/computed/indirect writers, second-call
reachability, startup execution, or controller behavior. The Round 280 capture
and five-test pinned regression are
`research/source-captures/keyboard-candidate-usbhsd-databufstart-default-state-round280-2026-12-13.md`
and `tests/test_usbhsd_databufstart_default_state_round280.py`.

Verification: focused regression 5/5. Full-suite, progress/treemap, JSON, and
whitespace-check results are recorded in `BUILD-LOG.md` after the final run. No
Rust inputs changed; Rust gates were not rerun. No USB/HID access, reset, write,
erase, flash, parity test, or other hardware operation occurred.

Round 281 has traced the `0x1b922` dispatch condition; Round 282 follows up on its control-slot consumer and candidate event producer below.

## Round 281 — trace the candidate control dispatch to the second default-state call

**Scope:** Offline candidate-image analysis only. The manifest declares `[0x1b590,0x1b92c)` (924 bytes) for `USB_DeviceLpc3511IpControl`, but this range ends two bytes into the 32-bit `BEQ.W` at `0x1b92a`; selector 15 targets `0x1b928` and the branch ends at `0x1b92e`. Treat it as a declared span, not a complete procedure boundary. On the non-null path, `LDR.W r3,[r0,#0x15c]` at `0x1b59a` precedes the selector guard and leaves `r1` unchanged; unsigned `BHI` routes values above 20 to status-1 exit `0x1b5e8`. The 21-halfword `TBH` table at `[0x1b5a6,0x1b5d0)` maps selector 14 uniquely to `0x1b902`. That block sends six `0x80+i`/`i` byte pairs through helper `0x1b522` with the same context pointer, then calls `SetDefaultState` at `0x1b0da` from `0x1b922`. In-range selectors 9, 11, 12, 13, 16, 17, and 18 also target the status-1 exit; selector 15 branches there when `r2==0`. Candidate table slot `0x22354` contains Thumb pointer `0x1b591`, but does not prove method selection or invocation. The context instance and speed byte `+0x16b` remain unknown.

A bounded forced-Thumb screen paired manifest-owned direct word stores at immediate offset `+0x0c` with an earlier same-register `LDR [context,#352]`; one pair was found at `0x1b11c`/`0x1b158` in `USB_DeviceLpc3511IpSetDefaultState`. Exact little-endian scans found no literal `0x4009400c` or `0x4008400c`. This is not exhaustive and does not rule out other instruction forms, computed/aliased bases, helper/callback stores, or indirect writes. The effective USBHSD `DATABUFSTART` value therefore remains unresolved.

Evidence: `research/source-captures/keyboard-candidate-usbhsd-control-dispatch-round281-2026-12-13.md`; regression: `tests/test_usbhsd_control_dispatch_round281.py`. Final focused/full-suite and generated-progress results are recorded in `BUILD-LOG.md`. No Rust inputs changed. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred.

## Round 282 — trace candidate tag-`0x10` queue producer and method-table consumers

The pinned candidate's bounded `usb_dc_attach` path installs table base `0x22340` and, after successful mode-6 initialization, calls slot `+0x14` at `0xd488` with `r0=[context+8]` (the state pointer), `r1=0`, and `r2=0`. The worker has a second bounded indirect call through that slot at `0xd2d6` when its copied queue-record byte is `0x10`; its setup is `r0=[context+8]`, `r1=14`, `r2=0`. This establishes two bounded candidate-static consumers of table word `0x22354`, not a whole-image census or runtime invocation.

The worker uses candidate queue `0x20001620`; its nonempty `k_msgq_get` path copies a 12-byte item and the worker reads item byte 8 without testing the helper return. A gated path in the locally cataloged `USB_DeviceLpc3511IpIsrFunction` extent writes eight zero bytes plus halfword tag `0x10` at record offset 8, then passes the stack pointer to notification wrapper `0xd984`. The wrapper passes the same queue address and zero timeout words to `z_impl_k_msgq_put`, then returns zero without propagating the helper status. The queue helper's full-count branch can immediately error, and the producer stores do not establish the final two bytes of the copied 12-byte item. The local function name does not prove NXP source identity; IRQ routing/firing, successful enqueue, worker scheduling/execution, and controller/USB behavior remain unverified.

Evidence and regression: `research/source-captures/keyboard-candidate-usbhsd-control-method-consumer-round282-2026-12-13.md` and `tests/test_usbhsd_control_method_consumer_round282.py`. Focused tests passed 5/5 and the final serial Python suite passed 495/495. Progress remained 1,040/1,040 named definitions, 15/38 historically live-confirmed normal commands, 259,584/262,144 readable flash bytes, and 0/10 write-class operations; treemap remained 21 modules. No Rust inputs changed, so Rust gates were not rerun.

Round 283 completed an initial expansion of the candidate USBHSD `DATABUFSTART` writer screen in the primary worktree. The 87 manifest-owned immediate-`#12` `STR`-family hits and selected USB-region traces narrow several stores, but do not complete the writer census. In particular, mode-6 context `+0x164` is not set in the bounded initializer, while `0x1b0f6` stores through that pointer; its runtime value and possible alias remain unresolved. The effective register value and other computed/indirect paths remain open.

Round 284's full-image forced-Thumb immediate-`#356` `STR`-family screen found two direct stores: mode-4's 32-bit pointer store at `0x10b1c`, and a conditional byte store at `0x13342` in the unmanifested dispatcher candidate `[0x132cc,0x13920)`. Its sole bounded direct caller at `0x1ce66` passes `incoming_r0-72`; the callee then stores bytes from its argument fields `+0x5e/+0x5f` at `+0x164/+0x165`. This identifies a candidate producer for that argument object's byte field only; object alias with the mode-6 controller context, execution, and effect on the `+0x164` word remain unproved. The effective `DATABUFSTART` value and full writer census remain unresolved. Evidence and four image-pinned tests are in `research/source-captures/keyboard-candidate-usbhsd-context-0164-secondary-store-round284-2026-12-13.md` and `tests/test_usbhsd_context_0164_secondary_store_round284.py`.

Round 285 traced the bounded registered-work setup for that callback. Its only forced-Thumb direct `BL` caller of `0x13080` is `0x5f0c`; it passes the return from `0x13058` as the index. The setup rejects indices above 1, uses base `0x20000d00` with stride `0x280`, and initializes a work item at `base + index*640 + 72` with callback pointer `0x1ce2d`. If invoked with that work-item pointer, the callback subtracts 72 before calling `0x132cc`, whose byte store would land at `0x20000e64` or `0x200010e4`. Mode-6 context base is `0x20007ba0`; its `+0x164` field address is `0x20007d04`, so those two bounded candidate field addresses do not alias it. This is conditional candidate-static pointer arithmetic, not evidence of callback execution/argument at runtime and not a whole-image alias census. Effective USBHSD `DATABUFSTART` and complete writer census remain unresolved. Evidence and four image-pinned tests are in `research/source-captures/keyboard-candidate-usbhsd-context-0164-registration-provenance-round285-2026-12-13.md` and `tests/test_usbhsd_context_0164_registration_provenance_round285.py`.

Round 286 traced the indexed slot `+4` field through its bounded direct users and the candidate reset/data-copy initializer. If the pinned startup copy `[0x23c3c,0x2553c)` -> `[0x20000000,0x20001900)` executes, slot cells `0x20000d04` and `0x20000f84` receive `0x20000690` and `0x200007e8` from image offsets `0x24940` and `0x24bc0`. Under those values and no later overwrite, the helper's `[r4+12]` store at `0x13232` targets `0x2000069c` or `0x200007f4` and stores `0x200006e2` or `0x2000083a`; this bounds one conditional direct path to SRAM, not current runtime state or the complete writer set. The bounded configurator at `0x13080` does not write slot `+4`; its manifest-gap helper at `0x1316c` loads the field, checks two pointed words, then computes/stores the internal pointer. Getter consumer `0x1ce88` uses `+0x274/+0x278`, and mapper `0x13038` returns an index. The direct-`BL` screen found one caller each for `0x13014`, `0x13038`, `0x13080`, and `0x1316c`; indirect/computed references and later slot-cell writers remain open. The full-image immediate-offset `#4` screen parsed 57,940 instruction-shaped lines and matched 369 base-plus-offset stores (85 outside manifest extents; normalized digest `8cda930e70ba3d5b0a9881f5bf2016263025cb8b4f1d3378b02dc7bdc28a5ba5`); screening only, not writer proof. Evidence includes seven Round 286 tests and the existing four-test Round 206 startup-copy regression.

## Round 287 — complete the candidate indexed-worker setup tail (2026-12-14)

Extended `setup_indexed_worker_thread` from the prior 82-byte bound to the
100-byte candidate extent `[0x13a54,0x13ab8)`. Its previously omitted tail
contains `LDAEX`/`ADDS #1`/`STLEX` with a retry branch at `0x13ab2`, operating
through literal `0x20007d0c`. The catalog/source now mark the function
`raw-reconstructed`; the literal pool remains outside the function extent.

The only forced-Thumb direct `BL` caller found is `z_cstart` at `0x13b78`; its
bounded path sets `r4=0` before passing it as `r0`. With the callee's
literal-backed `r5` base `0x20007d10`, its `[r5,#4]` store is to `0x20007d14`,
not the Round 286 indexed slot cells `0x20000d04`/`0x20000f84`. This is
candidate-static bounded dataflow only: caller execution, semantic role of
`0x20007d0c`, exclusive-store success, and complete indirect/computed caller or
writer coverage remain unverified. Capture and image-pinned tests:
`research/source-captures/keyboard-candidate-indexed-worker-atomic-tail-round287-2026-12-14.md`
and `tests/test_indexed_worker_thread_atomic_tail_round287.py`.

Verification and next offline action are recorded in `keyboard-firmware/BUILD-LOG.md`.
Effective USBHSD `DATABUFSTART`, full computed/indirect writer census, scan
mapping, USB delivery, and authorized on-device parity remain open. No hardware
operation occurred; separate approval remains required before device write or
flash.

## Round 288 — candidate reset/idle-worker address crosswalk

The bounded `z_arm_reset` -> `z_arm_prep_c` path clears RAM `[0x20001a00,0x20009c94)` before calling `z_cstart`; the clear covers the worker atomic word `0x20007d0c` and candidate record base `0x20007d10`. The two bounded initializers between clear and startup write elsewhere: `z_data_copy` targets `[0x20000000,0x20001900)` (with a second zero-length copy), and `z_arm_interrupt_init` writes 60 bytes to MMIO `[0xe000e400,0xe000e43c)`. Computed/indirect writers and asynchronous interrupt effects remain open.

In the bounded `z_cstart` path, index zero reaches `setup_indexed_worker_thread`; the entry literal passes through `z_setup_new_thread` into the candidate `idle` routine, which loops through `arch_cpu_idle`/`WFI`. The setup then increments `0x20007d0c`. This supports idle-thread bookkeeping as the strongest local interpretation of the adjacent counter/record use. The numeric coincidence with mode-6 initializer offsets `+0x16c/+0x170` remains an address crosswalk only: structure ownership, object allocation/lifetime, runtime execution, and hardware behavior are unproved. Five pinned tests and evidence are in `research/source-captures/keyboard-candidate-worker-atomic-word-context-alias-round288-2026-12-14.md` and `tests/test_worker_atomic_word_context_alias_round288.py`.

## Round 289 — direct literal references to the indexed slot base

The full-image forced-Thumb literal-load screen finds four exact pool words for slot base `0x20000d00`, at `0x13034`, `0x13054`, `0x1307c`, and `0x13164`, with one annotated PC-relative `LDR` at `0x13022`, `0x13038`, `0x1305a`, and `0x130be`, respectively. These belong to the bounded getter, mapper, two-slot check helper, and configurator paths. No exact literal words for `0x20000f80`, `0x20000d04`, or `0x20000f84` occur in the image; slot 1 is computed from base plus stride. This screen covers only direct PC-relative literal loads, not computed/indirect references or writer completeness. Evidence and two image-pinned characterization tests are in `research/source-captures/keyboard-candidate-usbhsd-slot-literal-references-round289-2026-12-14.md` and `tests/test_usbhsd_slot_literal_references_round289.py`.

At the Round 289 checkpoint, the next offline action was to continue tracing computed slot-base def-use, pointer-cell aliases, and all candidate store forms; keep the mode-6 state and the Round 288 scheduler interpretation separate absent a complete pointer/dataflow path. Effective USBHSD `DATABUFSTART`, full computed/indirect writer coverage, scan mapping, USB delivery, and authorized on-device parity remain open. No device write or flash without separate approval.

## Round 290 — trace candidate HID report length into configuration template

The bounded candidate `HID_0` callback at `0x7e7c` looks up the literal name pointer `0x236fb`, enqueues candidate report descriptor pointer `0x23701` with length 152 through `0xd044`, then calls helpers that write `bInterfaceProtocol=1` at interface-descriptor offset `+7` and HID-class `wDescriptorLength=0x0098` at HID-descriptor-relative offsets `+7/+8` (interface-base `+16/+17`) through nested row pointers. The candidate interface descriptor has `bInterfaceSubClass=1`; the helper leaves `iInterface` at interface offset `+8` untouched. Under the previously recorded startup-copy mapping, these nested pointers resolve to candidate template bytes at `0x25361`; the image template fields begin as zero. This is a conditional candidate-static dataflow result, not a final-runtime configuration descriptor. Round 267's static phase order places this callback after `usb_enable`; attachment timing and whether a host can observe these writes are unresolved. The Round 290 analysis initially mislabeled byte `+7` as `iInterface`; Round 291 corrects that interpretation against USB-IF HID 1.11.

The candidate 152-byte report descriptor at `[0x23701,0x23799)` matches the raw 2026-12-01 passive IOKit hex and `RAW_REPORT_DESCRIPTOR` byte-for-byte. The older capture's “126 bytes” heading and six-key decoded-text line conflict with its own raw bytes: the hex parses to 152 bytes and encodes the 104-bit NKRO report-1 bitmap. `docs/PROTOCOL.md` now records that correction. This report-descriptor match is not a live configuration-descriptor capture.

Added `tests/test_usb_hid_descriptor_length_registration_round290.py` (5/5 focused) and `research/source-captures/keyboard-candidate-hid-descriptor-length-registration-round290-2026-12-14.md`. The final serial Python suite passed 531/531; the new test also passed `py_compile`. `tools/progress.py` reports 1,040/1,040 named definitions, 15/38 historically live-confirmed normal commands, 259,584/262,144 readable flash bytes, and 0/10 write-class operations; `tools/treemap.py` reports 21 modules; `progress.json` validated. No Rust source changed, so the host/Clippy/Cortex-M33 gates remain the 2026-12-14 checkpoint recorded above. No hardware, USB/HID, reset, write, erase, flash, or parity operation occurred.

## Round 292 — configuration-template phase order and EP0 response path

The phase-4 rows conditionally call the `usb_enable` wrapper before the `HID_0` binder. The latter queues the report descriptor and conditionally updates `bInterfaceProtocol` and HID `wDescriptorLength` in the candidate configuration-template copy. Separately, the Round 278 EP0 path installs a standard-request handler that can return the configuration descriptor selected from the phase-3 walk and read its `wTotalLength`. This links the later candidate-static field updates to bytes in the modeled configuration response, assuming the copy, phase callbacks, guards, and walk succeed.

The order leaves a timing question: whether setup handling can interleave before the following `HID_0` callback completes is not established. This is not evidence of an observed race, final SRAM, controller acceptance, transfer completion, or host receipt. Computed/indirect writers remain incompletely screened. Evidence and three pinned tests: `research/source-captures/keyboard-candidate-usb-config-template-phase-order-round292-2026-12-14.md` and `tests/test_usb_config_template_phase_order_round292.py`.

Verification: focused Round 290–292 tests passed 11/11; final serial Python suite passed 537/537. `py_compile` passed for the three changed regressions. No Rust source or build input changed; the 2026-12-14 host tests, Clippy, Cortex-M33 build, and ELF inspection remain the latest Rust evidence. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred.

## Round 293 — configurator confirms the computed slot stride

Round 289 found four direct literal loads of slot base `0x20000d00` (getter, mapper, two-slot check, configurator) and noted the absence of an exact literal word for slot 1 (`0x20000f80`) was "compatible with" the bounded code computing it as base plus 640 — an assumption left untraced. This round traces the bounded configurator's own instruction stream at `[0x13080,0x13164)` and finds it compute the per-index record address twice, independently: `add.w sl, r5, r4` after `muls r5, r7` with multiplier 640, and later `mla r4, r3, r7, r4` recomputing the same `640*index + base` sum from the original base register. Both forms share the Round 289 base literal. The configurator's lock word is acquired at the computed address plus `+24` via `LDAEX`/`STLEX`, matching the same `+24` offset the Round 289 getter checks with a plain `LDA`; other touched record offsets are `+13`, `+20`, `+628/+632`, and `+636`. This is a bounded confirmation of computed addressing within one already-identified routine, not a semantic account of the record, proof of runtime execution, or a complete writer/reader census; the three helper calls (`0x1d3f4`, `0x1d402`, `0x1d508`) and tail call `0x1316c` remain untraced.

Evidence and four pinned tests: `research/source-captures/keyboard-candidate-usbhsd-slot-configurator-computed-stride-round293-2026-12-14.md` and `tests/test_usbhsd_slot_configurator_computed_stride_round293.py`.

Verification: focused Round 293 tests passed 4/4; combined with Round 289 passed 6/6; final serial Python suite passed 541/541. No Rust source or build input changed; the 2026-12-14 host tests, Clippy, Cortex-M33 build, and ELF inspection remain the latest Rust evidence. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred. Next offline action: trace the three helper calls and tail call reached by the configurator for further record-offset writes, then extend the computed-address screen to the getter/mapper/check routines; continue the separate Round 292 configuration-template writer/reader census and EP0 ordering work. Live configuration bytes, startup execution, EP0 setup delivery, effective USBHSD `DATABUFSTART`, USB transfer, scan mapping, and hardware parity remain open. No device write or flash without separate approval.

## Round 294 — configurator's three init-helper calls

Round 293 left the configurator's three directly-called helpers (`0x1d3f4`, `0x1d402`, `0x1d508`) and tail call (`0x1316c`) untraced. This round traces the three helpers at the instruction level, using the same computed record address from Round 293. `0x1d3f4` (called with `record+28`) writes a two-word self-referential sentinel pair at `+28/+32` then zeroes `+36/+40` — the structural shape of a doubly-linked-list head initializer. `0x1d402` (called with `record+48`, a 0/1 lock-flag bit, and the constant `1`) writes two more self-referential sentinel pairs at `+48/+52` and `+64/+68` plus a `(value, limit)` pair at `+56/+60`, guarded by a `value<=limit` check that is unreachable at this call site given the fixed arguments. `0x1d508` (called with `record+72` and literal `0x1ce2d`) clears 16 bytes via a confirmed byte-fill loop (`0x1ded6`) then stores the literal — itself a code address, not a string — into `record+76`, identifying that field as a function pointer rather than a name pointer. Any resemblance to a named RTOS primitive (e.g. Zephyr `sys_dlist`/`k_sem`-style fields) is a structural observation only, not a confirmed type identity. The tail call `0x1316c` is traced only at its entry arguments; its own body (which depends on `record+4`, already covered separately by Round 286) remains out of scope.

Evidence and eight pinned tests: `research/source-captures/keyboard-candidate-usbhsd-slot-configurator-init-helpers-round294-2026-12-14.md` and `tests/test_usbhsd_slot_configurator_init_helpers_round294.py`.

Verification: focused Round 294 tests passed 8/8; final serial Python suite passed 549/549. No Rust source or build input changed; the 2026-12-14 host tests, Clippy, Cortex-M33 build, and ELF inspection remain the latest Rust evidence. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred. Next offline action: trace `0x1316c`'s own body against `record+4` (cross-reference Round 286), and screen for other direct or computed callers of `0x1d402`/`0x1d508`/`0x1ded6` to test whether the unreachable fail path at `0x1d41c` is exercised elsewhere; continue the separate Round 292 configuration-template writer/reader census and EP0 ordering work. Live configuration bytes, startup execution, EP0 setup delivery, effective USBHSD `DATABUFSTART`, USB transfer, scan mapping, and hardware parity remain open. No device write or flash without separate approval.

## Round 295 — instruction-level trace of helper `0x1316c`

Round 286's high-level summary of helper `0x1316c` ("calls `storage_device_pointer_valid` on the first two words through `r4`, then computes `r4+82` and stores it at `[r4+12]`; it also stores the slot base at `[r4+76]`") is now confirmed at the exact instruction level across the full bounded body `[0x1316c,0x132bc)`: `storage_device_pointer_valid` (`0x1d220`) is called at `0x13194` on `[r4+0]` and at `0x131ac` on `[r4+4]`; the `+12` write (`add.w r3,r4,#82` / `str r3,[r4,#12]`) is at `0x1322e`/`0x13232`; the `+76` write (`str r5,[r4,#76]`) is at `0x13250`. This round adds one finding Round 286 did not report: a conditional computation at `[r4+8]`, gated on a caller-supplied stack argument `r7` compared against the literal `38400` — at or below it, `0x024b76a0` is divided by `r7` (`UDIV`); above it, a fixed `1002` is stored instead. The threshold/clamp shape resembles a baud-rate-to-divisor calculation, but no caller is traced to confirm `r7` is actually a baud rate. Four callees (`0x1cf62`, `0x1d93a`, `0x1cfb0`, `0x1ced6`) and two branch paths (the `[r4]`/`[r4+4]` mismatch path and the `+16`/`+20` validity-check path) are noted with their call arguments but not traced further.

Evidence and seven pinned tests: `research/source-captures/keyboard-candidate-usbhsd-configurator-helper-body-round295-2026-12-14.md` and `tests/test_usbhsd_configurator_helper_body_round295.py`.

Verification: focused Round 295 tests passed 7/7; final serial Python suite passed 556/556. No Rust source or build input changed; the 2026-12-14 host tests, Clippy, Cortex-M33 build, and ELF inspection remain the latest Rust evidence. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred.

Next offline action: trace the four untraced callees (`0x1cf62`, `0x1d93a`, `0x1cfb0`, `0x1ced6`) and the `[r4]`/`[r4+4]` mismatch and `+16`/`+20` validity branches; screen for other direct/computed callers of `0x1316c` to test whether the `r7`/baud-divisor path and the unreachable `0x1d402` fail path are exercised elsewhere; continue the separate Round 292 configuration-template writer/reader census and EP0 ordering work. Live configuration bytes, startup execution, EP0 setup delivery, effective USBHSD `DATABUFSTART`, USB transfer, scan mapping, and hardware parity remain open. No device write or flash without separate approval.

## Round 296 — candidate pin-mux identifies four physical MCU package pins

This round shifts from the USBHSD disassembly trail to a hardware-oriented trace: the already-cataloged `configure_pin_muxes_for_analog_function` at `0x6098`, called at `0x616a` inside the same `configure_sctimer_channels_for_kscan_adc` body that `kscan_adc_init` (Round 163, four real direct callers) tail-calls, writes `FUNC=4`/`DIGIMODE=1` (mask `0xfffffef0`, or-value `0x104`, both verified against raw image bytes, not only the decompiler) into exactly four IOCON registers at offsets `0x4c/0xfc/0x90/0x68` from base `0x40001000`. Decoded against the vendored CMSIS IOCON layout (`port*0x80 + pin*4`), those are `PIO0_19`, `PIO1_31`, `PIO1_4`, `PIO0_26`. Cross-referenced against NXP's public `LPC55S2x/LPC552x` data sheet (freely downloadable, not proprietary), `FUNC=4` on the `LPC5526JBD100` HLQFP100 package selects `SCT0_OUT2` (package pin 90), `SCT0_OUT6` (pin 91), `SCT0_OUT0` (pin 1), and `SCT0_OUT5` (pin 60) respectively. This identifies four specific, physically locatable MCU pins configured as SCTimer PWM outputs by scan/ADC-adjacent code, derived entirely from already-possessed firmware plus public vendor documentation — no schematic, continuity trace, or board-specific source was needed. It does not establish that these channels drive the key-matrix/sensor-mux lines, which PCB trace or connector each routes to, or any runtime fact.

Evidence and eight pinned tests: `research/source-captures/keyboard-candidate-sctimer-pinmux-package-pin-identification-round296-2026-12-14.md` and `tests/test_sctimer_pinmux_package_pin_identification_round296.py`.

Verification: focused Round 296 tests passed 8/8; final serial Python suite passed 564/564. No Rust source or build input changed; the 2026-12-14 host tests, Clippy, Cortex-M33 build, and ELF inspection remain the latest Rust evidence. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred.

Next offline action: trace the remainder of `configure_sctimer_channels_for_kscan_adc`'s 632-byte body (only partially covered by Round 163) to see how the four SCTimer channels are scheduled/triggered; check the four identified package pins (1, 60, 90, 91) against any board photo or schematic if one becomes available, and in parallel continue the Round 292 configuration-template writer/reader census, the Round 295 untraced-callee trace, and EP0 ordering work. Live configuration bytes, startup execution, EP0 setup delivery, effective USBHSD `DATABUFSTART`, USB transfer, scan mapping, board-level pin routing for the four identified pins, and hardware parity remain open. No device write or flash without separate approval.

## Round 297 — full body trace of `configure_sctimer_channels_for_kscan_adc`

Round 296 traced only the pin-mux call inside this 632-byte function (`[0x6154,0x63cc)`). This round traces the rest of its body against already-established base-address identities (`SCT0_BASE_NS=0x40085000`, `INPUTMUX_NS=0x40006000`): two `INPUTMUX_NS` indexed-helper calls (`0x1ac06`, args `(1,16)` and `(2,13)`) run between `SCTIMER_Init` and two `SCTIMER_CreateAndScheduleEvent` calls (masks `0x2400`/`0x2800`); either call failing returns `0xFFFFFFFF`, otherwise the function proceeds through an 8-iteration loop (indices `r7+1..r7+7` then `r7+0`) calling `0x5f70`/`0x10750` per index, several OR/AND-clear read-modify-writes into numeric SCT0-base-relative offsets (not named — no vendored SCT register header exists in this repository, unlike the IOCON header Round 296 used), two fixed-RAM table-lookup stores, a call to the already-catalogued generic-writer wrapper `0x18024` with literals `0x1e5c0`/`0x5f35`, three final fixed-value writes, and returns `0` on success. This is the function's complete control flow; it does not establish SCT0 register semantics, the called helpers' internal behavior, which loop iteration maps to which of Round 296's four physically pinned channels, or any runtime/board fact.

Evidence and eight pinned tests: `research/source-captures/keyboard-candidate-sctimer-configurator-full-body-round297-2026-12-14.md` and `tests/test_sctimer_configurator_full_body_round297.py`.

Verification: focused Round 297 tests passed 8/8; final serial Python suite passed 572/572. No Rust source or build input changed; the 2026-12-14 host tests, Clippy, Cortex-M33 build, and ELF inspection remain the latest Rust evidence. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred.

Next offline action: trace `0x10768`, `0x15f56`, `0x5f70`, and `0x10750` to learn what the 8-iteration loop configures per index and whether it maps onto Round 296's four physically pinned `SCT0_OUTn` channels; look for a vendored or public SCT0 register-field reference to name the numeric offsets found this round; continue the Round 292 configuration-template writer/reader census and the Round 295 untraced-callee trace. Live configuration bytes, startup execution, EP0 setup delivery, effective USBHSD `DATABUFSTART`, USB transfer, scan mapping, board-level pin routing, and hardware parity remain open. No device write or flash without separate approval.

## Round 298 — Round 297's "untraced" callees are already named in `src/`

Round 297 described `0x10768`, `0x15f56`, and `0x5f70` as not independently catalogued by name. That was inaccurate: all three already have real, previously-reconstructed, `status: ok` C definitions in this repository — `read_u32_at_0x200079ec` (`src/module_00010000_00011fff.c`), `schedule_two_events_and_link_masks` (`src/module_00014000_00015fff.c`), and `configure_sctimer_pwm_edge_event_and_outputs` (`src/module_00004000_00005fff.c`). Cross-referencing their bodies against Round 297's loop trace shows `configure_sctimer_pwm_edge_event_and_outputs`'s channel-index argument (the loop's `0..7` values) selects an 8-byte-stride register pair at `SCT0_BASE_NS+0x300`/`+0x308` per channel, confirming the loop configures **all eight** `SCT0_OUTn` edge events, not only the four channels Round 296 found physically pinned to package pins (`SCT0_OUT0/2/5/6`). Why the other four (`OUT1/3/4/7`) are configured with no corresponding pin-mux call found so far is not established — internal-only use, reservation, or an untraced pin-mux call are all possible. An independent 2026-11-30 capture (different disassembler, earlier pass) reached compatible conclusions for the same function, corroborating Round 297 rather than adding new evidence; the two capture lines were not previously cross-linked.

Evidence and seven pinned tests: `research/source-captures/keyboard-candidate-kscan-adc-helpers-cross-reference-round298-2026-12-14.md` and `tests/test_kscan_adc_helpers_cross_reference_round298.py`.

Verification: focused Round 298 tests passed 7/7; final serial Python suite passed 579/579. No new binary disassembly was performed (source-citation/cross-reference round); no Rust source or build input changed; the 2026-12-14 host tests, Clippy, Cortex-M33 build, and ELF inspection remain the latest Rust evidence. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred.

Next offline action: search for any additional pin-mux call that might route `SCT0_OUT1`/`OUT3`/`OUT4`/`OUT7` to other package pins, or establish they are internal-only; look for a vendored or public SCT0 register-field reference to name the numeric offsets found in Rounds 297-298; continue the Round 292 configuration-template writer/reader census and the Round 295 untraced-callee trace. Live configuration bytes, startup execution, EP0 setup delivery, effective USBHSD `DATABUFSTART`, USB transfer, scan mapping, board-level pin routing, and hardware parity remain open. No device write or flash without separate approval.

## 2026-12-15 — first real (non-stub) hardware bring-up code: IOCON pin-mux + SCTimer default-config

This is a different kind of entry than the Round-N disassembly captures above: real Rust/C engineering, not firmware archaeology. Pivoting from disassembly to wiring, now that Round 296/297 gave confirmed register facts to wire against.

Added `kb_core::pin_mux` (pure, host-testable address/mask/or-value math for the four IOCON registers Round 296 confirmed; `#![forbid(unsafe_code)]`, zero I/O) and `kb-mcu::pin_mux` (the real `read_volatile`/`write_volatile` MMIO using that math). Vendored `fsl_sctimer.c` (BSD-3-Clause, same NXP `LPC5526_DFP.26.06.00` pack already used for `fsl_clock.c`; license-checked the same way) and added `kb-mcu`'s own `csrc/sct_bringup.c` glue calling `SCTIMER_GetDefaultConfig`/`SCTIMER_Init` — exercised from `kb-mcu::sct_bringup` via a plain-scalar FFI boundary (same pattern as the existing `nxp_clock.rs`, avoiding any `sctimer_config_t` struct-layout ABI risk). `main.rs` now calls both for real at boot, replacing the previous "generic logic only, nothing hardware-facing" state for this slice.

Deliberately stopped before porting the candidate's further per-channel SCTimer edge-event scheduling (`schedule_two_events_and_link_masks`/`configure_sctimer_pwm_edge_event_and_outputs`): Round 298 flagged an unresolved question (why only 4 of the 8 internal `SCT0_OUTn` channels those functions configure are physically pinned out) that should be resolved before committing a faithful port as "real" driver code. Real ADC sampling (an actual `ScanSource` impl) remains unwired — it needs the ADC *input* pins' own pin-mux trace, which Round 296/297 did not establish (those rounds found SCTimer *output* pins, not ADC input pins); `fsl_lpadc.c`/`.h` are not vendored yet for that reason.

This only needs to build and link for Cortex-M33; nothing in this repository flashes or executes it on real hardware. No device-write/flash approval has been sought or is implied.

Verification: `cargo test -p kb-core` 153/153 (105 unit + 48 integration, up from 146 total — 7 new `pin_mux` tests); `cargo clippy -p kb-core -- -D warnings` clean; `cargo build -p kb-mcu --release --target thumbv8m.main-none-eabihf` clean; `cargo clippy -p kb-mcu --release --target thumbv8m.main-none-eabihf -- -D warnings` clean. Python evidence suite unaffected (579/579, unchanged by this round since it only touches disassembly captures, not Rust).

Next step: resolve the Round 298 SCT0_OUTn 8-vs-4-channel question before porting the edge-event scheduling; separately, find or trace the ADC input pins' pin-mux configuration to unblock a real `ScanSource` implementation.

## 2026-12-15 — functional scan-to-report path: fail-closed ADC acquisition boundary + board-independent USB control state machine

Larger milestone, building directly on the 2026-12-15 pin-mux/SCTimer bring-up above: a real, testable scan-to-report path, plus the first board-independent USB enumeration/HID-request state machine. Closes everything buildable without a physical board; the unconfirmed-ADC-input-pin question is explicitly deferred, not worked around.

**`kb_core::adc_scan`** (new, 6 host tests): the evidence-backed acquisition boundary. `ChannelAssignment::{Unconfirmed, Confirmed(u8)}` makes "do we actually know which ADC channel this key reads" a type-level fact rather than an assumption. `AdcScanSource<R: AdcChannelReader, N>` implements `ScanSource<N>` and fails closed -- rejects the *whole* frame with `ScanError::UnconfirmedChannel` the instant any key index is unconfirmed, before calling the register-access trait at all. One test drives this through the real `Matrix` pipeline end to end (acquisition failure -> calibration/actuation/layers never advance -> no HID frame reaches the sink), tying the acquisition boundary to the existing (already solid) offline fixtures in `tests/simulation.rs`/`tests/scan_source.rs`.

**`kb-mcu::adc_scan`**: the real-hardware side. Vendored `fsl_lpadc.c` (fetched fresh from the same NXP `LPC5526_DFP.26.06.00` pack as `fsl_sctimer.c`, BSD-3-Clause, same license-check process) plus `csrc/lpadc_bringup.c` glue calling `LPADC_GetDefaultConfig`/`LPADC_Init` -- real module-level bring-up (clock ungate, module/FIFO reset, NXP's own defaults), same confirmed-safe bar as the SCTimer/clock bring-up. `Lpadc0Reader` implements `AdcChannelReader` but its `read_channel` unconditionally returns `LpadcError::ChannelConfigNotImplemented` -- a deliberate, permanent gate, not a TODO: per-channel conversion triggering needs the ADC *input* pin-mux trace this project does not have (Round 296/297 found SCTimer *output* pins, a different question). `main.rs` constructs `AdcScanSource` with every key `Unconfirmed`, proving the whole chain links and fails closed correctly without ever reaching `Lpadc0Reader`.

**`kb_core::usb_control`** (new, 14 host unit tests + 2 integration tests): a board-independent USB 2.0 §9.4 / HID 1.11 §7.2 control-endpoint (EP0) state machine -- `DeviceState` (Default/Addressed/Configured), `GET_DESCRIPTOR`/`SET_ADDRESS`/`SET_CONFIGURATION`/`GET_CONFIGURATION`/`GET_STATUS`, and HID class `GET_IDLE`/`SET_IDLE`/`GET_PROTOCOL`/`SET_PROTOCOL` (`GET_REPORT`/`SET_REPORT` explicitly `Stall`, not fabricated, since this module holds no live report buffer). Generic over caller-supplied descriptor bytes -- it embeds no CPro-specific data itself. `tests/usb_enumeration.rs` drives a full offline enumeration sequence using the two descriptor sets this project actually has confirmed (`RAW_DEVICE_DESCRIPTOR`, cross-confirmed candidate+live; `RAW_REPORT_DESCRIPTOR`, live-captured) plus a synthetic configuration-descriptor fixture for the one piece without a confirmed capture (same disclosed-fixture convention as the existing `tests/usb_configuration.rs`).

Verification: `cargo test -p kb-core` 175/175 (125 unit incl. 20 new, 50 integration incl. 2 new; up from 153); `cargo clippy -p kb-core -- -D warnings` clean; `cargo build -p kb-mcu --release --target thumbv8m.main-none-eabihf` clean; `cargo clippy -p kb-mcu --release --target thumbv8m.main-none-eabihf -- -D warnings` clean. Python evidence suite unaffected (579/579). No device write, flash, reset, or hardware execution; build/link only.

Still explicitly open: the ADC input pin-mux trace (needed before any key can report a real sample); resolving Round 298's SCT0_OUTn 8-vs-4-channel question before porting per-channel SCTimer edge-event scheduling; wiring `usb_control::ControlEndpoint` to a real USB peripheral endpoint (still generic logic only, no register access); GET_REPORT/SET_REPORT once a live report buffer exists to back them.

## 2026-12-15 — deterministic device harness: ControlEndpoint + Matrix integration, reconnect resync, bounded backpressure/error recovery

Builds directly on the fail-closed ADC acquisition boundary and board-independent USB control state machine above (`f4499cb`): a real integration layer tying them together into one testable device model, plus a comprehensive fixture-driven scan-to-report trace exercising it end to end.

**`kb_core::device::Device`** (new, 5 host unit tests): wraps one `ControlEndpoint` + one `Matrix`, adding the one piece of transport policy neither piece has alone -- HID reports only ever reach a sink while the device is `Configured` (calibration/actuation/layer state still advances every tick regardless, matching real scanning hardware), and a reconnect (first tick after a fresh `Configured` transition) forces one unconditional resubmission of the current report via the new `Matrix::resubmit_current` method, so a host that was just reset doesn't miss an already-held key. Resync correctly stays pending across a busy keyboard sink and retries on the next tick (new `ControlEndpoint::reset` models a USB bus reset distinct from any SETUP request, returning to `Default`/Report-protocol/zero-idle per USB 2.0 §9.1.1.4 and HID 1.11 §7.2.6, while deliberately leaving `Matrix`'s own key/layer/calibration state untouched -- a bus reset is a transport event, not a power-on reset of keyboard settings).

**`tests/device_harness.rs`** (new, 2 integration tests): an 8-phase fixture trace through the real `Device`/`Matrix`/`AdcScanSource`/`ControlEndpoint` types (no duplicate toy logic) -- unconfigured scanning with withheld delivery, enumeration with a reconnect resync of an already-held key, release through a genuinely non-flat calibration curve (not the common flat-LUT shortcut), a layer-hold key shadowing a keyboard binding to a media binding (both report types changing correctly in one tick), bounded keyboard-sink backpressure with retry-until-delivered recovery, an ADC acquisition-boundary fault that rejects a whole frame without wedging the device, and a bus reset + full re-enumeration + second reconnect resync of the still-held key.

**`kb-mcu::usb_endpoint::UsbEndpointAdapter`** (new): the "thin adapter behind a fail-closed boundary" for where register/endpoint facts actually are confirmed (the real `USB0_BASE_NS`/`USBHSD_BASE_NS` addresses from the vendored NXP CMSIS headers) versus where they are not (which controller this board uses, its endpoint-buffer/`DATABUFSTART`/`EPLISTSTART` layout -- Round 279-283's candidate disassembly traces explicitly could not pin these). Implements the real `NkroSink`/`ConsumerSink` traits so it type-checks everywhere a real transport would plug in, but every `submit` call is a documented, permanent no-op -- no `unsafe`, no MMIO, nothing fabricated. `main.rs` now constructs a real `Device` + `UsbEndpointAdapter` pair and calls `scan_tick` every loop iteration, proving the new integration layer links into the Cortex-M33 cross-build.

Verification: `cargo test -p kb-core` 185/185 (133 unit incl. 5 `device` + 3 others, 52 integration incl. 2 new `device_harness`; up from 175); `cargo clippy -p kb-core -- -D warnings` clean; `cargo build -p kb-mcu --release --target thumbv8m.main-none-eabihf` clean; `cargo clippy -p kb-mcu --release --target thumbv8m.main-none-eabihf -- -D warnings` clean. Python evidence suite unaffected (579/579). No device write, flash, reset, probe, or other hardware operation occurred.

Still explicitly open, unchanged: the ADC input pin-mux trace and key-index-to-channel mapping; which of `USB0`/`USBHSD` this board actually uses and its endpoint-buffer facts; Round 298's SCT0 8-vs-4-channel question.

## 2026-12-15 — configuration/remapping/persistence vertical slice closed (offline)

From reviewed `9b1dc12`: closed the offline configuration/
remapping/persistence slice through the real code path (no parallel
mock). New `kb_core::config_protocol` — synthetic `0x80+` command
space over the live-confirmed 64-byte companion envelope (factored
`companion::build_response`) — wires profile selection, per-key
actuation updates, binding/layer remaps, save, and reload into the
actual `ProfileBank` + `Device`/`Matrix`, with effects observable
through real keyboard/consumer HID reports. New supporting
primitives: `Matrix::set_actuation`, atomic `Matrix::apply_settings`,
`Keymap::replace_bindings`, `ProfileBank::save_profile_simulating_power_loss`,
`ProfileBank::load_selected_or_defaults`, `MockFlash::corrupt_bit`.
Proven by 7 unit + 5 integration tests: durable round-trip across
simulated reboot over `MockFlash` storage; total rejection (no
partial state change) of candidate-table bytes, malformed lengths,
out-of-range indices, invalid configs, malformed bindings, and
reload-with-nothing-saved; safe-default recovery from CRC-damaged
records; interrupted-save leaves previous good record intact.
197/197 `kb-core` tests, Clippy clean host+target, cross-build
clean, Python 579/579. Explicitly NOT claimed: any live companion
transport, real command-byte parity with the candidate dispatch
table, ADC input routing, real descriptors, or endpoint facts —
all remain gated pending board/schematic evidence. No hardware
probe, write, transfer, or flash.

## 2026-12-15 — host companion/simulator CLI (kb-sim)

Made the offline firmware usable from a real host entry point.
New workspace crate `kb-sim`: subcommands for device identity/
capabilities, profile list/select, remap, per-key actuation, save,
reload, a simulated power cycle, an input replay that emits real
keyboard/media HID reports, and a raw escape hatch for exercising
unknown/malformed companion commands directly — every one wired
through the real `kb_core::config_protocol`/`Device`/`Matrix`/
`ProfileBank` path, never a parallel host-only stub. Two isolated
boundaries so a real-USB backend and a real flash backend could
each be added later without CLI semantics changing: a `Transport`
trait (today only the in-memory `SimTransport`) and durable local
simulated storage (`persistence.rs`, versioned/magic-checked,
write-via-temp-then-rename) separate from a session cache
(`session.rs`, models "still powered on between separate CLI
invocations," reusing `kb_core::storage`'s own record encoding).
Unverified wire IDs, descriptor content, and key/layer counts are
explicitly labeled as this project's own synthetic demo shape, not
confirmed CPro facts (`device_shape.rs`). Good, non-panicking errors
for corrupt/truncated/version-mismatched state files, unknown
companion commands, and malformed CLI input. Proven end-to-end by
`tests/cli_end_to_end.rs` driving the actual compiled binary through
one continuous workflow: new profile -> remap -> actuation -> save
-> simulated power cycle -> replay, observing real HID report bytes
the whole way. `cargo test --workspace` (excluding the cross-only
`kb-mcu`) 199/199, Clippy clean across `kb-core`/`kb-sim`
(all-targets) and `kb-mcu` (host + Cortex-M33), cross-build clean,
Python 579/579. No hardware probe, device write, live USB transfer,
flash, or new permissions.

## 2026-12-15 — full-size layout + versioned layout import/export/validation

From reviewed 4bfb377: made the companion workflow usable for a full
keyboard layout, not only the 6-key demo. Generalized every `kb-sim`
module over the device shape's const dimensions and added a second
concrete shape (`shapes::full`, 104 keys/3 layers/4 profiles, US
ANSI-shaped, built entirely from real public HID Usage Tables
keycodes -- `kb_core::keycode` gained the missing standard
punctuation/nav-cluster/keypad/application constants). `--layout
demo|full` selects which shape every subcommand runs against,
monomorphized from one shared generic command-dispatch function --
the original demo shape is unchanged and still the default. Added a
versioned, human-readable TOML layout import/export/validation
format (`layout_file.rs`) carrying per-key actuation and per-layer
bindings, with an embedded shape fingerprint so a file from the wrong
`--layout` is rejected with a specific message; validation collects
every problem and import is strictly all-or-nothing, applied through
the same atomic `Matrix::apply_settings` the real reload path already
uses. The on-disk state-file format gained an explicit shape
fingerprint header (version bumped 1->2) so a demo-shaped state file
can't be silently misread under `--layout full`. Proven end-to-end
against the actual compiled binary: full-layout export -> edit ->
import -> save -> simulated power cycle -> replay (observing the
Fn/media layer and a remap/"gaming" layer via real HID report bytes),
plus explicit rejection tests (wrong shape, incomplete file) proving
nothing changes on a rejected import -- and the original demo
end-to-end test suite passes unmodified. `cargo test --workspace`
(excluding the cross-only `kb-mcu`) 202/202 (up from 199), Clippy
clean across `kb-core`/`kb-sim` (all-targets) and `kb-mcu` (host +
Cortex-M33), cross-build clean, Python 579/579. No hardware probe,
device write, live USB transfer, flash, or new permissions. The
104-key layout's physical arrangement and layer-key choices are
explicitly this project's own fixture, not a captured CPro layout.

## 2026-12-15 — calibration/diagnostic workflow for the analog scan pipeline

From reviewed `b84e38c`: made the 104-key simulator useful for
diagnosing per-key analog response, not just editing presets. Added
a `calibrate <script> [--keys <indices>]` subcommand that replays the
same scripted-sample-trace grammar `replay` already uses through the
real scan/actuation/layer pipeline and prints per-key raw sample,
calibrated travel distance, press state, press/release event, and
rapid-trigger mode each tick -- backed by a new, additive
`kb_core::pipeline::KeyDiagnostic`/`Matrix::
step_and_submit_all_with_diagnostics` that exposes values the
pipeline already computes internally without changing the real
embedded scan-tick path at all (proven by a cross-check regression
test against the unmodified `step_and_submit_all`). Confirmed the
core's already-implemented rapid-trigger reversal behavior end-to-end
through the actual CLI: a rapid-trigger key releases on a sample
reversal nowhere near its own release point, while an identically-
actuated normal-mode key does not. `--keys` rejects out-of-range or
unparseable indices ("unusable endpoints") before any tick runs, and
malformed/partial script lines ("noisy data") are rejected via the
same all-problems parser `replay` already has -- both all-or-nothing.
Restored read access to the retired v1 persistence format (the exact
historical 16-byte header, confirmed directly from `4bfb377`'s own
source, not guessed) with migration gated to the one shape v1 ever
had; the original v1 bytes are preserved at `<path>.v1.bak` before
this run's save overwrites the file, verified by a dedicated
migration test. A comprehensive end-to-end test carries one full
profile through calibration, remap, rapid-trigger actuation, save, a
simulated power cycle, and a replay run twice with byte-identical
output (reproducibility). `cargo test --workspace` (excluding the
cross-only `kb-mcu`) all green (143 `kb-core` unit tests, up from
141, every integration suite unchanged, 10 `kb-sim` integration
tests, up from 4), Clippy clean across `kb-core`/`kb-sim`
(all-targets) and `kb-mcu` (host + Cortex-M33), cross-build clean,
Python 579/579. No hardware probe, device write, live USB transfer,
flash, or new permissions. No new companion wire command was added
for this -- the diagnostic surface is explicitly simulator-side
instrumentation, not a claim about any confirmed on-device
diagnostic protocol.

## 2026-12-15 — real sample-derived calibration for the analog pipeline

From reviewed `2490423`: turned the analog diagnostic workflow into
genuine sample-derived calibration. `capture-calibration <rest>
<pressed>` accepts two recorded raw-sample batches -- every key at
rest, every key fully pressed -- each line explicitly identifying
its key, never line-order position. A robust per-key endpoint (the
median of repeated samples) is computed per batch, and every key is
validated -- missing from either batch, excessive within-batch
noise, or an unusable (too small or wrong-direction) span -- with
every problem across every key collected before anything is built
or applied; a single invalid key rejects the whole capture with no
state-file side effect. All tolerances are this importer's own
disclosed thresholds, explicitly not a measured real CPro board
spec, and every sample value this crate's tests use is disclosed as
a synthetic capture fixture. A valid capture builds one real
`kb_core::KeyLut` per key via `KeyLut::new` itself (never a shadow
calculation) and applies it through a new, additive
`Matrix::apply_calibration`/`calibration()` pair, kept deliberately
separate from the existing `apply_settings`/`persistent_settings`
since a per-key calibration curve models a physical sensor, not a
logical profile. A new versioned, shape-fingerprinted calibration
file format backs `export-calibration`/`import-calibration`; an
auto-loaded calibration sidecar means its absence is the verified,
explicit "no calibration profile" default, and -- modeling physical
sensor state rather than a profile edit -- it survives `reboot`
without ever needing `save`. New end-to-end tests prove the same raw
sample produces a different real HID outcome before vs. after a
capture (on both the demo and full-size fixture), that every
rejected capture leaves the prior calibration completely untouched,
and the milestone's comprehensive proof: one full-size fixture
through capture import, export, reload onto a brand-new device,
remap, rapid-trigger actuation, save, a simulated power cycle, and a
replay run twice with byte-identical output. `cargo test --workspace`
(excluding the cross-only `kb-mcu`) all green (3 new `kb-core` unit
tests, 14 new `kb-sim` unit tests, 3 new `kb-sim` end-to-end tests,
every pre-existing test unmodified and still passing), Clippy clean
across `kb-core`/`kb-sim` (all-targets) and `kb-mcu` (host +
Cortex-M33), cross-build clean, Python 579/579. No hardware probe,
device write, live USB transfer, flash, or new permissions.

## 2026-12-15 — USB keyboard lifecycle: independent resync tracking

From reviewed `94fe0b1`: traced the existing virtual `Device`
(`kb-core::device`, the same type `kb-mcu` drives) first -- its
configuration gating, held-key resync, `ControlEndpoint` protocol/
idle negotiation, bus-reset re-enumeration gating, and ordinary
busy-sink retry were all already implemented and are untouched. The
one real gap found and closed: the reconnect resync used a single
combined flag cleared when the keyboard half alone succeeded, which
could permanently strand a still-held media key's report if the
consumer endpoint was busy at the exact resync moment and the held
value already equalled `last_accepted_consumer` (ordinary
change-detected retry never re-attempts an unchanged value). The
pending state is now two independent flags
(`needs_resync_keyboard`/`needs_resync_consumer`, each cleared only
on its own sink's acceptance; `needs_resync()` kept as their
disjunction), with both halves still attempted per call via the
existing `Matrix::resubmit_current`. Two new deterministic
regression tests drive held keyboard and held media keys through
reset/reconnect under per-endpoint backpressure and prove current
state is re-delivered from live matrix state once each endpoint
frees up -- verified red under a temporary revert to the old
combined-flag logic, green with the fix. Deliberately not added:
boot-protocol output-shape switching -- `SET_PROTOCOL` already
round-trips, but report ID 1's one confirmed shape is a 104-bit NKRO
bitmap and no confirmed keyboard-interface subclass/protocol values
exist, so switching shapes would invent undocumented stock behavior;
all confirmed descriptor/wire facts intact. `cargo test --workspace`
(excluding the cross-only `kb-mcu`) all green (148 `kb-core` unit
tests, up from 146), Clippy clean across `kb-core`/`kb-sim`
(all-targets) and `kb-mcu` (host + Cortex-M33), cross-build clean,
Python 579/579. No real USB access, hardware probe, device write,
flash, or new permissions.

## 2026-12-16 — kb-sim USB simulator lifecycle gap: bus reset/reconnect reachable from the CLI

From reviewed `51e0fa5`: that milestone fully closed
`kb_core::device::Device`'s own reconnect-resync correctness (traced
and tested at the `kb-core` unit/integration level), but nothing in
`kb-sim` -- the actual companion/simulator CLI a user or a future
real-USB transport sits behind -- ever called `Device::reset()` at
all. `SimTransport` enumerates once, eagerly, at construction and
never again; the `Reboot` subcommand models a full process restart/
power cycle (session cache discarded, settings reloaded from the
profile bank), a different real-world event from unplugging and
replugging a still-powered-on device. The `replay` script format had
no way to express a bus reset mid-script, so the exact resync path
`device_harness.rs`'s bus-reset-and-reconnect phase already proves at
the `kb-core` crate boundary was provably never reached from `kb-sim`
above it -- a real, checked-in-but-untested lifecycle gap, not a
guessed one.

Closed with a minimal, deliberately separate addition rather than
widening `calibrate`'s existing script grammar (a bus reset mid-
calibration-capture is not a meaningful concept there): a new
`replay::parse_replay_script`/`ReplayEvent<KEYS>` (`Tick`/`Reset`)
recognizes a case- and whitespace-insensitive `RESET` line between
ordinary comma-separated sample lines; `calibrate`'s own
`parse_script` is untouched. Added `Transport::reset(&mut self)` to
the transport trait every subcommand already goes through;
`SimTransport::reset` calls the real `Device::reset()` then
immediately re-enumerates (`SET_ADDRESS`+`SET_CONFIGURATION`), mirroring
a real unplug/replug on a still-powered device rather than leaving it
unconfigured. `main.rs`'s `replay` handler now dispatches each
`ReplayEvent` to either `Transport::tick` (unchanged output) or
`Transport::reset` (a new, clearly labeled output line), so a held
key's forced resubmission on the very next tick after a mid-script
`RESET` is directly observable through the real compiled binary, not
just `kb-core`'s internal unit tests. Four new `replay`-module unit
tests (RESET recognition amid sample/comment/blank lines, case/
whitespace insensitivity, malformed-line-number reporting alongside
resets, and a guard against accidentally treating `RESET!`-style
lines as the directive) plus one new `cli_end_to_end` integration
test driving the actual `kb-sim` binary through press -> `RESET` ->
same-depth re-tick, asserting the post-reconnect tick is
`configured=true` and force-resubmits the still-held key even though
its raw sample is byte-identical to the already-delivered value (the
exact case ordinary change-detected delivery alone would silently
skip). TDD discipline followed throughout: each new test was verified
RED (a targeted revert of only the production code, confirming the
specific missing-item compile error, not a typo) before being made
GREEN. `cargo test --workspace` (excluding the cross-only `kb-mcu`)
all green (148 `kb-core` unit tests unchanged, 18 `kb-sim` unit tests
up from 14, 14 `kb-sim` end-to-end tests up from 13), Clippy clean
across `kb-core`/`kb-sim` (all-targets), Cortex-M33 cross-build clean.
Offline only: no device access, SSH, bootloader, or hardware write of
any kind was performed or needed for this change -- it is pure
`kb-core`-to-`kb-sim` wiring plus tests, exactly as scoped.
