# Centerpiece Pro MCU — Known Unknowns and Open Gaps

> **Scope and evidence status (updated 2026-12-11).** This document analyzes the public CDN
> candidate for the Centerpiece Pro MCU, version `0.6.2-362dfdd`, SHA-256
> `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The candidate was downloaded
> from XPanel's public CDN and its hash matched on 2026-11-27. Later read-only flash dumps confirmed
> the candidate's full 153,296-byte image at address zero on the physical unit. The current backup
> covers readable flash `[0,0x3f600)` only; the final 2,560 bytes remain protected/unreadable. See §1
> and `docs/HARDWARE-SOFTWARE-MAP.md` §7 for exact hashes and paths. This byte match does not
> authenticate the vendor, prove runtime behavior, reveal protected-tail contents, or establish that
> the candidate remains the latest release.
>
> Behavioral findings below remain static unless labeled otherwise. The 2026-11-27 normal-mode GET
> response remains unverified (§9). A read-only NXP bootloader session, flash backup, and reset were
> performed 2026-12-11. **No firmware write, erase, update, or flash command has been sent.**

## 1. Candidate-image byte identity and installed-range verification (updated through 2026-12-11)

- **Before 2026-11-27:** the candidate hash was only a local fingerprint; no vendor-signed manifest or installed-build attestation was found.
- **2026-11-27 CDN fetch:** the candidate bytes/hash were reproduced from the public distribution endpoint, establishing identity with that response on that date, not that it remains the latest release.
- **Live flash comparison (2026-12-01 and 2026-12-11):** the full 153,296-byte candidate image at address zero matches the readable physical flash byte-for-byte. The fresh 2026-12-11 readable-range dump `[0,0x3f600)` is 259,584 bytes, SHA-256 `74024f4ec09708691a6d4e51093609797ac9358a6746627b65bd2f4de9fd2f81`, identical to the 2026-12-01 dump. The final 2,560 bytes `[0x3f600,0x40000)` remain protected/unreadable and are excluded. The ignored local backup is `backups/cpro-pro-mcu-flash-backup-2026-12-11.bin`; see `docs/HARDWARE-SOFTWARE-MAP.md` §7.
- **Limits:** byte identity establishes the candidate image is present at flash address zero; it does not authenticate the vendor, establish signing/anti-rollback policy, exact silicon revision, active runtime configuration, or protected-tail contents.

### Candidate-static scanner details (not runtime proof)

Separate candidate-static disassembly shows `0xe9dc` reading a signed discriminator from `0x20007814`; a bounded trace connects it to per-key table interpolation from a RAM region at `0x20005430`, then through record `0x200059f4`. Follow-up analysis traces two linked DMA descriptors configured by `0x1fa4`/`0x1a50`: fixed source `0x400a0300`, incrementing destination in `0x20005430`, and 69+3 32-bit transfers. The 2026-12-11 readback confirms the candidate bytes occupy flash `[0,153296)` on this unit. Exact LPC5526 headers additionally match candidate accesses to ADC0 FCTRL0 (`+0xe0`), RESFIFO0 (`+0x300`), watermark value 2 and FIFO0 DMA enable (`+0x1c`). The candidate passes selector 21 to its DMA setup helper; the exact-part SDK assigns request 21 to ADC0 FIFO0, but the helper's routing/mux writes have not been reconciled to LPC5526 INPUTMUX, so the effective hardware request path and runtime DMA execution remain unverified. See `research/source-captures/keyboard-candidate-lpadc-dma-exact-part-crosscheck-2026-12-11.md` and `docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md`. The eight `0x1ed0` calls select three GPIO mask bits from index bits 0..2 (port-field 0 bit 19; port-field 1 bits 31 and 4), with runtime polarity bits in `0x200077fc` and `0x200077f0`; another port-field 1 mask bit 24 is state-controlled. A follow-up traces `FUN_00003458 → FUN_00003324 → FUN_00019066`, which configures candidate IOCON/GPIO output pins at port-field 0 bits 19 and 4 and port-field 1 bits 4, 15, 16, 24, 27, and 31; candidate task `FUN_00006d88` calls this setup before its output-drive sequence on the normal branch. A second crosswalk establishes the candidate software buffer layout: `FUN_00003798` calls `FUN_00002368(...,9,8)` and its 68-entry group/slot arrays flatten to `selector_group*9 + slot`; this matches the 68-byte map at `0x22d06`, while the 72-byte event table at `0x22cbe` is inverse for valid cells and marks four holes with sentinel `0x44` at flattened offsets 16, 34, 43, and 61. This is an eight-group-by-nine-slot candidate software layout, not verified physical rows/columns or key positions. It is mode-gated: task `FUN_00006d88` calls `FUN_00003900` at `0x6f16`, and that function calls `FUN_00003798` only when `0x200094b6` is nonzero and neither 1 nor 8; the live flag value and task execution are unknown. Within that gated path, `FUN_00015d2c` constructs an eight-byte record `[04,06,04,id,u16,u16]`, whose byte-2 routing selects q1 `0x20001590`; the candidate startup descriptor configures 64-byte items. `FUN_000042b0` can drain q1 to mode-gated `FUN_00007ed4` when q0 is empty. A candidate downstream transfer-scheduling path and matching Report ID 4/64-byte descriptor shape do not prove an actual host-visible report. The producer explicitly writes 8 bytes while the queue helper copies 64, leaving 56 tail-byte values unresolved. See `research/source-captures/keyboard-candidate-scan-event-record-q1-queue-bridge-2026-11-30.txt`. Candidate output pin indices are static; actual package-pad mapping, board routing, external circuitry, sensor pins and key mapping remain unverified. Conversion units/freshness, physical mapping/content at `0x04000000`, table consumer, and runtime execution also remain open. See `research/source-captures/keyboard-candidate-eight-by-nine-sample-layout-2026-11-30.txt`, `research/source-captures/keyboard-candidate-kscan-adc-force-stop-cleanup-2026-11-30.txt`, `research/source-captures/keyboard-candidate-kscan-adc-scanner-threshold-event-path-2026-11-30.txt`, `research/source-captures/keyboard-candidate-sample-buffer-to-classifier-discriminator-2026-11-30.txt`, `research/source-captures/keyboard-candidate-adc-dma-buffer-writer-2026-11-30.txt`, and `research/source-captures/keyboard-candidate-scan-index-gpio-control-2026-11-30.txt`.
- **Candidate phase-3 `kscan` initialization:** the row at `0x1e5f0` names `kscan` and its phase callback `0xe088` clears two adjacent scanner-state arrays rooted at `0x20005574` and `0x200059f4` (each 72 entries × 16 bytes). The row's `+0x14` helper record has its `+0x64` gate clear in the startup template; if unchanged when the helper runs, the generic follow-up skips its `+0x6c` callback, but the live value is unresolved. A bounded writer census found generic `+0x64` stores in `0x1c2ba` and `0x1dc80`, but no argument/pointer path connects them to this kscan object; computed aliases remain possible. No direct call to `0xe07c` was found, but indirect invocation is not excluded. See `research/source-captures/keyboard-candidate-kscan-helper-gate-writer-census-2026-11-30.txt`. This connects candidate phase initialization to the previously traced scanner/classifier buffers, but does not prove runtime execution, hardware identity, or physical key mapping. It does not clear active discriminator `0x20007814`. See `research/source-captures/keyboard-candidate-kscan-phase3-buffer-initialization-2026-11-30.txt`.

### DMA request-helper register cross-check (2026-12-11)

An offline bounded trace of candidate helper `0x1007c` (called from the ADC/DMA descriptor path at `0x1a50`) finds that DMA0 base `0x40082000` maps to controller index 0 and table halfword `0x2a20`. The helper computes a zero 32-bit value from shift count `0x20` and stores it at `0x400002c8`. Exact LPC5526 headers identify that address as `SYSCON.FCCLKSEL6`, not as the DMA0 ADC request-enable register. The candidate does have other INPUTMUX code: tail target `0x6154` writes selectors 16/13 to `SCT0_INMUX[1]/[2]`, consistent with exact-part `USB1_FRAME_TOGGLE`/`ADC_IRQ`; other paths configure PINTSEL and dynamic DMA input/output triggers. A bounded disassembly of candidate function `0xdae4` (cataloged as `dma_mcux_lpc_configure`, 952-byte manifest extent) shows two calls to generic helper `0x1ac06` with base `0x40006000`; indexes and encoded values are derived from runtime configuration/context. The source records and resulting effective offsets/payloads remain unresolved. The helper extracts only bits 0–19 from its encoded payload before a 32-bit store, so neither `0xdae4` call can set exact-part ADC0 FIFO0 request-enable bit 21 even if its destination were `INPUTMUX+0x748`. This excludes only those calls through this helper: a separate candidate writer or indirect path may exist, and the effective ADC0 FIFO0 DMA request route remains unresolved. A raw scan found one Thumb-tagged word `0x0000dae5` at file offset `0x223ec`; this does not prove the containing data object's role or runtime invocation. A separate setup path writes encoded value `0x000e1300` to `SCT0_INMUX[1]`, while the exact selector field is `0x1f`; intent and reserved-bit behavior remain unresolved. This is a bounded static register-semantic discrepancy/partial correspondence, not proof of runtime failure. The purpose of the FCCLKSEL6 write and candidate ADC command/channel selection also remain unresolved. Do not copy unexplained writes into Rust or use them to justify a hardware trial. See `research/source-captures/keyboard-candidate-lpadc-dma-exact-part-crosscheck-2026-12-11.md` and `docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md`. No device write, erase, or programming was done in this pass.

### Candidate PINTSEL path cross-check (2026-12-11)

A separate candidate path beginning at `0xd140` checks its unsigned input selector against 64 and constructs `r2 = selector + 0x0c000000` before calling generic writer `0x1ac06` with base `0x40006000`. The writer uses the high bits as byte offset and low 20 bits as payload; exact-part `INPUTMUX.PINTSEL[]` is at offset `0xc0`, has eight 4-byte entries, and an `INTPIN` mask of `0x7f`. Thus, when the runtime slot in `r1` is 0–7, the write is `PINTSEL[r1] = selector`, with accepted selector values 0–64 inclusive; this does not identify a physical board pin. The no-existing-map allocation branch scans slots 0–7, but the existing-map branch loads a runtime table byte; the table's complete writer/range invariant has not been audited, so do not generalize the destination range beyond that condition.

The generated source label for `0xd140` is `configure_sctimer_output_channel`, but this path's PINTSEL write and subsequent call to `0x10384` make that label semantically unverified. The adjacent helper call `0x1ac14` ignores its arguments and stores `0x800` to exact-part `SYSCON.AHBCLKCTRLCLR[0]` at `0x40000240`; this is not evidence of an ADC DMA request-enable write. These are candidate-static correlations only; function reachability, runtime table contents, physical pin assignment, and hardware behavior remain unverified. Characterization coverage is in `tests/test_pintsel_inputmux_round199.py`.

A raw little-endian 32-bit word scan found four occurrences of `0x20009c1a`, at `0xd108`, `0xd1bc`, `0xd1f4`, and `0xd220`; this is not a complete alias/writer census. The candidate raw call at `0xd100` passes that base, fill byte `0xff`, and length 64 to byte-fill helper `0x1ded6`, whose half-open destination range is `[0x20009c1a,0x20009c5a)`. Indexed reads at `0xd140`, `0xd1c8`, and `0xd1fc` all accept selector 64 and address `0x20009c5a` just beyond that fill; the `0xd1fc` path compares the mapped byte against `0xff` before using it. A separate reset-startup trace shows the candidate reset path calls a zero-fill routine over `[0x20001a00,0x20009c94)`, which includes the table and the selector-64 byte. Thus the byte is initialized to zero on this candidate startup path if it executes; the earlier fill's exclusive-end position is not evidence that it is untouched by initialization. Selector-64 intent, later writes, the fill-call boundary, complete writer/alias census, existing-map slot invariant, runtime execution, and physical pin mapping remain unresolved; this does not establish a candidate defect. See `research/source-captures/keyboard-candidate-pintsel-table-startup-zero-crosscheck-2026-12-11.md` and `tests/test_pintsel_inputmux_round199.py`.

## 2. Addressing-model assumption

The entire analysis assumes **zero-linked Cortex-M Thumb addressing** (file offset 0 = address 0).
This is "strong evidence... not conclusive evidence of physical flash mapping or startup remapping" —
based on the reset vector pointing into zero-mapped code when linked this way
(`research/firmware-command9-static-20261127/README.md` §"Address model"). No independent confirmation
of the true physical load address exists.

## 3. Unresolved callees and indirect calls (normal-mode / RPC path)

> **Disassembly/decompilation update (2026-11-27).** A follow-up pass manually
> seeded the scratch Ghidra project (the original generic full auto-analysis
> had not recognized `0x4370`-`0x4a9e` as a function at all, and left
> `0x1671a` as orphan instructions with no function boundary). This resolved
> the **disassembly/decompilation gap only** for the dispatcher region and for
> `0x1671a` — it does NOT establish semantic closure, reachability, or
> correctness of the behavior described. Concretely:
> - `0xd8a4` was **already** a Ghidra-recognized, successfully decompiled
>   function before this pass (`FUN_0000d8a4`, in `src/endpoint_dispatch.c`);
>   this pass changed nothing about it. Its `blx r6` indirect-callback target
>   remains exactly as unresolved as described below.
> - `0x13e74` and `0x18832` (next bullet below) were likewise **already**
>   Ghidra-recognized, successfully decompiled functions before this pass
>   (in `src/queue_scheduler.c` and `src/endpoint_dispatch.c` respectively).
>   Nothing about their callers/reachability changed.
> - `0x1671a` was genuinely new this pass: it is now a Ghidra `Function`
>   (`settings_backend_field_0x8_getter`, in
>   `src/module_00016000_00017fff.c`) that decompiles cleanly to a trivial
>   one-line getter (`return *(param_1 + 8);`). Its callers/registration
>   ("must be resolved separately") remain exactly as unresolved as before —
>   only the disassembly/decompilation half of this item is now closed.
> - **Resolved checksum core:** function `0x12fdc` updates a raw reflected CRC-32 state using a 16-entry nibble table for polynomial `0xedb88320`; it returns the raw accumulator in `r0` and performs no final XOR. The literal word at `0x13010` is `0x00022678` (a pointer), and the actual table begins at image offset/address `0x22678`. The registry-ID-2 reader initializes the state to zero, processes record bytes `0..0x553`, then compares the result against the 4-byte value at offset `0x554`. This corrects the earlier table-location attribution and resolves the candidate code's checksum algorithm, not the identity or meaning of any physical record.
> - This narrows the gap but does not establish that this routine checks the firmware image; the follow-up traces the `0x10df4` caller into storage-backed path traversal and tagged metadata scanning, while no update-image validation call site is identified. No physical settings record was read back and no unit-specific CRC was verified. See [CHECKSUM.md](CHECKSUM.md) and `research/source-captures/keyboard-candidate-update-crc-caller-trace-2026-11-29.txt`.
>
> See `src/usb_hid_dispatch.c`, `src/response_builder.c`, and
> `src/module_00016000_00017fff.c` module headers for the seeding mechanics,
> and `MANIFEST.csv`/`README.md` for the updated function count (912, up
> from 908).

- **`0xd8a4`'s indirect callback `blx r6` at `0xd8ea`** — reached after *every* `0xf0`/`0x10`
  dispatch. Its target depends on runtime RAM pointers (`[0x200049b8+0xc]`, `+8`); a *conditional*
  initializer chain resolves it to `0x1b378 → 0x1b336 → 0x1b240 → 0x1b15c → 0x1afc0`, which can
  perform an MMIO-like register write, but "reachability and whether its initialization persists
  unchanged through this particular request are not proved"
  (`research/firmware-command9-static-20261127/FOLLOWUP.md`).
- **`0x13e74`** (queue pop helper) and its full event producer / scheduler closure
  (`research/cpro-event-producer-offline-20261127/README.md`).
- **The waiter/service for candidate task-like destination object `0x200048c0` remains unidentified.** Raw Thumb at `0xb0f4` passes it as `0x14264`'s explicit destination and `context+0x18` as the submitted node; on the accepted immediate path, `0x14134` links the node into destination `+0xd8/+0xdc` and notifies the destination's `+0xe0` waiter list. This is candidate-static API behavior, not proof that any task executes or drains it. See `research/source-captures/keyboard-candidate-14264-target-object-2026-11-29.txt`. The candidate task table contains a row with object base `0x200047e8` and entry `0x98dc`; numerically, `0x200048c0 == 0x200047e8+0xd8`, but this does not establish object identity or service. A raw-Thumb recheck of row-1 entry `0x98dc` and its bounded helper path found the visible parser and helper operations use separate rings `0x20000c30` and `0x20000c10`; the cited ranges contain no q0 literal or `+0xd8/+0xdc` list walk. This narrows that candidate row but does not exclude computed/indirect service elsewhere; see `research/source-captures/keyboard-candidate-row1-task-entry-followup-2026-11-29.txt`. A forced Thumb disassembly of row-0 entry `0xe2a0` found four calls to wrapper `0x141e8`, which submits to the separate target object `0x20005208` used by the known `0x18f8` worker; this is a candidate producer path for that worker, not a consumer binding for `0x200048c0`. No direct reference to `0x200048c0` was found in the forced row-0 body, but computed/indirect paths remain possible. An immediate-offset Thumb sweep across all 912 manifest function ranges found no additional direct `+0xd8/+0xdc` list-walk/dispatch path beyond the known insertion/initialization and generic unlink routines. The only other register-base matches were `0x1b40` (fields passed to formatting/output helpers) and `0xcb44` (a nested pointer at `+0xdc`, then a read at `+0x28`); computed/indirect accesses remain possible. See `research/source-captures/keyboard-candidate-task-list-offset-sweep-2026-11-29.txt`. Task-table invocation, alternate setup paths, and the consumer of `0x200048c0` remain unresolved. See `research/source-captures/keyboard-candidate-task-bindings-queue-service-2026-11-28.txt` and `research/source-captures/keyboard-candidate-row0-task-entry-worker-queue-2026-11-29.txt`.

- **Waiter-list and separate task follow-up (candidate-static):** within the 912 recorded function ranges, the direct `+0xe0` list-head path remains initialization at `0x141f4` and waiter wakeup via `0x14134 → 0x1d456 → 0x1d7ea`; this does not identify a consumer of the separate `+0xd8/+0xdc` item list. Task entry `0x42b0` (setup object `0x200039c0`, conditional on setup execution) does consume the distinct rings `0x20001560` and `0x20001590`; the key-event queue has a candidate-static conditional path through `0x7ed4 → 0x187ec → 0x17c4c → 0xd77c` to a conditionally resolved vtable callback: initializer `0xd444` installs table `0x22340` at `[0x200049b8+0x0c]` when its state byte is zero, and slot `+8` targets `0x1b336`. That method stores the supplied buffer pointer/length in the selected transfer record and can reach `0x1afc0` through the candidate transfer-scheduling path. The candidate descriptor declares vendor Report ID 4 as Input with 63 data bytes; the event's first byte `4` and forwarded length `0x40` match that shape, but no vtable-to-descriptor or live-report mapping is proven. This does not service or identify the separate `0x200048c0` waiter/list object. Under the candidate startup-copy path, queue `0x20001560` begins with item size 64 and capacity 4; the adjacent `0x20001590` begins with item size 64 and capacity 64. The category-3 producer at `0x15c90` writes message bytes 0–9 of a `0x44`-byte stack allocation, while an accepted queue insertion copies the configured 64 bytes. Thus bytes 10–63 are copied but their contents/origins are unknown; later queue mutation is not ruled out. The 64-byte copy stays within the producer's 68-byte local allocation, so this is not an out-of-bounds read; bytes 10–63 are not written on the category-3 branch. `FUN_00006d88` calls `0xeb14` at `0x6e8c` before the vector writer `0x15c32`; any `[0x2000e7c0,0x2000e7c4)` store from that first initialization therefore precedes and may be overwritten by the vector write. The later `0xeb14` call at `0x6ec6` could repeat the heavy path only if state byte `0x20007810` is cleared between calls. A candidate `force_stop` action record points through `0x15b9a` to clear helper `0xebac`, but the table consumer and invocation are unknown; this is a possible state-reset route, not proof of a late stack overwrite. The full last-writer map and runtime values remain unknown; see `research/source-captures/keyboard-candidate-event-producer-stack-layout-2026-11-29.txt` and `research/source-captures/keyboard-candidate-kscan-adc-action-table-2026-11-30.txt`. This remains candidate-static potential stack-tail propagation only; it does not establish execution, host-visible transfer, or an observed leak. A whole-image direct `BL` scan found one callsite to producer `0xe9dc` at `0x6eea` in `FUN_00006d88`; the call is gated by `FUN_0000eb88`, a modulo-10 counter, and `FUN_00004344`. The entry path is statically connected through `0x13a08` and setup object `0x20005110`, configured with stack `[0x2000e058,0x2000e858)` and PSP `0x2000e848`. The traced initializer clears only the top eight bytes and writes selected frame words. Reset code sets `CONTROL.SPSEL`; `0xc128` later loads the task PSP and clears CONTROL bit 2, not SPSEL bit 1. The candidate BSS clear `[0x20001a00,0x20009c94)` ends below this stack, so does not initialize it. Under the traced call path, including the trampoline's saved-register push, `FUN_00015c90`'s local is `[0x2000e7a0,0x2000e7e4)` and the unwritten copied tail is `[0x2000e7aa,0x2000e7e0)` (54 bytes). The traced path is consistent with PSP-backed entry absent an intervening CONTROL change; other writes, scheduling/execution, and computed/indirect call paths remain unverified. See `research/source-captures/keyboard-candidate-key-event-task-stack-binding-2026-11-29.txt`, `research/source-captures/keyboard-candidate-startup-zeroing-vs-event-stack-2026-11-29.txt`, and `research/source-captures/keyboard-candidate-event-producer-stack-layout-2026-11-29.txt`. The known insert/pop helpers do not write the size/capacity fields, but computed aliases are not excluded. See `research/source-captures/keyboard-candidate-task-service-followup-2026-11-29.txt`, `research/source-captures/keyboard-candidate-key-event-queue-consumer-2026-11-29.txt`, `research/source-captures/keyboard-candidate-key-event-queue-initial-config-2026-11-29.txt`, and `research/source-captures/keyboard-candidate-key-event-stack-tail-and-queue-writer-scan-2026-11-29.txt`.

- **Candidate q0 callback chain; consumer still unresolved (candidate-static):** if `0xb168` runs, `0x0aed8` stores argument `0xb269` at record `+0x14`, context at `+0x18`, and conditionally submits node `record+0x34` to `0x200048c0`. Setup `0xb040` initializes four matching nodes with handler pointer `0xad79` (Thumb `0xad78`). If that handler receives such a node and the record status has left sentinel `-0x10`, it directly `BLX`es a nonzero record callback in thread mode; in exception context it instead attempts to resubmit the node. The direct call passes record byte, `record+0x10`, and `record+0x18`; thus the candidate contains a conditional static edge to `0xb268` from stored `0xb269`. The `0xb268` body has further conditional queue submissions. This does not prove setup/producer/handler execution, that queue `0x200048c0` is serviced or accepts the node, installed-image identity, or physical behavior; the service remains unidentified. See `research/source-captures/keyboard-candidate-q0-callback-chain-2026-11-29.txt` and the earlier producer-only capture `research/source-captures/keyboard-candidate-q0-producer-callback-followup-2026-11-29.txt`.

- **Startup-registration follow-up (candidate-static):** under the zero-linked Cortex-M model, the reset path `0xbe8c → 0xc040 → 0x13ad0` calls `FUN_000139a4(1)`, whose phase-1 table record `[0x1e030]` resolves to `FUN_0000b2ac(0x1e260)`. The initializer uses context `0x20000070`, links its embedded node under `0x2000755c`, and associates callback `0xb168` with the item at context `+0x18`. Descriptor table `0x22254` contains Thumb pointer `0xb0cd` at slot `+0x14`, but no reader/call provenance for that slot is established. This closes one candidate startup-registration edge only; it does not prove the slot invokes `0xb0cc`, bind its argument to this descriptor, or identify a service/consumer for `0x200048c0`. Physical installed-image identity and runtime execution remain unverified. See `research/source-captures/keyboard-candidate-phase1-registration-b2ac-2026-11-29.txt`.
- **Registry callback initializer/dispatcher follow-up (candidate-static):** startup copies image `[0x253e8,0x25430)` to SRAM `[0x200017ac,0x200017f4)` as two `0x24`-byte records. Both record `+0x14` callback words initialize to zero; the second record has `0x0000ce5d` at `+0x18`. `FUN_0000a284` and `FUN_0000a2e4` walk the same registry but dispatch different fields (`+0x18` versus `+0x14`). `FUN_0000a978` installs Thumb pointers to them at global object `0x20007370+0x18` and `+0x30`; its direct caller is `0xa9a4` at `0xa9b4`. The consumer of initializer pointer `0xa9a5` at image `0x1e1a0` is now traced candidate-statically: `FUN_000139a4(param=3)` processes `[0x1e040,0x1e1b0)`, including record `(0xa9a5,0)` at `0x1e1a0`, via its indirect `BLX` arm. Startup registers task entry `0x13a08`, which calls parameters 3 and 4; task execution, preceding callback completion, the `a9a4` state/return conditions, and physical installed-image identity remain unverified. A conditional candidate-static consumer of installed method `0xa2e4` is now traced: `0xa394` selects object `0x20007370+0x30` when first-byte selector bits `[6:5]` equal 2, then indirect-calls the nonzero pointer. Candidate code at `0xa886` calls `0xa394` at `0xa8ea` and `0xa93c`; that code range is omitted from `MANIFEST.csv`, explaining why the prior manifest-bounded scan missed it. The installer `0xa9a4`/`0xa978`, selector value, callback persistence, and runtime execution remain unverified. A conditional consumer of method `0xa284` at `0x20007370+0x18` is now traced: initializer `0xa978` installs Thumb entry `0xa285`, and callback entry `0xa540` loads that field and `BLX`es it when nonzero. `0xa540` is selected from `0xa394`'s `+0x28` slot when selector bits `[6:5]` are zero; the selector value, initializer execution, pointer persistence, and runtime reachability remain unverified. The `0xa540` and `0xa886` code ranges are missing from `MANIFEST.csv`, so the prior manifest-bounded scan did not cover these edges. The route-zero call at `0xa8a0` forwards its local buffer through `0x18832` to `0xd7e0`, which copies from internal endpoint row 0 on an accepted nonempty path; no count pointer is passed, so selector freshness/value and host-visible endpoint/report mapping remain unknown. See `research/source-captures/keyboard-candidate-a284-method-consumer-2026-11-29.txt`, `research/source-captures/keyboard-candidate-a284-selector-buffer-origin-2026-11-29.txt`, and `research/source-captures/keyboard-candidate-a2e4-indirect-consumer-2026-11-29.txt`. A raw direct `BL`/`B.W` scan across 912 manifest function ranges found no direct edge to `0xa2e4`, `0xa284`, `0xa9a4`, or `0xb0cc` (bounded negative only); that does not cover the newly traced indirect phase-table call. Descriptor `0x1e260+4` points at this registry; its separate `+8` table pointer is `0x22254`, whose slot `+0x14` (`0x22268`) is `0xb0cd`. The same numeric offset does not connect these separate RAM and image fields: `FUN_0000a2e4` reads hardcoded registry bounds and does not consume descriptor/table `0x22254`. No code transferring `0xb0cd` into registry `+0x14`, no live dispatch to `0xb0cc`, or no service for `0x200048c0` is established. Later writers and runtime/device behavior remain unresolved. See `research/source-captures/keyboard-candidate-registry-dispatch-context-2026-11-29.txt`, `research/source-captures/keyboard-candidate-registry-callback-initializer-2026-11-29.txt`, and `research/source-captures/keyboard-candidate-init-phase3-a9a4-dispatch-2026-11-29.txt`.
- **Candidate core-vector and scheduler map (candidate-static):** the split image-header vector words map NMI to an indirect callback through RAM `0x20000cac`, the core fault/debug entries to a shared MSP/PSP capture path, SVCall to privileged scheduler machinery, PendSV to a context save/restore path, and SysTick to counter/timeout processing. This identifies scheduler scaffolding but not the consumer of `0x200048c0`, its runtime execution, or the exact physical MCU. The `0xed04` SysTick target overlaps a broad Ghidra manifest range, so the target is pinned by raw vector word and disassembly rather than inferred function boundaries. See `research/source-captures/keyboard-candidate-core-vector-map-2026-11-29.txt` and `research/source-captures/arm-cmsis-core-vector-order-2026-11-29.txt`.
- **`0x141e8`**, called from the producer-side `0x4ad0` path on a zero return from `0xd7e0`; effects not closed (`research/cpro-endpoint-storage-followup-20261127/README.md`).
- **`0x18832`**, an alternate caller of the receive helper `0xd7e0` that can reach `0xd8a4`; "not an
  independently established host read path... Its callers and registration remain unknown." No direct
  call to it was found in the original listing and no exact pointer word was found by a whole-file
  scan, "[but] neither search rules out indirect, computed, dynamically populated, or unlisted
  callers" (`research/cpro-endpoint-storage-followup-20261127/README.md`).
- **The block-I/O driver's last hop** — the selector at `0x1080c` is now resolved from exact candidate
  instructions: it reads `[0x130010f6]` and returns true only for value `3`. On that branch, erase/program
  wrappers load the interface pointer at `0x13001100` and call offsets `+0x08`/`+0x0c`; these slots
  match the NXP AN12949 Figure 2 `flash_erase`/`flash_program` layout. Otherwise, they call the direct
  out-of-image pointers `0x1300413b`/`0x1300419d`. The ROM data and fallback code remain outside the
  candidate, so the actual selector value, target implementation, MCU/ROM identity, runtime base
  `0x20007798+0x54`, address translation, and medium remain unknown. This closes the candidate-static
  branch/slot mapping only; it does not prove a physical flash operation or safety. See
  `research/source-captures/candidate-rom-flash-api-version-dispatch-2026-11-28.txt` and
  `research/source-captures/nxp-an12949-lpc5500-rom-api-layout-2026-11-28.txt`.
- **`0x1671a`** (settings backend `+8` callback, "must be resolved separately") and the full
  open/close/lookup/mount-table call graph in `research/firmware-command10-static-20261127/BACKEND-FOLLOWUP.md`.
- **The candidate's checksum use outside registry ID 2 remains only partially characterized** — `0x10df4` is now traced to storage-backed path traversal/tagged-metadata scanning, but no firmware-update-image validator call site has been identified. This still does not prove there is no separate validator or say what the host updater/ROM bootloader checks. No unit-specific record has been read back; the record payload's meaning remains unknown. See [CHECKSUM.md](CHECKSUM.md) and `research/source-captures/keyboard-candidate-update-crc-caller-trace-2026-11-29.txt`.

## 4. Dispatcher coverage gaps (0xf0, 38 cases)

> **Disassembly/decompilation update (2026-11-27).** The dispatcher at
> `0x4370` and its receive/validate wrapper at `0x4a6c` are now real,
> Ghidra-decompiled functions (`dispatch_command9` and
> `usb_normal_mode_receive_validate` in `src/usb_hid_dispatch.c`) instead of
> only being described in prose in the report below. This is useful for
> cross-checking the report's claims against actual pseudocode, but it is
> **not** a semantic/callee-closure upgrade: the 38 case bodies still mostly
> end in opaque calls (`FUN_xxxxxxxx`/`func_0xxxxxxxxx` with no further
> tracing performed this pass), and the dispatcher's own decompile keeps
> Ghidra's "type propagation algorithm not settling" warning (section 11).
> One genuinely new, narrow finding from the raw decompile: case 6's full
> body (the `isCurrentModePrivileged`/`setBasePriority`/`disableIRQinterrupts`
> sequence followed by a hang-and-poll loop calling `FUN_0000576c`) now
> decompiles cleanly end-to-end in one function, confirming the report's
> "IRQ/register changes; loop" characterization directly from instructions
> rather than from the separate prior manual trace. The shared
> response-envelope builder reached by every non-`return` case (`LAB_000043d2`)
> is also now separately decompiled (`FUN_00015c5c` in
> `src/response_builder.c`): it is a small fixed-header HID report builder
> (report ID 4, marker `0xf1`, length+2, echoed command byte, optional
> payload copy), not previously established as its own function. Nothing
> below this note changes as a result; re-read it as still accurate.

Of the 38 jump-table cases in `docs/PROTOCOL.md` §3, cases **0, 1, 2, 7, 9, 10, 11, 12, and 18** have
been traced beyond the first direct call (cases 1, 2, and 11 added 2026-12-02 — see
`docs/HARDWARE-SOFTWARE-MAP.md` §3's command table for the evidence); the remaining ~29 cases are
characterized only as "opaque calls"
or "opaque response" in `research/cpro-dispatch-map-20261127/README.md`. That report's explicit
conclusion: **"Export status: unresolved. The table targets are verified, not all semantic/callee
closures. Do not conclude that no firmware export/read mechanism exists."** Case 5's direct
system-control write and case 6's interrupt/register-manipulation loop are flagged as making further
speculative probing actively dangerous, not merely unexplored.

## 5. RPC-layer gaps (0x10)

- The captured client defines `core.lock` (field 3), but the **17-entry registry has no matching
  group-3/method-3 row** — "a table fact, not proof the server lacks every alternative implementation"
  (`research/cpro-rpc-consumer-20261127/README.md`).
- **Registry initialization order and runtime mutation are not proven.** "Before this initializer the
  copied bounds are zero; we have not established actual initializer invocation/order or excluded
  later mutation" (`research/cpro-rpc-consumer-20261127/README.md`).
- The `0xab/0xac/0xad` escape-framing state machine (`0x1743c`) and the decode chain
  (`0x1a6bc→0x1a4ac→0x1a19c→0x1a0c6→0x1a0a8`) are "static paths with conditions and possible
  failures, not proof the worker runs or every decode invokes it."
- `0x9084`, examined separately as a possible generic export inside the keymap RPC response path,
  "reads four bytes at runtime `0x20009bff`... [and other code] builds/encodes structured keymap
  fields, with unresolved lower calls. They do not provide a new independent endpoint or a storage
  dump" (`research/cpro-endpoint-storage-followup-20261127/README.md`).

## 6. Event-producer gaps

- **Producer caller reachability is unproven.** `0x1b37c` has direct callers `0x1b522` and `0x1b590`
  in the existing listing, but "caller reachability and external event provenance are not established"
  (`research/cpro-event-producer-offline-20261127/README.md`).
- **The driver-operation table at `0x22340` (and its `+0xc`/`+0x10`/`+0x14` entries) is itself
  conditional** on an initializer (`0xd444..0xd45e`) that may or may not run and persist unchanged;
  "the producer is therefore also a conditional driver operation-table entry... not proof that the
  relevant runtime indirect dispatch occurs."
- **The per-record callback `[record+0x10]`, populated somewhere in the general event path
  (`0xd394..0xd426`), has an unresolved installer and value.** "Do not conflate the `0x22340`
  driver-operation table with the separate per-record callback." A candidate table word at image
  `0x208a4` (`0x4ad1`, Thumb target `0x4ad0`) exists, but "how or whether this table is selected and
  invoked remains unknown."
- **Candidate endpoint-event producer → internal row table (candidate-static):** `0xd444` assigns RAM table pointer `0x20007674` to `[0x200049b8+0xb4]`; `0x1b956` conditionally queues a record containing a driver-buffer pointer, count/value, and encoded row selector through wrapper `0xd984` to queue `0x20001620`. A small candidate adapter at `0xd226` loads global base `0x200049b8` and tail-branches to `0x1b956`; the function then reads its context/transfer-record base from `[0x200049c0]`. The adapter has no function entry in `MANIFEST.csv`, and its incoming path and the writer/initializer for `[0x200049c0]` remain unresolved. The wrapper ignores the queue-insert result. Dispatcher `0xd298` maps `selector s` to `(((s >> 7) & 1) + 2*(s & 0xff)) & 0xff` and conditionally stores the record in the corresponding 12-row table. The producer's `k=0..11` selector `(k >> 1) | ((k & 1) << 7)` round-trips to row `k`; thus selector values `0..5` used by callback `0x4ad0` target even rows, the direction-bit-zero half of these internal pairs. This narrows the candidate source for the prior route-zero selector trace to internal row 0, but does not establish a USB descriptor mapping, actual direction, HID report IDs, queue success, task execution, or live keyboard data. See `research/source-captures/keyboard-candidate-endpoint-event-row-production-2026-11-29.txt` and `research/source-captures/keyboard-candidate-a284-selector-buffer-origin-2026-11-29.txt`.
- **Descriptor-level output report 5 / input report 6 remain unmapped.** The candidate binary contains a 152-byte report-descriptor sequence at `[0x23701,0x23799)` that declares vendor usage page `0xff00` / usage `1`, output IDs 3/5 and input IDs 4/6, each with 63 data bytes. `FUN_00007e7c` passes its pointer/length to `FUN_0000d044` under the candidate registry name `HID_0`. An offline static trace narrows this event-1 success path: callback `0x4ad0` derives a runtime selector and copies up to 64 bytes into `0x200094b7`, records length at `0x20005ea4`, then submits item `0x20000a2c` through `FUN_000141e8` to queue object `0x20005208`. Queue insertion in `FUN_00014134` is conditional on item and task state; only its accepted path links the item. The candidate task-frame builder and PSP context-restore path statically trace task base `0x20005208` into the saved first argument; if the setup path is invoked and this task is selected, trampoline `0x9ef0` moves it into `r0` before calling worker entry `0x18f8`. Setup invocation is still unestablished: no direct immediate `BL`/`BLX` target to `0x14ef0` was found, and the candidate word `0x14ef1` at `0x1e150` has no identified consumer. A separate fresh Ghidra 12.1.4 raw-binary analysis (595 automatically discovered functions, without the earlier manual seeds) recorded zero xrefs into `[0x1e100,0x1e180)` and zero incoming refs to `0x14ef0` or `0x1e150`; the only incoming ref to `0x14ef1` is the data pointer at `0x1e150`. This is a bounded negative xref result, not proof of unreachability: computed/indirect consumers and code missed by the fresh analysis remain possible. A manifest-seeded follow-up on an isolated project copy attempted all 912 `MANIFEST.csv` entries: 911 resolved as exact functions, `0x0be8c` remained unmapped, and Ghidra reported 924 functions after seeding. It still found zero references into the table, zero incoming refs to `0x14ef0` or `0x1e150`, and only the table's own data ref to `0x14ef1`; a whole-image byte scan also found no direct hit in the pointer, Thumb LDR-literal, ADR, or PC-relative ADDW/SUBW forms documented in the capture. The 16-row region remains semantically unidentified; do not infer an initializer/callback table or task setup invocation from its pair-like values. See `research/source-captures/keyboard-task-setup-pointer-xref-audit-2026-11-28.txt`, `research/source-captures/keyboard-task-setup-pointer-table-seeded-xref-2026-11-28.txt`, and scripts `research/scripts/TraceCandidateDataXrefs.java`, `research/scripts/SeedManifestTraceSetupTable.java`, and `research/scripts/scan_candidate_task_setup_table_refs.py`. This does not prove task selection, worker execution, or installed-image identity. The worker uses matching `+0xd8/+0xdc` queue fields and calls `[item+4]` when nonempty. Startup-copy bytes initialize that field to `0x4a6d` (Thumb entry `0x4a6c`), where the handler requires a 64-byte buffer beginning with `0x03`, byte 1 in `2..62`, then routes marker `0x10` to the RPC consumer or `0xf0` to dispatcher `0x4370`. This is a conditional candidate static path, not proof that the task initializer ran, the item was accepted, the buffer remained unchanged until dispatch, or the code ran on the device. The selector is not a HID report ID in the shown helper: `FUN_0000d7e0` maps selector bytes `0..5` to endpoint-table rows `0,2,4,6,8,10` and copies from the chosen row's source pointer/length. The exact selector meaning, live row, copied byte layout, endpoint-to-descriptor association, and mapping to report IDs 3–6 remain unresolved; `0x03` is only a buffer-prefix requirement. See `research/source-captures/keyboard-candidate-hid-selector-to-endpoint-record-2026-11-28.txt`. Static configuration/HID length fields remain zero, so the final host-visible descriptor contract is still unresolved. Reports 5/6 remain unmapped by HID report ID and have no safe probe established. Separate candidate RPC-parser caveat: for marker `0x10`, the handler accepts `length byte == 2` under its unsigned range check but computes 32-bit count `length byte-3` (`0xffffffff`) and passes source `B+3` to a ring writer. The candidate startup copy initializes the ring object's `+0x1c` space bound to 30 bytes, and the ring helper uses that bound; with it unchanged, the parser may append up to 30 bytes from `B+3`, which fits within the 61 bytes remaining in a 64-byte report. This does not establish a source over-read under the initialized configuration. The captured client layout would provide `length byte=M+3` (minimum 3) only if the endpoint callback copies the full report ID and data as assumed; selector/layout mapping, runtime bound modification, downstream effect, and physical reachability remain unknown. This is a candidate-static length anomaly, not demonstrated physical behavior; no malformed-report probe is recommended. Evidence: `research/source-captures/keyboard-candidate-rpc-ring-length-underflow-2026-11-28.txt`, `research/source-captures/keyboard-candidate-normal-mode-hid-descriptor-2026-11-28.txt`, `research/source-captures/keyboard-candidate-hid0-registration-to-receive-callback-2026-11-28.txt`, `research/source-captures/keyboard-candidate-hid0-worker-dispatch-report3-2026-11-28.txt`, and `research/source-captures/keyboard-report5-6-static-route-boundary-2026-11-28.txt`

- **Candidate conditional callback registration and internal rows:** initializer `0xd444` assigns table base `0x20007674` to root `0x200049b8+0xb4` and conditionally installs operation table `0x22340` at `+0x0c`; the setup path continues into `0xa9cc` only when its guards and earlier calls succeed. It iterates two startup-copy records in `[0x253e8,0x25430)`, whose lists contain five `(callback, selector)` pairs. `0xd918` computes the internal row from each selector and stores the callback at row `+0x10`; selector `0` maps to row 0, `0x80` to row 1. If the complete candidate path succeeds, the final pointers are `0xce05` (`FUN_0000ce04`) and `0xce31` (`FUN_0000ce30`) for rows 0 and 1. These are internal callback-slot values, not proven USB endpoints or report mappings. Initializer reachability, runtime RAM contents/mutation, callback execution, and host-visible transfer remain unknown. See `research/source-captures/keyboard-candidate-transfer-callback-registration-2026-11-30.txt`.

- **`HID_0` receive-selector mutation remains unresolved (candidate-static):** phase table `[0x226bc,0x226d4)` places registry row `0x1e578` in phase 3 with callback `0x18788` and descriptor registration callback `0x7e7c` in phase 4. `0x18788` returns zero; the phase manager marks a status bit in separate lifecycle object `0x20001460` and calls `0x17b88(row)`. Event-1 callback `0x4ad0` reads the distinct row `+4` context `0x200017d0`, follows it to selector pair-list `0x20000cd4`, and reads byte `+0x0c` (template value 0, mapped to internal row 0; `(0xce31,0x80)` maps to row 1). LLVM 21.0.0 `thumbv8m.main` decoding shows `0x17ae8` acquire-loads a word and returns the bit selected by `r1`; `0x17b88` gates on bit 8 of `[row+0x14+0x64]`. Block `0xa15c` rejects bit 6, skips when bit 5 is already set, and after a nonnegative indirect callback result atomically sets bit 5 in that separate record. Its inspected direct instructions do not access row `+4` or selector byte `0x20000ce0`. The `HID_0` row's `+0x14` word is zero while its `+0x10` pointer is `0x200075ec`; `0x17b88` therefore returns before the bit-8 test for this phase-3 row. The general indirect callback at a non-null `row+0x14` record is not linked to the `HID_0` row or its `+0x10` object. A bounded sweep found no embedded literal for `0x20007658`; the only two attributable code stores using offset `+0x6c` belong to unrelated numeric-limit/I/O-context fields, while three other full-section decodes are unclassified and not accepted as code. This is not exhaustive writer coverage. `0x1d584`'s explicit stores are to record `+0x34` and `+0x3c` after `0x1ded6(base,0,0x30)`; `0x1ded6` is a byte-fill loop, so this call clears its generic helper record `+0x30..+0x5f`, not that record's `+0x6c` field. Startup `0x13a3c` uses the same fill helper to zero `[0x20001a00,0x20009c94)`, which includes the `HID_0` row-`+0x10` descriptor object `0x200075ec` and its `+0x64/+0x6c` words at `0x20007650/0x20007658`; these fields begin zero on the candidate reset path, but their meanings are unknown. Phase 4 `0xd044` populates the object's descriptor fields at `+0..+8` and `+0x18/+0x1c`, not these offsets. `0x13ad0` runs phases 0–2 before creating task entry `0x13a08`, which runs phases 3–4. The phase-2 callback `0xeccc` sets CPACR and timer state plus two fixed RAM words, but does not directly access the target object; phase-1 callback bodies remain untraced. For the `HID_0` phase-3 call, `0x17b88` reads null from row `+0x14` and returns before inspecting any record. The reset-zeroed object at row `+0x10` is populated by phase-4 descriptor registration and is not the generic helper record. The direct stores do not target the selector, but other helper/callback effects and computed writers do not rule selector mutation out. Decoder triple is not physical MCU identification; no USB endpoint/report mapping or physical execution is established. See `research/source-captures/keyboard-candidate-hid0-state-phase-gate-2026-11-30.txt`.

## 7. Storage/filesystem durability gaps

- No write path (settings-registry ID-2 record, `/storage/settings.dat`, or the per-profile
  `profiles/%d/actuation` store) has a demonstrated successful hardware program/erase, atomicity
  guarantee, or power-loss-safe behavior — all are "static call paths, not proof of execution"
  (`research/cpro-registry2-20261127/README.md`, `research/firmware-storage-static-20261127/README.md`).
- **Resolved (2026-12-02), now that `lfs_mount`/`lfs_format` are confirmed names (33 new littlefs
  matches this session — `docs/AUTOMATED-SIGNATURE-MATCH.md`):** `lfs_mount` itself (`0x128e8`)
  does **not** call `lfs_format` anywhere in its 320-byte body — verified directly, not inferred;
  it matches upstream littlefs's real mount logic exactly (superblock tag check, config-field
  validation, no auto-format). The earlier "potentially destructive format-like fallback" is a
  *caller* one level up, `lfs_storage_mount_or_format` (`0x0ccc90`, newly named and decompiled):
  it builds the littlefs config struct (default `block_size=512`, `block_count` from a settings
  field, etc.), calls `lfs_mount`, and **only on failure, gated by two explicit flag bits read from
  a caller-supplied byte** (one must permit fallback at all; the other must not force an immediate
  error exit), calls `lfs_format` followed by a retry `lfs_mount`. This is the standard, intentional
  littlefs "mount-or-format" bootstrap pattern (used by Zephyr/ZMK storage init and many other
  littlefs integrations) — explicitly flag-gated, not a bare/surprising destructive fallback. This
  does not establish which caller sets those flag bits or under what real-world conditions (e.g.
  always on first boot, or only after N failed mounts), nor that this path has ever executed on
  real hardware.
- Whether the ID-2 registry mechanism and the `profiles/%d/actuation` file-backed mechanism are the
  same underlying store, two independent stores, or in any way kept consistent with each other has not
  been established.
- Dispatcher case-7's conditional base (`0x040044a0`) and case-12's registry-derived base
  (`[0x20005e88]`) are both "fit within" ranges established by the same `0x39b8` registry-copy
  routine, but "no consistency, freshness, or successful execution is established" between them
  (`research/cpro-pointer-provenance-20261127/README.md`).

## 8. Update/bootloader protocol gaps

- Exact MCU part number and carrier revision are now physically confirmed: `LPC5526JBD100` on the package and `179311-PCB-REV-05` on the carrier silkscreen. Silicon revision and complete electrical mapping remain unknown. The bootloader's ROM-vs-flash residency is not established.
- **The captured updater's target selection is not unit-bound.** Its imported helper requests only VID/PID `0x361d:0x0201` or `0x1fc9:0x0021`, takes the first returned HID object, opens it, and passes it to the erase/write flow without a usage/collection or physical-unit check. NXP documents `0x1fc9:0x0021` for MCU-Link in ISP mode; a separate NXP Community user reports an ISP-mode MCU-Link enumerating as HID with that pair. This is a user observation, not an official descriptor for the exact variant, but it makes WebHID matching plausible. Another user reports that `flash-erase-all` to this ID erased MCU-Link CMSIS-DAP firmware on an LPCXpresso55S36/J1 setup. That different setup does not prove this keyboard route's effect; the route uses region-erase tag `0x02`, not erase-all tag `0x01`. The shared PID is a credible wrong-target risk and must not be treated as keyboard identity. See `research/source-captures/keyboard-bootloader-device-filter-2026-11-28.txt`.
- **Captured keyboard-route protocol compatibility remains unresolved.** The exact `nodes/36.CKG0EQKT.js.reference` route maps region erase to tag `0x02` (not erase-all), but `sendCommand` writes parameter-byte length into the count field and allocates `4 + 4*count`; its WebHID body also has an extra reserved zero before the two-byte length. For 8-/12-byte parameter arrays this yields counts 8/12, 36-/52-byte command packets, and 39-/55-byte WebHID data arguments. Against NXP's generic reference, these exceed the 32-byte command packet and 34-byte post-ID report body (35 bytes including ID); this is a conditional comparison, not proof of target rejection, acceptance, erase, or write. The physical bootloader, report descriptor, and wire behavior remain unknown. See `research/source-captures/keyboard-xpanel-hid-vs-nxp-reference-2026-11-28.txt` and `docs/UPDATE-PROTOCOL.md` §2.
- Flash security/readout protection is known to report NXP's unsecure magic `0x5AA55AA5`; debug/boot protection and write-class command effects remain unknown. A protected target is explicitly "a stop, not an invitation to unsecure or erase."
- No post-update MCU version/readback verification was observed in the traced client update sequence.
- An independent third-party claim that MCU flash can be dumped in recovery mode exists but "gives no
  concrete dump command, address coverage, output or independent verification"
  (`evidence/firmware-recovery-boundary.md`).

## 9. Historical live-observation caveat (2026-11-27 one-shot GET)

A single, separately user-authorized one-shot GET was sent during the earlier 2026-11-27 research
(`research/cpro-live-get-20261127.md`): output report 3, payload `04 f0 09 00 28` + padding; one
candidate input report 4 beginning `[43,241,9,0,20,...]` appeared in the response window, marked
**`unverified: true`** — "nothing binds it causally to that send... it could have been stale or
unsolicited... Do not turn this candidate into a trusted baseline"
(`research/cpro-settings-validation-independent-20261127.md`). That one-shot response remains
unverified and is not a trusted baseline. Subsequent, separately documented bootloader-entry,
property-query, flash-read, and reset interactions do not retroactively validate this normal-mode GET
or establish the behavior of other normal-mode dispatcher commands.

## 10. Physical settings validation status

`research/cpro-physical-settings-validation-gates.md` records the standing decision: **"BLOCKED for
physical GET and SET."** None of gates A (identity/prohibition boundary), B (side-effect/recovery
assurance), C (observational evidence), D (correlation/freshness), or E (controlled settings check)
have been closed. No GET or SET command from `docs/PROTOCOL.md` is authorized for use against a real
device by this research.

## 11. General analysis caveats that apply to every document in `docs/`

- Ghidra's decompiler issued a warning that **type propagation did not settle** in the main `0x4370`
  dispatcher; conclusions rely on raw instructions/jump-table bytes, "not only its pseudocode"
  (`research/firmware-command9-static-20261127/README.md`). This remains true for the dispatcher as
  manually seeded and decompiled into `src/usb_hid_dispatch.c` on 2026-11-27 (same warning string
  reproduced in that file's header) — seeding it into a real `Function` did not make this warning go
  away, and it should not be read as a stronger guarantee than the original research gave it.
- The coverage ledger found that of 153,296 total image bytes, only ~72,560 are both inside a listed
  function body and have a listed instruction; **74,059 bytes (48%) are unclassified** by the original
  listing, and "there is no reliable numerator or denominator here for percentage of actual firmware
  code understood or executed" (`research/cpro-mcu-coverage-ledger-20261127/README.md`). A concrete
  instruction/data conflict was found at image `0xbe96`/`0xbeb8` (a literal word misdecoded as an
  instruction by the original listing), and a similar misdecoding was independently confirmed at
  `0xd498`/`0xd49c` in later seeded exports.
- All hashes in this project "establish local byte identity... not independently decoded instruction
  semantics, exhaustive xrefs, reachability, runtime values, device safety, or wire behavior" — this
  sentence or its equivalent recurs in nearly every source report and applies to every claim
  summarized in `docs/PROTOCOL.md`, `docs/STORAGE.md`, and `docs/UPDATE-PROTOCOL.md`.

## 12. Historical live flash backup checkpoint (2026-12-01; refreshed 2026-12-11)

This section preserves the original 2026-12-01 readback analysis. A fresh read-only backup on 2026-12-11 reproduced the same 259,584-byte readable-range hash and the candidate-prefix match; the final 2,560 bytes remain unread. The current backup path/hash and exact device facts are summarized in §1 and `docs/HARDWARE-SOFTWARE-MAP.md` §7. No flash write or erase has occurred.

- **Resolved.** An explicitly authorized `ReadMemory` backup of `[0, 0x3f600)` (259,584 bytes) was
  captured and independently re-hashed on a second machine
  (`research/source-captures/keyboard-live-flash-backup-2026-12-01.txt`). Its first 153,296 bytes
  hash-match the candidate CDN image exactly. The "installed-firmware identity" question in item 1
  above is now closed for this unit, on this date, for that address range: this is cryptographic
  confirmation, not a version string or descriptor inference.
- **Resolved (2026-12-02):** the backup's remaining 106,288 bytes are not simple erased padding.
  They are 73%-accounted-for by a legacy firmware generation's leftover `.rodata` string table
  (build tag `0.5.3-5c94586`, a different and older build than the `0.6.2-362dfdd` candidate), not
  a second firmware image, encrypted data, or anything requiring device access to explain. That
  older build is confirmed, via literal `zmk_*` internal symbol names and Zephyr subsystem log
  idioms, to have been built on real ZMK + Zephyr — and (2026-12-02) the current `0.6.2`
  candidate's RTOS kernel is now independently confirmed to be Zephyr too, correcting an earlier
  FreeRTOS-shaped mis-match; see `docs/ZEPHYR-RTOS-MATCH.md`. Full writeup, evidence,
  and new product-feature findings (a separate MCU↔SOM "commander" serial protocol, named LCD
  skin/legend/overlay/plugin behaviors, a backlight-discovery algorithm, a calibration flash
  partition) in `docs/LEGACY-BUILD-BACKUP-TAIL.md`.
- **Also newly confirmed:** `FlashSecurityState` property returns NXP's "unsecure" magic
  (`0x5AA55AA5`) and a small, deliberate boundary probe found `[0x3f600, 0x40000)` consistently
  inaccessible via generic `ReadMemory` (a defined non-success status, not a crash) — almost
  certainly a protected factory-config region independent of the overall security state. No
  WriteMemory, FlashEraseRegion, or FlashEraseAll has been sent anywhere in this project.
- **Resolved (2026-12-02): the context-switch handler is Zephyr's `z_arm_pendsv`, and the RTOS
  kernel is Zephyr.** `FUN_0000bf44` is now named `z_arm_pendsv` (`arch/arm/core/cortex_m/
  swap_helper.S`) — the three-kernel dead end this item previously recorded (FreeRTOS, CMSIS-RTX,
  ThreadX, none matching the handler's named-CMSIS-Core-call style) was caused by never having
  compiled and checked **Zephyr** itself. A second automated signature-matching round got
  Zephyr's kernel and Cortex-M33 arch code to compile standalone (hand-written Kconfig/devicetree
  stubs, no SDK, no network) and found an instruction-level match for the PendSV handler plus the
  SVC handler (`z_arm_svc`), interrupt-init (`z_arm_interrupt_init`), and the message-queue
  put/get path — the same four things flagged as open or mis-attributed in this and the prior
  item. "Named CMSIS-Core-style calls instead of inline assembly" turns out to be this firmware's
  own compiled style (the vendor's compiler/CMSIS-wrapper choice), not a Zephyr-port-specific
  trait being searched for in the wrong place. The previously-confident "FreeRTOS queue-send"
  match (`docs/FREERTOS-QUEUE-MATCH.md`) is also corrected: `FUN_00013dc4` is Zephyr's
  `z_impl_k_msgq_put`, not FreeRTOS's `xQueueGenericSend` — both have byte-ring-buffer layouts
  close enough to fit the same surface evidence; the discriminator (return code `-ENOMSG`/-35 vs.
  FreeRTOS's `errQUEUE_FULL`/0) was in the original evidence the whole time, just mis-read. Full
  corrected writeup, hand-verified against raw disassembly plus 11 more cross-corroborated
  renames: `docs/ZEPHYR-RTOS-MATCH.md`. Not resolved: the exact Zephyr version/commit (older than
  this project's `refs/zephyr` checkout, per an `z_do_kernel_oops` argument-count difference).
