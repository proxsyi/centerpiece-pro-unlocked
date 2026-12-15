# Centerpiece Pro MCU — Known Unknowns and Open Gaps

> **Scope and evidence status (updated 2026-12-13).** This document analyzes the public CDN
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

### DMA0 initialization and request-route boundary (corrected 2026-12-12)

**Round 268 follow-up (candidate-static only):** `0x1fa4` enables ADC0 FIFO0 DMA (`DE.FWMDE0`), submits 72 transfers through `0x1a50`, and configures DMA0 channel 21. The channel-enable write is to DMA0 `ENABLESET` at base `+0x20`, bit 21; it is not the separate INPUTMUX request-enable register. The same caller invokes `0x15e2c` with `(ADC0,1,0,0)`, which reaches `LPADC_SetConvTriggerConfig` for `TCTRL[6]` and writes `0x01000001` (CMD1 and hardware-trigger enable). Exact-part `fsl_inputmux_connections.h` identifies request-enable bit 21 as ADC0 FIFO0 to DMA0 channel 21; this explains the numeric correspondence but does not show the candidate setting `INPUTMUX.DMA0_REQ_ENA_SET` bit 21. The candidate has no exact word for encoded signal ID `0x74015` or exact address literals for `INPUTMUX+0x740` (`0x40006740`) and the `DMA0_REQ_ENA_SET` alias `INPUTMUX+0x748` (`0x40006748`); the intervening `0x40006744` word was also checked. Computed, split, aliased, dynamic, and indirect paths remain open. See `research/source-captures/keyboard-candidate-lpadc-trigger-register-and-dma-request-boundary-round268-2026-12-13.md` and `tests/test_lpadc_dma_trigger_request_boundary_round268.py`.

An offline bounded trace of candidate helper `0x1007c` (called from the ADC/DMA descriptor path at `0x1a50`) finds that DMA0 base `0x40082000` maps to controller index 0 and reads the halfword `0x14` at table `0x22a20`. The raw `LSLS`/`STR` sequence writes `1 << 20` to `SYSCON.AHBCLKCTRLSET[0]` at `0x40000220`, matching the exact-part DMA0 clock-enable bit. The same `DMA_Init` call resets DMA0 through PRESETCTRL bit 20, writes `0x20001c00` to `DMA0.SRAMBASE`, and sets `DMA0.CTRL.ENABLE`. It does not configure `INPUTMUX.DMA0_REQ_ENA_SET`. This corrects the prior misreading that treated the literal pointer `0x22a20` as a table element and attributed a write to `FCCLKSEL6` at `0x400002c8`; that address is not produced by this function. The candidate does have other INPUTMUX code: tail target `0x6154` writes selectors 16/13 to `SCT0_INMUX[1]/[2]`, consistent with exact-part `USB1_FRAME_TOGGLE`/`ADC_IRQ`; other paths configure PINTSEL and dynamic DMA input/output triggers. A bounded disassembly of candidate function `0xdae4` (cataloged as `dma_mcux_lpc_configure`, 952-byte manifest extent) shows two calls to generic helper `0x1ac06` with base `0x40006000`; indexes and encoded values are derived from runtime configuration/context. The source records and resulting effective offsets/payloads remain unresolved. The helper extracts only bits 0–19 from its encoded payload before a 32-bit store, so neither `0xdae4` call can set exact-part ADC0 FIFO0 request-enable bit 21 even if its destination were `INPUTMUX+0x748`. This excludes only those calls through this helper: a separate candidate writer or indirect path may exist, and the effective ADC0 FIFO0 DMA request route remains unresolved. A raw scan found one Thumb-tagged word `0x0000dae5` at file offset `0x223ec`; this does not prove the containing data object's role or runtime invocation. Round 210 corrects an earlier misread of the separate setup path: the literal at `0x3270` is `0x0e000013` (bytes `13 00 00 0e`), so call `0x3210` writes `DMA0_ITRIG_INMUX[1]=19` (`SCT0 DMA request 0`) through helper `0x1ac06`. This is not `SCT0_INMUX[1]` or `DMA0_REQ_ENA_SET` at `INPUTMUX+0x748`; runtime execution and the ADC0 FIFO0 request-enable route remain unverified. The earlier `0x000e1300` interpretation is superseded. See `tests/test_dma_request_writer_route_round210.py` and the exact-part cross-check. This is a bounded static register-semantic discrepancy/partial correspondence, not proof of runtime failure. Candidate ADC command/channel selection remains unresolved. Do not copy unexplained writes into Rust or use them to justify a hardware trial. See `research/source-captures/keyboard-candidate-lpadc-dma-exact-part-crosscheck-2026-12-11.md` and `docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md`. No device write, erase, or programming was done in this pass.

Round 211's bounded whole-image crosswalk finds five exact `0x40006000` words and ten PC-relative loads; all associated callsites are in the current manifest extents. Across those paths, `0x1abf8`/`0x1ac14` are fixed SYSCON writes, the `0xd140` indexed write has a maximum conservative byte offset `0x4bc` (below `INPUTMUX+0x748`), and the two dynamic `0xdae4` calls through `0x1ac06` cannot set payload bit 21 because the helper masks to bits 0–19. No exact absolute `0x40006740`, `0x40006744`, or `0x40006748` words were found. This is a bounded exact-literal/direct-call crosswalk only: computed aliases, alternate register bases, and indirect writer paths remain unreviewed; ADC0 FIFO0 request-enable routing remains unknown. See `research/source-captures/keyboard-candidate-inputmux-base-literal-audit-round211-2026-12-11.md` and `tests/test_dma_inputmux_base_literal_audit_round211.py`.

### Candidate DMA channel-clear paths and signed-index boundary (Round 273; static only)

In the pinned `dma_mcux_lpc_configure` span `[0xdae4,0xde9c)`, bounded paths at `0xdc4e` and `0xdd08` read the candidate channel CFG word, clear bit 1 with `BIC #2`, and store it. Exact LPC5526 headers identify bit 1 as `DMA_CHANNEL_CFG.HWTRIGEN`; the stores map to `CHANNEL[index].CFG` only if the runtime base is DMA0 and the signed-byte index is valid. The `0xdc4e` path rejects index `-1` and requires a paired selector match, but has no visible `0..22` check. At `0xdd08`, index `-1` branches to `0xdce4`; only when `r9 == r2` does execution fall through to the helper and CFG store. A mismatch branches to `0xdd0c` and skips both. No local channel-range validation is visible in the bounded sequences.

The called helper `0x18ca8` performs `base + 0x28 + 4*(index[7:5])`, ORing bit `index[4:0]`. For valid DMA0 channels 0–22, this selects `DMA0.COMMON[0].ENABLECLR` at base `+0x28` (not `ENABLESET` at `+0x20`). Conditionally, if the `0xdd08` sentinel path has index `-1`, matching selector, and DMA0 base, the helper address is `0x40082044` (`COMMON[0].RESERVED_4`) with mask `0x80000000`; the following CFG calculation addresses `0x400823f0`, in `RESERVED_1` before the channel array. These are candidate-static arithmetic results under the stated conditions, not observed invalid runtime indexes or MMIO writes. Candidate data contains a possible object-to-DMA0-base chain through `0x1e218`/`0x223d8`, but does not prove that object is passed to or reaches this function. Full invocation, runtime base/index values, all-writer coverage, and hardware effects remain unresolved. See `research/source-captures/keyboard-candidate-dma-channel-cfg-clear-round273-2026-12-13.md` and `tests/test_dma_channel_cfg_clear_round273.py`.

### Candidate DMA configure context guard and slot bound (Round 212; static only)

The candidate object at `0x1e218` points at context words `0x223d8` and API table `0x223ec`. In the pinned image, context `+4`, `+8`, and byte `+13` are zero. Within `[0xdae4,0xde9c)`, the branch at `0xdc02` reaches guards at `0xdc7a`/`0xdc7e`; zero context `+4` or `+8` selects cleanup and return `-6` before packed-writer calls at `0xdd52`/`0xdd64`. Thus, if the configure entry receives object `0x1e218` and resolves its context through that object, the observed candidate `+4` value prevents this dynamic mux-write branch. The object/table relation does not prove that the function receives this object at runtime.

On a branch that passes the guards, candidate instructions set `r1=0`, copy it to `sl`, compare `sl` unsigned against the context byte at `+13`, and increment/recheck only through the bounded slot loop. A path reaching the first writer therefore supplies an index in `[0,count-1]`; the actual slot still depends on runtime data. A forced-Thumb full-image scan found no direct `BL` decoding to `0xdae4`, but the Thumb-tagged API-table entry and possible indirect dispatch remain; this is not a complete caller census. Effective dynamic destinations, invocation, and ADC0 FIFO0 request routing remain unresolved. See `research/source-captures/keyboard-candidate-dma-dynamic-context-record-round212-2026-12-11.md` and `tests/test_dma_dynamic_context_record_round212.py`.

### Candidate DMA configure-table dispatcher cross-check (Round 213; static only)

A whole-image exact little-endian scan found no stored word for dispatcher `0x1858` or Thumb pointer `0x1859`; object pointer `0x1e218` occurs only at `0x1e00c` and `0x24e88`, table pointer `0x223ec` only at `0x1e220`, and first table entries `0xdae5`/`0xda4d` only at `0x223ec`/`0x223f0`. A whole-image forced-Thumb pass produced two direct `BL` decodings to `0x1858`, at `0x19274` and `0x192b4`, inside separate cataloged PWM methods; each loads `r0` from an indexed array before the call. The previously traced manager path selects child `0x1e5d8` and table `0x22518`, not the DMA object/table. These facts do not establish the owner of record `0x24e84`, a route from either `0x1e218` data reference into the dispatcher, or runtime execution, and they do not exclude computed/indirect calls. Continue tracing record ownership/consumption and the conditional callback path through `0x18dce`/`0x10220`, alongside computed/alternate-base INPUTMUX writers. See `research/source-captures/keyboard-candidate-dma-configure-table-dispatch-round213-2026-12-11.md` and `tests/test_dma_dispatch_target_occurrence_round213.py`.

### Candidate DMA0 IRQ vector-table consumer (Round 214; static only)

The candidate startup-data copy from image `[0x23c3c,0x2553c)` to SRAM `[0x20000000,0x20001900)` would place the two IRQ slot pairs beginning at SRAM `0x20001244`, if that candidate reset path executes. The words at image offsets `0x24e80`, `0x24e84`, `0x24e88`, and `0x24e8c` are respectively `0`, `0x1801d`, `0x1e218`, and `0x18dcf`; do not confuse the destination table base `0x20001244` with the first template word. Exact-part `DMA0_IRQn = 1` maps to vector index 17/offset `0x44`; the candidate vector targets `_isr_wrapper` at `0xc198`. Its raw instructions compute `(IPSR - 16) * 8`, use table base `0x20001244`, load `{argument, handler}`, and `BLX` the handler. For DMA0, that selects slot 1 at `0x2000124c`, conditionally yielding argument `0x1e218` and Thumb handler `0x18dcf` (`0x18dce`). This connects the candidate template to the previously traced DMA IRQ stub/handler path at static data-flow level only; startup execution, runtime table state, IRQ firing, callback invocation, and effective ADC0 FIFO0 request routing remain unverified.

The generic writer at `0xbb50` stores a two-word slot with an 8-byte stride. Its bounded wrapper at `0x18024` reorders the handler/argument inputs before calling that writer. The only whole-image forced-Thumb direct `BL` decoding to this wrapper is `0x6386` in `configure_sctimer_channels_for_kscan_adc`; its argument literals identify index 12, handler `0x5f35`, and argument `0x1e5c0`, not DMA0 index 1. This is only a bounded direct-call check, not a complete computed/indirect writer census; it also does not rule out later overwrites of the initialized DMA0 slot. A forced-Thumb scan prints branch-like decodings within the initialized-data source range; those bytes are not treated as instruction boundaries. See `research/source-captures/keyboard-candidate-dma0-irq-vector-consumer-round214-2026-12-11.md` and `tests/test_dma_irq_vector_table_consumer_round214.py`.

### Candidate MOVT screen for computed INPUTMUX addresses (Round 215; static only)

The image-pinned whole-image forced-Thumb listing contains 58,333 parsed instruction lines, including 158 `movw` decodings and zero `movt` decodings. This excludes only a decoded `MOVW`/`MOVT` address-construction sequence in that listing; data may decode as instructions and other arithmetic forms, literal-loaded bases, aliases, or indirect paths are not excluded. The separate exact-literal scan found no absolute request-enable address words. Thus this does not close the computed/indirect INPUTMUX writer audit or establish an ADC0 FIFO0 request-enable route. See `tests/test_dma_mmio_movt_scan_round215.py` and `research/source-captures/keyboard-candidate-inputmux-movt-census-round215-2026-12-11.md`.

### Candidate phase-1 DMA callback cross-check (2026-12-11)

The candidate phase table at `0x226bc` places record `[0x1e008,0x1e010)` in
phase 1; its words `0x0000d999` and `0x0001e218` identify a candidate callback
entry at `0xd998` and argument object at `0x1e218`, conditional on the
candidate startup path executing. Its bounded body fills two config-counted
buffers with `0xff`, clears a byte, calls `DMA_Init` with candidate base
`0x40082000` (LPC5526 DMA0), invokes the fixed SYSCON write helper, and returns
zero. The dispatcher then sets a bit in candidate RAM before calling `0x17b88`.
This narrows the static phase-1 initialization sequence but does not establish
runtime invocation, runtime values, ADC0 FIFO0 request routing, or hardware
behavior. Follow-up analysis locates `0x223ec` at offset `+8` of object
`0x1e218`; its first two Thumb-tagged entries point to `0xdae4` and `0xda4c`.
Generic dispatcher `0x1858` calls through those relative slots, but the two
recognized direct call sites (`0x19274` and `0x192b4`) are in methods reached
through manager object `0x1e608`, whose bounded child array selects `0x1e5d8`
with table `0x22518`, not object `0x1e218`. Separately, data at `0x24e88`
contains `0x1e218` followed by `0x18dcf`; the stub at `0x18dce` conditionally
forwards the object's candidate base `0x40082000` to `0x10220`. These are
candidate-static pointer/data-flow facts only: table ownership and dispatch
for this object, runtime callback registration/invocation, runtime reachability, and
ADC0 FIFO0 request routing remain unresolved. See
`research/source-captures/keyboard-candidate-phase1-dma-callback-2026-12-11.md`,
`research/source-captures/keyboard-candidate-dma-instance-api-table-2026-12-11.md`,
and `tests/test_dma_api_dispatch_table_round201.py`.

Round 208 found two candidate-static direct calls to `DMA_SetCallback`, at
`0x1af4` and `0xdbba` within bounded routines. The `0xdae4` setup site passes
callback pointer `0x18d47`; the `0x1a50` site conditionally passes `0x1cf5` or
null. These are code-level registration instructions only: neither setup
routine's runtime execution nor subsequent IRQ dispatch is established. The
initial two-byte overlap interpretation for `0x1cf4` was provisional and is
superseded by the Round 209 raw-boundary reconciliation below.

Round 209 separates the candidate-static diagnostic extent at `0x1b40` as
`[0x1b40,0x1cf4)` (436 bytes) and catalogs callback candidate `0x1cf4` as
`[0x1cf4,0x1d04)` (16 bytes, including alignment NOP and its referenced
literal at `0x1d00`). The callback returns with incoming `r0` unchanged when
`r2` is zero; otherwise it loads semaphore pointer `0x20001650` and tail-branches
to `z_impl_k_sem_give` at `0x14098`. At `0x1a50`, raw register flow preserves
entry `r3` in `r8`, selects callback pointer `0x1cf5` or null, and calls
`DMA_SetCallback`; the exact little-endian callback-pointer word occurs at
`0x1b38`. This resolves the catalog boundary only. Runtime setup, callback
registration on-device, IRQ dispatch, and hardware behavior remain unproven.
The C-like source model preserves `r0` on the zero-`r2` path; the nonzero
tail-target residual is marked `extraout_r0` because the existing
`z_impl_k_sem_give` declaration is `void`. The three reconstructed IRQ call
sites discard callback `r0`.
See the Round 209 section in
`research/source-captures/keyboard-candidate-dma-instance-api-table-2026-12-11.md`
and `tests/test_dma_callback_registration_round208.py`.

Round 203 bounded raw inspection adds method `0x18d8e`, which uses a signed-byte
channel map and `0x130` slot stride to mark an entry active and start its handle.
The `DMA_Init` and `DMA_IRQHandle` C-like signatures were corrected to match
observed register flow. This is not proof of live table ownership or invocation,
complete ABI equivalence, ADC request routing, or hardware behavior; see
`tests/test_dma_api_and_irq_boundary_round203.py`.

Round 204 bounds ADC command-record selection but not the runtime channel values:
`0x2368` applies command slots 1–3 from `0x20000990`, `0x200009b4`, and
`0x200009d8` when its second argument is 9; otherwise it applies slot 1 from
`0x200009fc`. Fixed setup sites `0x1fa4` and `0x245c` apply slots 1–3 from the
first three records. The candidate setter reads a word at record `+4`, matching
the exact-part SDK's `channelNumber` field offset. Who populates these RAM
records, their values at call time, and any physical sensor/pin mapping remain
unknown. Do not treat command-slot IDs as physical LPADC channels. See
`research/source-captures/keyboard-candidate-lpadc-command-records-round204-2026-12-11.md`
and `tests/test_lpadc_command_record_selectors_round204.py`.

Round 205 adds candidate-static consumer evidence: `0x2ee4` passes slot 1 and
record `0x200009fc` to the setter; `0x32a8` passes slots 1–3 from base
`0x20000990` with offsets 0/36/72. `kscan_adc_init` calls `0x32a8` on one
conditional branch, and routine `0x2fdc` conditionally calls `0x2ee4`. This
still does not establish record contents, complete writer coverage, runtime
execution, channel meaning, or physical pin mapping. See
`research/source-captures/keyboard-candidate-lpadc-additional-record-consumers-round205-2026-12-11.md`
and `tests/test_lpadc_additional_record_consumers_round205.py`.

Round 206 resolves the candidate reset-copy **initial template bytes** for all
four records: startup calls `z_data_copy` at `0x149d8`, whose bounded copy path
copies `[0x23c3c,0x2553c)` to SRAM `[0x20000000,0x20001900)` if the candidate
reset path executes. The words at the four LPADC record addresses are pinned in
`tests/test_lpadc_record_initial_values_round206.py` and listed with their
source image offsets in
`research/source-captures/keyboard-candidate-lpadc-record-initial-values-round206-2026-12-11.md`.
At `+4`, the template words are `0,2,3,0`; the exact-part SDK places
`channelNumber` at that structure offset and candidate setter `0x1a8ce` reads
it. This establishes only copied template values, not runtime SRAM values,
later writers, actual physical channels, or execution on the physical unit.
Complete direct/computed writer coverage and live values remain unresolved.
An exact little-endian scan pins the raw pointer-word locations in the
candidate image, but computed pointers and writes through aliases are outside
that census; the occurrence list does not prove ownership or access semantics.

### Candidate computed LPADC writer (Round 229; candidate-static, 2026-12-12)

`parse_and_initialize_endpoint_descriptor` at `0x1889e` computes a 36-byte
slot from the object field at `+0x10`, with formula `base + 0xb4 + 36*index`
for indices 0–14, and calls a bounded helper that clears the slot before later
conditional field stores. The candidate LPADC consumer at `0x18a04` loads the
same field offset, walks 15 36-byte slots, and passes selected records to
`LPADC_SetConvCommandConfig`. If that field equals `0x200008dc`, slots 0–3
overlap the four known records. No exact stored word for that candidate base
was found; field initialization/writers, runtime base, object identity,
dispatch, and execution remain unresolved. The 15-slot extent beyond the four
known records is not classified as those records. Round 228 remains a bounded
literal-pointer/API audit, not a complete writer census. See
`research/source-captures/keyboard-candidate-lpadc-computed-record-writer-round229-2026-12-12.md`
and `tests/test_lpadc_computed_record_writer_round229.py`.

### Round 299: complete the mode-6 `initialize_usb_device_context_for_mode_4_or_6` call chain; confirm no `DATABUFSTART` writer exists in it for mode 6

Continuing Round 283's open "complete writer census" question, offline/source-level
only, no device access. The candidate's `initialize_usb_device_context_for_mode_4_or_6`
(`0x10aa0`, now fully read rather than screened) is the sole caller of
`USB_DeviceLpc3511IpSetDefaultState` (`0x1b0da`) reached from `usb_dc_attach`. For mode 6
it shifts the context pointer by `0x5b` words (`0x16c` bytes, matching Round 279's
`base+0x16c` finding) and sets the speed byte (relative offset `+0x16b` after the shift)
to `1` *before* calling `SetDefaultState`; for mode 4 the context is unshifted and the
speed byte is set to `0`. `SetDefaultState`'s own body (now read in full, not just
disassembled) gates its sole `DATABUFSTART` store (`*(controllerBase+0xc) = *(context+4)`)
behind `speed == 0` — confirming Round 280's finding, but now from the complete two-caller
source rather than a single decoded branch. Net result: in this fully-traced path, mode 4
(`USB0_BASE_NS`) **does** program `DATABUFSTART` — to the address of the *second* of three
64-byte buffers this same initializer dynamically claims via
`claim_first_fit_run_of_64_byte_units_for_size(0x40)` — while mode 6 (`USBHSD_BASE_NS`,
the board's actual controller per Round 279) **does not**, anywhere in this chain.

This closes the specific question "does `initialize_usb_device_context_for_mode_4_or_6`'s
call to `SetDefaultState` write `DATABUFSTART` for mode 6" (no), but does **not** close
Round 283's broader writer census: it does not rule out a separate USBHSD-specific
low-level init routine outside this chain (the comment on `SetDefaultState` notes it
matches Zephyr's shared `usb_device_lpcip3511.c` driver, which both USB0 and USB1/USBHSD
call into — a *high-speed-specific* setup step before that shared call, if one exists,
is not ruled out and has not been located). It also does not establish the register's
power-on-reset default value for `USBHSD_BASE_NS`, whether that default is acceptable for
`USB_DeviceLpc3511IpGetActualBufferAndPrime`'s 4 MiB range check (`(DATABUFSTART^actualBuffer)
< 0x400000`) against real SRAM addresses, or any runtime/board fact. The NXP reference
`usb_device_lpcip3511.c`/`fsl_lpc55xx` high-speed init source is not vendored in this repo
and was not consulted. Rust USB transport remains unwired; no hardware access or device
operation occurred this round; separate approval remains required for USB/HID access,
reset, write, erase, or flash.



The candidate 24-byte registry row `[0x1e590,0x1e5a8)` has name pointer
`0x23add` (`adc@a0000`), operation-table pointer `0x223b0` at `+8`, and
descriptor-registration object pointer `0x200002e0` at `+0x10`, matching the
field layout bounded for the `HID_0` row. The first two table words target
`0x1889e` and `0x18a04`, which both load `[r0+0x10]`. Candidate data pair
`[0x1e158,0x1e160)` contains pointer/argument-shaped words `0x1892f` and
`0x1e590`, but its table role and invocation are not established. If those
methods receive this row, their computed slots are `[0x20000394,0x200005b0)`, distinct
from the four known LPADC records. The startup-copy template for those 540
bytes is zero, conditional on the candidate copy path. This narrows one
candidate row/base association, not method dispatch, same-row arguments,
runtime values, or writer completeness. Round 229's `0x200008dc` alias remains
valid arithmetic but is unsupported for this row. See
`research/source-captures/keyboard-candidate-lpadc-registry-descriptor-base-round230-2026-12-12.md`
and `tests/test_lpadc_registry_descriptor_base_round230.py`.

### Round 231 table-shaped zero-return targets (candidate-static, 2026-12-12)

Candidate data at `0x223bc` and `0x223c0` contains Thumb-tagged values
`0x18c03` and `0x18ca5`. Their cleared targets `0x18c02` and `0x18ca4` each
decode to a four-byte `movs r0,#0; bx lr` entry and are now cataloged in the
manifest/source. This resolves those byte spans, not the extent or ABI of the
surrounding table-shaped data, target ownership, dispatch, invocation, or
runtime behavior. Same-row arguments for the Round 230 parser/consumer, the
complete computed/bulk/DMA/indirect writer census, and live LPADC state remain
unresolved. See
`research/source-captures/keyboard-candidate-lpadc-zero-return-table-entries-round231-2026-12-12.md`
and `tests/test_lpadc_table_zero_return_entries_round231.py`.

### Round 232 callback-range argument provenance (candidate-static, 2026-12-12)

The six boundary words at `0x226bc` place pair `[0x1e158,0x1e160)`—callback
`0x1892e` and argument pointer `0x1e590`—inside `[0x1e040,0x1e1b0)`, which the
raw dispatcher selects with `r0=3`. Its nonzero-argument arm calls the callback
with that pointer in `r0`. The inspected `z_cstart` body dispatches ranges 0, 1,
and 2 only; this pair is therefore not reached by those specific calls. This
does not exclude other callers/computed dispatch, establish runtime execution,
or show that the separate operation-table methods `0x1889e` and `0x18a04` receive
the same row. Same-row parser/consumer arguments, method-table ownership,
complete computed/bulk/DMA/indirect LPADC writer coverage, and live state remain
unresolved. See
`research/source-captures/keyboard-candidate-lpadc-registry-range-provenance-round232-2026-12-12.md`
and `tests/test_lpadc_registry_range_provenance_round232.py`.

### Round 233 operation-table same-row call trace (candidate-static, 2026-12-12)

Bounded candidate function `[0x1858,0x18e8)` preserves its input row in `r5`,
loads operation-table slot `+4` and calls it at `0x186c`, then on a later
conditional path loads slot `+0`, restores the same row in `r0`, and calls it
at `0x18d4`. For row `0x1e590`, whose table pointer is `0x223b0`, those slots
target consumer `0x18a04` and parser `0x1889e`, respectively. This resolves the
same-input-row relation inside this bounded dispatcher, but not that the ADC
row is passed to it: inspected direct callers are PWM methods with
array-derived `r0`, and computed/indirect caller routes remain open. The
Round 232 range-3 pair is likewise not reached by the inspected `z_cstart`
calls (indices 0–2); other dispatch paths are not excluded. Runtime execution,
LPADC writer completeness and live values remain unverified. See
`research/source-captures/keyboard-candidate-lpadc-operation-table-same-row-round233-2026-12-12.md`
and `tests/test_lpadc_operation_table_same_row_round233.py`.

### Round 236 indexed indirect BLX and callback-table initialization (candidate-static, 2026-12-12)

Two independent read-only audits reproduced 226 whole-image forced-Thumb
`BLX` decodings, with operand counts `r3=162`, `r5=20`, `r4=11`, `r6=11`,
`r7=8`, `r9=4`, `r8=3`, `r2=3`, `sl=2`, `fp=1`, `sp=1`. This is a decoding
census, not a complete callsite-provenance audit. At candidate offset
`0x103f0` (bytes `98 47`), a bounded forced-Thumb sequence loads `r3` from
`[0x200079f4 + 4*r6]` and calls it only if nonzero. The local counter starts
at zero and is limited by a compare against 16, but the site lies in a
`MANIFEST.csv` gap; function ownership, valid instruction boundaries,
reachability and execution remain unconfirmed.

Cataloged `SCTIMER_Init` at `0x10408` loads the same SRAM base from literal
`0x104b4`, then passes base `0x200079f4`, zero fill byte, and length 64 to
byte-fill helper `0x1ded6`. If called, it clears candidate table range
`[0x200079f4,0x20007a34)`. No nonzero-entry writer/registration or live table
value was established. Exact stored words for `0x1abf8`/`0x1abf9`,
`0x1ac06`/`0x1ac07`, and `0x1ac14`/`0x1ac15` remain absent from the image;
this does not exclude a later SRAM write or an indirect helper target. Whole-census
provenance and reachability remain incomplete beyond bounded paths documented
in Rounds 223–224 and this sample. Dynamic table writers and live table values
remain unresolved. See
`research/source-captures/keyboard-candidate-blx-indexed-dispatch-round236-2026-12-12.md`
and `tests/test_blx_indexed_dispatch_round236.py`.

### Round 237 BLX alias-register provenance follow-up (candidate-static, 2026-12-12)

The four alias-register decodings are now bounded locally. At `0x978e`, owned
code reads `r3` from RAM address `0x20007360`, then loads `fp` from `[r3+8]`;
At the Round 237 checkpoint, the RAM pointer, target value, object meaning,
and writer/registration paths were unresolved; Round 240 traces one bounded
writer below. The two owned `BLX sl` sites at `0x1c1dc` and `0x1c20c`
load `sl` from the sixth AAPCS32 incoming stack argument of
`lfs_ctz_traverse`. Three bounded direct callers in `lfs_fs_traverse_` forward
that function's own incoming callback argument into the same slot; this does
not resolve the callback's value or exhaust its callers. The `BLX sp` decoding
at `0x1e650` remains in a manifest gap, without proof of a valid instruction
boundary or target. No site is excluded as a possible indirect helper target;
none is established. This is not a complete 226-site census. See
`research/source-captures/keyboard-candidate-blx-alias-register-provenance-round237-2026-12-12.md`
and `tests/test_blx_alias_provenance_round237.py`.

### Round 235 literal-backed method argument provenance (candidate-static, 2026-12-12)

A byte-offset scan of the pinned image finds exact manager-object word `0x1e608`
only at `0x6534`, `0x66e8`, and `0x1e19c`. Literal `0x6534` is consumed by
`LDR r0,[PC,#20]` at `0x651e` in bounded method
`clamp_3_to_100_store_byte_and_invoke_callback` `[0x650c,0x6530)`. That path
loads object `+8`, selects method-table slot `+16` (word `0x1927d`, entry
`0x1927c`), sets index `r1=0`, and tail-branches. The method reads the
one-element descriptor at `0x22494`, selects child `0x1e5d8`, and calls
`0x1858` with that child in `r0`. Its `+8` table `0x22518` starts with
`0x19565/0x1952f`, not ADC table `0x223b0`'s `0x1889f/0x18a05`. This upgrades
one known call path from conditional-on-incoming-object to a literal-backed
candidate object/index path; it remains static and does not prove execution or
exclude other callers. The other exact occurrences at `0x66e8` and `0x1e19c`
are not linked to this dispatcher here. See
`research/source-captures/keyboard-candidate-lpadc-manager-method-argument-provenance-round235-2026-12-12.md`
and `tests/test_lpadc_manager_method_argument_provenance_round235.py`.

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

- **`HID_0` receive-selector mutation remains unresolved (candidate-static):** phase table `[0x226bc,0x226d4)` places registry row `0x1e578` in phase 3 with callback `0x18788` and descriptor registration callback `0x7e7c` in phase 4. `0x18788` returns zero; the phase manager marks a status bit in separate lifecycle object `0x20001460` and calls wrapper `0x17b88(row)`, which checks bit 8 at `[row+0x14+0x64]` and tail-calls `0xa15c` only when set. `0x4ad0` reads the distinct row `+4` context `0x200017d0`, follows it to selector pair-list `0x20000cd4`, and reads byte `+0x0c` (template value 0, mapped to internal row 0; `(0xce31,0x80)` maps to row 1). LLVM 21.0.0 `thumbv8m.main` decoding shows `0x17ae8` acquire-loads a word and returns the bit selected by `r1`; `0x17b88` gates on bit 8 of `[row+0x14+0x64]`. Block `0xa15c` rejects bit 6, skips when bit 5 is already set, and after a nonnegative indirect callback result atomically sets bit 5 in that separate record. Its inspected direct instructions do not access row `+4` or selector byte `0x20000ce0`. The `HID_0` row's `+0x14` word is zero while its `+0x10` pointer is `0x200075ec`; `0x17b88` therefore returns before the bit-8 test for this phase-3 row. The general indirect callback at a non-null `row+0x14` record is not linked to the `HID_0` row or its `+0x10` object. A bounded sweep found no embedded literal for `0x20007658`; the only two attributable code stores using offset `+0x6c` belong to unrelated numeric-limit/I/O-context fields, while three other full-section decodes are unclassified and not accepted as code. This is not exhaustive writer coverage. `0x1d584`'s explicit stores are to record `+0x34` and `+0x3c` after `0x1ded6(base,0,0x30)`; `0x1ded6` is a byte-fill loop, so this call clears its generic helper record `+0x30..+0x5f`, not that record's `+0x6c` field. Startup `0x13a3c` uses the same fill helper to zero `[0x20001a00,0x20009c94)`, which includes the `HID_0` row-`+0x10` descriptor object `0x200075ec` and its `+0x64/+0x6c` words at `0x20007650/0x20007658`; these fields begin zero on the candidate reset path, but their meanings are unknown. Phase 4 `0xd044` populates the object's descriptor fields at `+0..+8` and `+0x18/+0x1c`, not these offsets. `0x13ad0` runs phases 0–2 before creating task entry `0x13a08`, which runs phases 3–4. The phase-2 callback `0xeccc` sets CPACR and timer state plus two fixed RAM words, but does not directly access the target object; phase-1 callback bodies remain untraced. For the `HID_0` phase-3 call, `0x17b88` reads null from row `+0x14` and returns before inspecting any record. The reset-zeroed object at row `+0x10` is populated by phase-4 descriptor registration and is not the generic helper record. The direct stores do not target the selector, but other helper/callback effects and computed writers do not rule selector mutation out. Decoder triple is not physical MCU identification; no USB endpoint/report mapping or physical execution is established. See `research/source-captures/keyboard-candidate-hid0-state-phase-gate-2026-11-30.txt`.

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

### Round 238 — LittleFS callback target (candidate-static only)

The `lfs_alloc` extent passes literal-backed Thumb target `0x1bd72`
(`lfs_alloc_lookahead`) into `lfs_fs_traverse_`. A separate `lfs_fs_size_`-named
extent passes `0x1bdd6`, decoded from the sole exact Thumb-tagged word
`0x1bdd7` at `0x11a24`. The ten-byte raw leaf at `0x1bdd6` loads, increments,
and stores the 32-bit value addressed by `r0`, then returns zero. It is
cataloged as `raw-reconstructed`; its function name is descriptive, not an
original-symbol recovery. The Round 237 bounded caller trace forwards these
callbacks through three known `lfs_ctz_traverse` calls to conditional
`BLX sl` sites. No runtime callback execution, pointed-to object role,
complete caller/writer set, or INPUTMUX target is established. See the Round
238 source capture and `tests/test_blx_sl_callback_targets_round238.py`.

### Round 239 — callback context for `lfs_fs_size_` (candidate-static only)

The bounded `lfs_fs_size_` extent initializes a local count to zero, passes its
address as `lfs_fs_traverse_`'s third argument, and returns the count when the
traversal returns zero. `lfs_fs_traverse_` carries that context in `r6` and
passes it in callback `r0` on its bounded direct callback path. On the bounded
CTZ path it forwards callback/context as stack arguments six/seven; the
`lfs_ctz_traverse` callback sites reload the seventh argument as `r0` before
conditional indirect calls. Together with Round 238's raw leaf this supports a
bounded static counter context, not runtime execution, a live count, caller/context
coverage, or hardware behavior. See the Round 239 source capture
and `tests/test_blx_callback_context_round239.py`.

### Round 240 — bounded `0x20007360` slot writer (candidate-static only)

Exact-word scanning finds `0x20007360` at three literal pools, independently
loaded by bounded code at `0x9718`, `0x9840`, and `0x9998`. The last consumer,
`lock_and_evict_mismatched_cached_object` `[0x998c,0x99e2)`, conditionally
clears the slot after a first-byte mismatch or stores a matching pointer from
candidate range `[0x256b8,0x256cc)` (one 20-byte record). Its object offsets
`+12` and `+16` are dynamic indirect-call fields. The same slot is read by the
Round 237 `BLX fp` path via object offset `+8`, and by the bounded `0x9838`
extent via offsets `+4` and `+8`. This links static read/write paths to one
address; it does not prove runtime ordering, selected object, target values,
registration, or complete writer coverage. Adjacent word `0x20007364` is
referenced from an unowned decode at `0x9dd6` and is not merged into this slot.
See `research/source-captures/keyboard-candidate-blx-fp-slot-writer-round240-2026-12-12.md`
and `tests/test_blx_fp_slot_writer_round240.py`.

### Round 241 — bounded direct callers of the slot writer (candidate-static only)

Whole-image forced-Thumb disassembly yields two direct `BL 0x998c` decodings,
at `0x9a20` in `scan_8byte_key_table_and_update_12byte_rows` and `0x9aba` in
`route_event_by_cached_object_type`; both sites have unique manifest owners.
The first bounded path scans literal-backed intervals and passes
branch-dependent values in `r0`–`r2`. The second calls `0x8e28`, then conditionally
passes its nonzero result in `r0` and a copy in `r1`; `r2` was unresolved at this
checkpoint. Round 242 resolves it conditionally for this call path; see below.
No decoded direct unconditional branch or exact stored word for `0x998c` or
Thumb address `0x998d` was found. This is not a complete caller census:
indirect/computed transfers, runtime-built targets, and reachability remain
unknown. The callback/object semantics and complete slot-writer set are also
unknown. See
`research/source-captures/keyboard-candidate-blx-fp-slot-callers-round241-2026-12-12.md`
and `tests/test_blx_fp_slot_callers_round241.py`.

### Round 242 — helper-to-writer register flow (candidate-static only)

The helper at `0x8e28` loads the input pointer's first word into `r2`, compares
it with exact literal `0x20c68` at `0x8e38`, and returns `r0+8` on equality or
zero otherwise. The bounded caller at `0x9ab2` copies that return into `r1`,
branches around the writer when zero, and reaches `0x998c` only for the equality
case. Thus, conditional on reaching the writer with a readable input pointer,
its arguments include `r0=input+8`, `r1=input+8`, and `r2=0x20c68`. This is a
path-specific raw-register inference, not runtime input, invocation, domain
semantics, or complete direct/indirect caller coverage. See
`research/source-captures/keyboard-candidate-slot-writer-argument-helper-round242-2026-12-12.md`
and `tests/test_slot_writer_argument_helper_round242.py`.

### Round 243 — reconcile BLX raw signatures and instruction starts

The pinned image has 256 halfword-aligned raw signatures matching
`(halfword & 0xff87) == 0x4780`, but the whole-image forced-Thumb disassembler
reproduces 226 decoded `BLX` instruction lines. The other 30 signatures (29
LR-pattern and one r0-pattern) are all second halfwords of decoded 32-bit Thumb
instructions. This resolves the count discrepancy, not boundary validity for
all remaining sites or runtime reachability. The Round 223 helper exclusion
remains supported only for its one referenced callback object and five bounded
direct-helper caller extents; no global negative target census is established.
Exact target words/Thumb forms for `0x1abf8`, `0x1ac06`, and `0x1ac14` remain
absent, but computed and dynamic callback paths are unresolved. See
`research/source-captures/keyboard-candidate-blx-raw-signature-boundary-reconciliation-round243-2026-12-12.md`
and `tests/test_blx_raw_signature_boundary_reconciliation_round243.py`.

### Candidate SCTIMER callback-table clear path (Round 244; static only)

Four decoded direct calls to `kscan_adc_init` fall in manifest-owned command/main
extents; a fifth at `0x15bc0` is in a manifest gap and is not counted as a
confirmed caller. The owned paths have local status guards. `kscan_adc_init`
returns when candidate byte `0x20007810` is nonzero; on its zero branch it sets
the flag, calls `0x31e0` and `0x32a8`, and tail-branches to `0x6154`. That
routine prepares a stack config and calls `SCTIMER_Init` at `0x10408` with
candidate base `0x40085000` (`SCT0_BASE_NS`). The bounded `SCTIMER_Init` body
converges at `0x10478` and clears 64 bytes at `0x200079f4` through `0x1ded6`;
Round 236 traces an indexed candidate `BLX r3` read from that same 16-word
table. This establishes a conditional candidate-static clear path only, not
startup order, runtime execution, later nonzero writers, a live callback value,
or dispatch. A separate direct `SCTIMER_Init` call at `0x193fc` is inside
`mcux_sctimer_pwm_init`; no direct transfer to that function entry was decoded,
and its pointer-shaped word at `0x1e168` has no proven consumer. Continue
bounded table-writer/consumer tracing without promoting the pointer word to
invocation evidence. See
`research/source-captures/keyboard-candidate-sctimer-init-callback-table-round244-2026-12-12.md`
and `tests/test_sctimer_init_candidate_paths_round244.py`.

### Round 245 — LPADC computed-writer alias and registry initializer path (candidate-static)

For parser `0x1889e`, a 36-byte slot is computed as `r6+0xb4+36*index`, with
index 0–14. Intersecting the full known record interval `[0x20000990,0x20000a20)`
is arithmetically possible only for byte-valued `r6` in the inclusive range
`0x200006c1..0x2000096b`. Round 229's `0x200008dc` is one aligned example
mapping slots 0–3 to the four record starts, not the full alias range. If the
parser receives row `0x1e590`, its `+0x10` field gives `0x200002e0`, outside
that range; the method-table pointer and same-row dispatcher path do not prove
that this row reaches the parser. No decoded `BL` or unconditional `B`
transfer to `0x1889e` was found; indirect/computed callers and runtime `r6`
remain unresolved.

Candidate gap code at `0x1892e` passes `sp` to defaults helper `0x1a83e`, whose
writes are stack-local. Later stores/calls use dynamic bases. Conditional on
input row `0x1e590`, those resolve to MMIO `0x400a0040`, metadata `0x200002e0`,
and callback pointer `0x18919` (entry `0x18918`); that callback sets priority
and enables IRQ 22 through bounded helpers. These paths show no direct store to
the known LPADC records under that row assumption, but do not exclude other
input objects, downstream interrupt effects, or other writer routes. The row's
registry pair is selected by dispatcher index 3; inspected `z_cstart` calls
indices 0–2 only, while other callers remain open. This is not a complete
writer/caller census or runtime claim. See
`research/source-captures/keyboard-candidate-lpadc-parser-alias-interval-round245-2026-12-12.md`
and `tests/test_lpadc_parser_alias_interval_round245.py`.

### Round 246 — candidate range dispatch from thread setup (candidate-static)

The whole-image forced-Thumb listing reproduces five `BL` decodings to range
dispatcher `0x139a4`: two in candidate code at `0x13a12`/`0x13a1c` with
`r0=3`/`r0=4`, and three in bounded `z_cstart` with indices 0–2. The exact
Thumb-tagged word `0x13a09` at `0x13b94` is loaded by `z_cstart` and passed as
`r3` to `z_setup_new_thread` at `0x13c48`; the bounded helper forwards `r3` to
`0x0c09c`. `z_cstart` later passes the preserved pointer in `r2` to
`arm_thread_context_switch_trampoline` at `0xc128`; that trampoline moves it
to `r0` and calls `z_thread_entry` at `0x9ef0`. `z_thread_entry` saves the
candidate pointer in `r5` and reaches `BLX r5` at `0x9f14` after two bounded
helper bodies that do not write `r5`. This establishes a candidate-static
indirect entry flow, not actual startup/thread execution. Under the candidate
path where entry `0x13a08` executes, index 3 selects `[0x1e040,0x1e1b0)`, which
contains row pair `[0x1e158,0x1e160)` = `(0x1892f,0x1e590)`. This conditionally
traces candidate callback `0x1892e` receiving the row, strengthening Rounds
232/245. Runtime callback effects and dispatch of separate operation-table
methods `0x1889e`/`0x18a04` are not established.

At the Round 246/247 checkpoints, the `0x13974` manifest span was 238 bytes;
Round 249 supersedes that span with candidate raw interval
`[0x13974,0x139a4)` (48 bytes; SHA-256
`768d404d7208d21c65c8c66d15a43f70264ead67cc1465b54db5a0e70def5489`). The
image-pinned test and source model now record `handle_fatal_error_halt_and_abort_thread`
as `raw-reconstructed`. The decoded calls at `0x13a12`/`0x13a1c` are outside
this corrected interval and follow its `B.W 0xbee0` at `0x1399c`; they are not
attributed to `0x13974`. The direct `BL 0x1d248` at `0x1398a` reaches the pinned
nonreturning halt wrapper, so later restoration/abort bytes are not established
as executed. Candidate symbol ownership, installed-image identity, runtime
reachability, and hardware behavior remain unproven; this is not a complete
caller census. At the Round 246 checkpoint, candidate entry `0x13a08` had no
separate manifest row and its extent was unresolved. Round 247 pins 16
instructions in `[0x13a08,0x13a34)`, ending in `pop {r3,pc}`, and resolves its
two literal words at `0x13a34`/`0x13a38`; the local code-plus-pool interval is
`[0x13a08,0x13a3c)`, immediately before `zero_ram_region` at `0x13a3c`. This
does not add a source/manifest row or claim every surrounding ownership
boundary is audited. See
`research/source-captures/keyboard-candidate-fatal-halt-entry-extent-round249-2026-12-12.md`,
`research/source-captures/keyboard-candidate-lpadc-range-dispatcher-thread-entry-round246-2026-12-12.md`,
`research/source-captures/keyboard-candidate-thread-entry-local-bounds-round247-2026-12-12.md`,
`tests/test_fatal_halt_entry_extent_round249.py`, and
`tests/test_lpadc_range_dispatcher_thread_entry_round246.py`.

The candidate entry at `0x13a08` also directly calls `z_init_static_threads` at
`0x13a20`; this is the static call-site evidence that supersedes the older
no-direct-reference finding, not proof that the entry or initializer executes.

### Round 248 — static-thread initializer extent and candidate caller

`z_init_static_threads` at `0x13d24` is now recorded as 152 bytes, ending at
`0x13dbc`, rather than the prior overlapping 188-byte span. On the pinned image,
its reachable instructions extend through the loop branch at `0x13dac`; the
`0x13dae` NOP is alignment, and the exact literal loads use words at `0x13db0`
(`0x1e620`), `0x13db4` (`0x1e680`), and `0x13db8` (`0x1d6df`). The next
catalog row at `0x13dbc` contains `ldr r0,[pc,#0]; bx lr` and a literal at
`0x13dc0` equal to `0x03050000`; the next entry begins at `0x13dc4`. This
corrects the source/manifest extent only; it does not prove the adjacent leaf's
runtime use or hardware behavior.

The Round 246/247 candidate entry `0x13a08` contains a direct `BL 0x13d24` at
`0x13a20`. This supersedes the 2026-11-28 Ghidra-seeded “no direct references”
checkpoint for this one static candidate call path. The broader thread setup
flow remains conditional and runtime invocation is not observed. The older
Round 26 and Round 2026-11-28 notes now label their no-caller result as
historical.

Evidence/test:
`research/source-captures/keyboard-candidate-z-init-static-threads-extent-round248-2026-12-12.md`,
`tests/test_static_thread_initializer_extent_round248.py`, and
`tests/test_lpadc_range_dispatcher_thread_entry_round246.py`.

Verification:

- Focused extent and caller regressions: **4 passed**.
- Final serial `python3 -m unittest discover -s tests`: **381 tests run, 0 failed**.
- Progress: **1,033/1,033** named definitions; 15/38 historically live-confirmed
  commands; 259,584/262,144 readable flash bytes; 0/10 write-class operations.
  Treemap: **21 modules**.
- `git diff --check` and `git diff --cached --check`: passed.
- Fetched origin; `feature/keyboard-firmware` at HEAD
  `92ea77d3b810c6bd2500c7a213453a7880e88ddd`, ahead/behind **0/0**.
- No Rust inputs changed; latest Rust gates remain Round 238 (`kb-core`
  120/120, clippy with warnings denied, Cortex-M33 release build and ELF checks).

Offline candidate-static only. No USB/HID access, device reset, write, erase,
flash, or parity operation occurred. No staging, commit, or push; mixed
staged/unstaged/untracked work was preserved. Separate approval is still
required before any device write or flash.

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

## Candidate descriptor walker and interface callbacks (Round 266; 2026-12-13)

The hash-pinned candidate walker at `[0xab78,0xad34)` contains a conditional
indirect callback at `0xac1c`; the two interface rows point to bounded callback
entries at `0x17cee` (CDC interface/IAD/Union fields) and `0x18780` (HID
interface number and endpoint count). Under the modeled candidate template walk,
the three alt-zero interface ordinals are 0/1/2 and the first-fit endpoint
addresses are `0x81`, `0x82`, `0x01`, `0x83`, `0x02`. This is a conditional
candidate-static reconstruction only. Startup copy and callback execution,
final RAM descriptor bytes, emitted configuration, live enumeration, and
host-visible endpoint/report-ID mapping remain unverified. The candidate's
initial `wTotalLength`/interface count and HID report-descriptor length are zero;
the reconstruction does not establish their live values. See
`research/source-captures/keyboard-candidate-usb-descriptor-callback-rebuild-round266-2026-12-13.md`
and `tests/test_usb_descriptor_callback_rebuild_round266.py`.

Round 267 traces the conditional candidate order: phase 3 calls gated
initializer `0xa9a4`/walker `0xab78` before phase 4 invokes `0x9670`/
`usb_enable`, followed by the `HID_0` descriptor-registration callback `0x7e7c`.
It also establishes candidate-static same-object dataflow: on a complete walk,
`0xab78` returns descriptor base `0x200016c8`; `0xa9a4` forwards that pointer to
`0xa978`, which stores it at context `0x20007370+0x24`; `usb_enable` later loads
that field and reads descriptor offsets `+1` and `+7` for its type/EP0-MPS gate.
The walker and `usb_enable` also use the same candidate RAM interface-row range
`[0x200017ac,0x200017f4)`: the walker updates endpoint-pair address bytes at
pair `+4`, while `usb_enable` iterates the two `0x24`-byte rows and forwards
each pair's callback and address to `usb_dc_ep_set_callback` (`0xd918`). The
setter conditionally stores the callback in its indexed endpoint slot. These
are static pointer, field, and call-argument links—not proof that startup copy,
walker, callbacks, or USB setup execute. They also do not establish that the
configuration descriptor is emitted, that the host enumerates the device, or
what endpoint/report mapping is visible. Remaining USB gaps include actual
configuration-descriptor capture/delivery, USB controller integration in Rust,
host receipt of keyboard/media reports, and live endpoint/report-ID mapping. See
`research/source-captures/keyboard-candidate-usb-phase-order-round267-2026-12-13.md`
and `tests/test_usb_phase_order_candidate_round267.py`.
No hardware access or device operation occurred in this round; separate approval
is still required for any USB/HID access, reset, write, erase, or flash.

### Round 278: trace the candidate EP0 configuration-descriptor response path

The candidate-static trace now reaches from the conditionally installed request
handler to a selected controller endpoint-write method. Phase-3 wrapper
`0xa9a4` calls the descriptor walker and, on nonzero return, installer `0xa978`
stores the descriptor pointer and Thumb handler `0xa541` at context
`0x20007370+0x24/+0x28`, plus interface hook `0xa285` at `+0x18`. The EP0
callback `0xa884` reads an 8-byte setup packet and calls dispatcher `0xa394`;
for modeled `bmRequestType=0x80`, the dispatcher selects context `+0x28` and
handler `0xa540`. That handler can scan descriptor type 2/index 0, publish its
pointer and candidate `wTotalLength`, and return through the callback's
`wLength` clamp to `0xa824` → `0x17c4c` → `0xd77c` → operation-table slot
`0x22348` / Thumb entry `0x1b336`. Under the conditional Round 266 complete-walk
interface-row model, the interface hook does not select a callback for modeled
configuration `wIndex=0`; the Round 266 candidate length of 107 is conditional
on the descriptor walk and rewrite.

This is a bounded, image-pinned static control/dataflow chain—not a captured
setup transaction or proof of startup copy, callback invocation, controller
acceptance/completion, host receipt, live descriptor bytes, or enumeration. The
installed candidate's exact runtime state remains unobserved. Keep the Rust USB
transport unwired pending exact-part and board evidence. Next offline step is to
trace candidate `0x1b240` through endpoint priming/completion and validate any
IP3511 source correspondence against LPC5526-specific definitions. Full spans,
hashes, and caveats are recorded in
`research/source-captures/keyboard-candidate-usb-ep0-configuration-response-round278-2026-12-13.md`
with regression `tests/test_usb_ep0_configuration_response_round278.py`.
No hardware access or device operation occurred; separate approval remains
required for USB/HID access, reset, write, erase, or flash.

### Round 279: characterize candidate endpoint priming/completion and USB1 high-speed device selection

The Round 278 chain now continues statically past `0x1b336`: that method stores
buffer/length into the endpoint-state record and branches to transaction
`0x1b240`. Internal row 1 (EP0-IN) satisfies the candidate's control test
(`index>>1 == 0`) and tail-branches to `0x1b15c`, which clamps the chunk to
`maxPacketSize`, range-tests `actualBuffer` against `DATABUFSTART` read through
`[[context+0x160]+12]`, and calls endpoint-prime `0x1afc0`. `0x1afc0` sets the
transferring bit, accumulates `transferPrimedLength`, and writes an ACTIVE
command word (`0x80000000`) to `[[context+0x164] | index<<3 | odd<<2]`; the speed
byte at `context+0x16b` selects `length<<11` (nonzero/HS form) versus
`length<<16` (zero/FS form). Completion `0x1b37c` clears the same list entries
to `0x40000000`, toggles `EPINUSE`/`EPSKIP`, and writes `INTSTAT` at
`[base+0x20]` via the same pointer fields.

The mode-6 initializer stores `0x40094000` at global context `+0x2cc` with
speed byte 1 at `+0x2d7`; `usb_dc_attach` passes context `base+0x16c`, so the
method's `+0x160/+0x164/+0x16b` accesses resolve to those mode-6 fields.
Exact-part LPC5526 headers identify this as `USBHSD_BASE_NS` / USB1 (IRQ 47);
the NXP LPC55S2x/LPC552x data sheet describes USB1's high-speed host/device
interface and USB1 device controller (§7.23.2.1). Mode 4 instead stores
`0x40084000` (`USB0_BASE_NS`, full-speed USB0 device, IRQ 28). The mode-6 base
therefore positively correlates with a USB1 high-speed **device** controller.
This is a device-controller path, not a host-only block. Register offsets coincide, but
field definitions differ: USB0 `DATABUFSTART` mask is `0xFFC00000` and USBHSD's
is `0xFFFFFFFF`; USB0 `EPLISTSTART` uses combined mask `0xFFFFFF00`, while
USBHSD splits that same mask into programmable/fixed portions `0x000FFF00` and
`0xFFF00000`. Candidate 4 MiB range-check logic alone does not show a register
mismatch. Startup execution and exact register-level compatibility remain unverified.

This remains candidate-static scheduling evidence—not controller acceptance,
interrupt completion, bus delivery, host receipt, or enumeration. Round 280 later
bounds the mode-6 default-state path without resolving the effective register
value or writer census; see the following section for the current offline next
action. Full spans, hashes, and caveats are recorded in `research/source-captures/keyboard-candidate-usbhsd-endpoint-prime-completion-round279-2026-12-13.md`
with regression `tests/test_usbhsd_endpoint_prime_completion_round279.py`.
No hardware access or device operation occurred; separate approval remains
required for USB/HID access, reset, write, erase, or flash.

### Round 280: bound the candidate mode-6 DATABUFSTART initialization path

The mode-6 initializer at `0x10aa0` selects `USBHSD_BASE_NS` (`0x40094000`),
sets speed byte `context+0x16b` to 1, then calls default-state routine `0x1b0da`.
In the exact LPC5526 `PERI_USBHSD.h`, `DATABUFSTART` is at offset `0x0c`.
Within `0x1b0da`, `CBZ` at `0x1b120` reaches the sole store to `[controllerBase+0x0c]`
at `0x1b158` only when speed is zero. On the nonzero-speed path, `0x1b122`
loads `[controllerBase+0x0c]` into `r3`; `movs r3,#0` at `0x1b124` replaces
that value before common register stores. This bounded routine does not
program `DATABUFSTART` for the
mode-6 speed value. A second decoded direct callsite is at `0x1b922`. The later
buffer selector `0x1b15c` reads `[controllerBase+0x0c]` at `0x1b1ae` for its
4 MiB software-window check.

This does not resolve the effective USBHSD register value, other direct or
computed/indirect writers, second-call reachability, startup execution, or
controller/bus/host behavior. The whole-image forced-Thumb call listing is a
bounded decoding screen, not a complete caller census. Rust USB transport
remains unwired. Evidence capture:
`research/source-captures/keyboard-candidate-usbhsd-databufstart-default-state-round280-2026-12-13.md`;
regression: `tests/test_usbhsd_databufstart_default_state_round280.py`.

Round 281 traces the `0x1b922` dispatch condition: non-null context plus selector `r1=14` reaches block `0x1b902`, which calls `0x1b0da` with the same context after six encoded-pair helper calls. See the Round 281 section below. The effective register value and full writer census remain unresolved. Physical scan mapping, effective ADC0 FIFO0 routing, protected-tail recovery, complete USB delivery, and authorized on-device parity remain open. No hardware access or device operation occurred; separate approval remains required for USB/HID access, reset, write, erase, or flash.

### Round 281: trace the candidate control dispatch to the second default-state call

The manifest-declared span `[0x1b590,0x1b92c)` is 924 bytes but ends two bytes into the 32-bit `BEQ.W` at `0x1b92a`; selector 15 targets `0x1b928`, and that branch ends at `0x1b92e`. Treat this as a manifest range, not a complete decoded-function boundary. For non-null `r0`, the code reads `[r0+0x15c]` into `r3` at `0x1b59a` before the selector guard; `r1` remains unchanged. The unsigned range guard sends `r1>20` to status-1 exit `0x1b5e8`. The 21-entry `TBH` at `0x1b5a2` maps selector 14 uniquely to `0x1b902`; that block iterates indices 0 through 5, passing each high-bit-set byte (`0x80+i`) and low byte (`i`) with the same context pointer to helper `0x1b522`, then calls `USB_DeviceLpc3511IpSetDefaultState` (`0x1b0da`) at `0x1b922` with that context. In-range selectors 9, 11, 12, 13, 16, 17, and 18 also target status-1 exit `0x1b5e8`; selector 15 conditionally branches there when `r2==0`. Candidate method-table word `0x22354` points to `0x1b590`, but table selection, invocation, selector provenance, and context identity are not established.

A bounded forced-Thumb screen of manifest-owned direct word stores at immediate offset `+0x0c`, paired only with an earlier same-register `LDR [context,#352]`, found one candidate pair: `0x1b11c` → `0x1b158` in `USB_DeviceLpc3511IpSetDefaultState`. Exact word scans found no literal `0x4009400c` or `0x4008400c`. These are narrow instruction-form screens, not an exhaustive direct/computed/indirect writer census. The speed byte at `context+0x16b` on the second call and the effective USBHSD `DATABUFSTART` value remain unresolved. See `research/source-captures/keyboard-candidate-usbhsd-control-dispatch-round281-2026-12-13.md` and `tests/test_usbhsd_control_dispatch_round281.py`.

Round 281 resolved the Round 280 dispatch-condition question only. Round 282 below traces a conditional method-table consumer/call setup and one candidate tag-`0x10` producer path, without proving runtime execution or successful enqueue. Round 283 below extends the `DATABUFSTART` screen but does not complete the direct/computed/indirect writer census. The effective register value, mode-6 context `+0x164` provenance, and candidate interrupt routing/firing remain unresolved. Next offline action: trace producers of mode-6 context `+0x164`, expand computed/indirect store paths and relevant initialization callers, and audit selected manifest gaps; keep Rust USB transport unwired. Hardware operations remain gated by separate approval.

### Round 282: trace candidate tag-`0x10` producer and method-table consumers

On the pinned candidate image, bounded `usb_dc_attach` code stores table base `0x22340` at global `0x200049b8+0x0c`, calls the mode-6 initializer with output pointer `global+8`, and—if initialization succeeds—indirectly calls slot `+0x14` at `0xd488` with `r0=[global+8]` (the initialized state pointer), `r1=0`, and `r2=0`. The worker `usb_mcux_thread_main` has a second bounded indirect call at `0xd2d6`: when its copied queue-record byte is `0x10`, the call setup is `r0=[context+8]`, `r1=14`, `r2=0`, and target table slot `0x22354` (`0x0001b591`, Thumb pointer to `0x1b590`). This is not a whole-image consumer census and does not establish either call executing.

The worker uses candidate queue address `0x20001620`; its nonempty `k_msgq_get` path copies a 12-byte item, and the worker reads item byte 8 at `[sp+20]` without testing the helper's return. In a gated path within the locally labeled manifest extent `USB_DeviceLpc3511IpIsrFunction` (`[0x1b956,0x1bcf0)`), candidate code writes eight zero bytes followed by halfword `0x10` at record offset 8 and calls notification wrapper `0xd984` with the stack-record pointer. That wrapper uses the same queue address, passes zero timeout words to `z_impl_k_msgq_put`, and returns zero without propagating the queue-put result. The queue helper has an available-space copy path and a full-count immediate error path; the producer stores do not establish record bytes 10–11, although the queue copy length is 12. This is candidate-static dataflow only: successful enqueue, the producer's IRQ routing/firing, worker scheduling/execution, live context/table values, method invocation, and NXP source identity for the local function label remain unverified.

Full spans, hashes, branch details, and caveats are in `research/source-captures/keyboard-candidate-usbhsd-control-method-consumer-round282-2026-12-13.md`; regression: `tests/test_usbhsd_control_method_consumer_round282.py`. Effective `DATABUFSTART`, other direct/computed/indirect writers, physical scan mapping, ADC0 FIFO0 routing, protected-tail recovery, USB delivery, and authorized on-device parity remain open. No hardware access or device operation occurred; separate approval remains required for USB/HID access, reset, write, erase, or flash.

### Round 283: extend the candidate USBHSD `DATABUFSTART` writer screen

On the pinned candidate image, a forced-Thumb `STR`-family immediate-offset-`#12` screen over 1,035 positive-size manifest intervals finds 87 hits; six fall in selected USB glue/controller ranges: `0xd45e`, `0xd532`, `0xd542`, `0x1afe0`, `0x1b0f6`, and `0x1b158`. Bounded traces identify the USB glue/endpoint-configuration stores as context or endpoint-state fields, and show `0x1b158` on the zero-speed path. The mode-6 initializer sets USBHSD base `0x40094000` and speed 1 but does not initialize context `+0x164`; `0x1b0f6` stores through that separate pointer, so its target and any alias remain unresolved. The selected direct callers of indexed helper `0x1ac06` use `INPUTMUX_NS`; one selected manifest-gap method uses `STRD` for endpoint-state records. These bounded results do not rule out alternate instruction forms, computed/indirect writes, other manifest gaps, or runtime state. The effective USBHSD `DATABUFSTART` value and complete writer census remain unknown. See `research/source-captures/keyboard-candidate-usbhsd-databufstart-writer-screen-round283-2026-12-13.md` and `tests/test_usbhsd_databufstart_writer_census_round283.py`. No runtime behavior or hardware parity is established; separate approval remains required for device write/flash.

### Round 269: bounded candidate secure INPUTMUX alias constant screen

The exact LPC5526 header defines secure `INPUTMUX_BASE=0x50006000` and
non-secure `INPUTMUX_BASE_NS=0x40006000`; exact-part `DMA0_REQ_ENA_SET` is at
offset `0x748`. In the pinned candidate image, an all-byte-offset scan found no
exact words for secure base/request addresses `0x50006000`, `0x50006740`,
`0x50006744`, or `0x50006748`. A forced-Thumb full-image listing produced no
PC-relative literal load into `0x50000000..0x5000ffff`, no `MOVW` immediate
equal to screened address components `0x5000`, `0x6000`, `0x6740`, `0x6744`,
or `0x6748`, and zero `MOVT` decodings (158 `MOVW` decodings). This screens only
those encoded forms. Register arithmetic, OR/ADD construction, split or
aliased constants, dynamic pointers, indirect stores/calls, and alternate
instruction boundaries remain open; the scan is not a writer census and does
not establish whether the secure alias or request-enable bit 21 is used. See
`research/source-captures/keyboard-candidate-secure-inputmux-alias-literal-screen-round269-2026-12-13.md`
and `tests/test_inputmux_secure_alias_screen_round269.py`.

### Round 270: bound the candidate direct indexed-helper calls

A forced-Thumb full-image listing decodes six direct `BL` calls to helper
`0x1ac06`. For those six calls only, the fixed non-secure-base sites and the
bounded output-channel site address below `INPUTMUX.DMA0_REQ_ENA_SET` at
`0x40006748`. Two dynamic `dma_mcux_lpc_configure` calls have address bounds
that cross that register. The helper masks its stored payload to bits 0..19,
so it cannot set request-enable bit 21 even if its computed address overlaps
that register. This does not prove the helper is invoked, rule out other direct
writers or indirect paths, or establish whether the candidate route is enabled.
See
`research/source-captures/keyboard-candidate-direct-inputmux-helper-writer-bounds-round270-2026-12-13.md`
and `tests/test_inputmux_direct_writer_bounds_round270.py`.
No hardware access or device operation occurred; separate approval remains
required for any USB/HID access, reset, write, erase, or flash.

### Round 271: distinguish direct DMA0 enable-set bit 1 from request-enable

Candidate span `[0x31e0,0x3260)` contains a direct `STR` at `0x31fa`: the base
literal at `0x3264` is `DMA0_BASE_NS` (`0x40082000`), and the code reads
`ENABLESET` at `+0x20`, ORs bit 1, and stores it back. The exact LPC5526 header
defines `ENABLESET` as the per-channel enable bitmap (bit n selects channel n).
This candidate store is not `DMA0.ENABLESET` bit 21 and is not
`INPUTMUX.DMA0_REQ_ENA_SET` at `0x40006748`. The same function separately passes
`INPUTMUX_BASE_NS` to the indexed helper for `DMA0_ITRIG_INMUX[1]` at `+0xe4`.

Round 271 also pins the literal/data interval `[0x63a4,0x63cc)` inside the
KSCAN/SCTIMER catalog extent. The final code branch at `0x63a2` returns to
`0x61d8`; direct branch/call targets in the preceding bounded code do not enter
the interval. PC-relative loads resolve its words, including the `0x40006000`
INPUTMUX base and `0x200063e4`/`0x200063e0` pointer values. Forced-Thumb
`STR`-looking decodings of those pool bytes are not evidence of stores on the
bounded direct/fall-through paths; indirect entry into the interval remains
unaudited.
Actual stores at `0x6370`/`0x637e` use the latter pointer values; their object
ownership remains unassigned.

The candidate request-enable bit-21 route remains unresolved. This bounded
evidence does not exclude other direct stores through dynamic/computed bases,
indirect helpers, or callback paths, and does not prove runtime execution. See
`research/source-captures/keyboard-candidate-dma0-enableset-store-and-sctimer-literal-pool-round271-2026-12-13.md`
and `tests/test_inputmux_direct_dma0_enable_and_sctimer_pool_round271.py`.
Focused regression passed 3/3; final serial Python suite passed 450/450.
Generated progress remains 1,038/1,038 named definitions with 21 treemap
modules.
No hardware or device operation occurred; separate approval remains required
for USB/HID access, reset, write, erase, or flash.

### Round 272: trace candidate DMA channel CFG and common ENABLESET updates

Candidate bytes in `dma_mcux_lpc_configure` show a packed halfword field split
into a 7-bit channel for `CHANNEL[channel].CFG` and group/index fields for
`COMMON[group].ENABLESET`. For a valid DMA0 channel 0–22, the store at `0xdd24`
ORs `CFG.HWTRIGEN` bit 1 and the store at `0xdd46` ORs the corresponding common
`ENABLESET` bit. A separate guarded store at `0xde52` ORs `CFG.PERIPHREQEN` bit
0 using a dynamic unsigned-byte channel index. The bounded sequence does not
establish all upstream range checks or object provenance. Separate helper calls
at `0xdd52`/`0xdd64` use INPUTMUX base `0x40006000`, but neither the effective
destination nor a write to `INPUTMUX.DMA0_REQ_ENA_SET` bit 21 is established.
Candidate function invocation and effective ADC0 FIFO0 routing remain
unresolved; stores at `0xdc4e`/`0xdd08` and other computed/indirect paths remain
open. See
`research/source-captures/keyboard-candidate-dma-channel-config-hwtrig-enableset-round272-2026-12-13.md`
and `tests/test_dma_dynamic_channel_enable_set_round272.py`.
Focused regression passed 2/2; final serial Python suite passed 452/452.
No USB/HID or hardware operation occurred; separate approval remains required
for access, reset, write, erase, or flash.

### Round 274: five bounded halfword-indexed scaled stores

Five selected candidate stores in `DMA_Init`, `DMA_Deinit`,
`enable_clock_bit_and_reset_peripheral_by_index`, `FLEXCOMM_Init`, and
`enable_clock_reset_peripheral_and_configure_descriptor_by_region` load a
halfword, derive an index with `LSRS #8`, add `0x88` or `0x90`, and store through
`0x40000000 + 4*index`. The full conservative address ranges are
`0x40000220..0x4000061c` for `+0x88` and `0x40000240..0x4000063c` for `+0x90`,
which do not include `INPUTMUX.DMA0_REQ_ENA_SET` at `0x40006748`. This only clears
these five instruction sequences; it does not establish table values, function
execution, the full computed/indirect writer set, or ADC0 FIFO0 routing. See
`research/source-captures/keyboard-candidate-syscon-dynamic-writer-bounds-round274-2026-12-13.md`
and `tests/test_syscon_dynamic_writer_bounds_round274.py`.
Focused regression passed 2/2; final serial Python suite passed 458/458.
Generated progress remains 1,038/1,038 named definitions, 15/38 historically
live-confirmed normal commands, 259,584/262,144 readable flash bytes, 0/10
write-class operations; treemap 21 modules. Progress JSON validation and
`git diff --check` passed. No hardware/device operation occurred; separate
approval remains required for USB/HID access, reset, write, erase, or flash.

### Candidate EXT_POWER lookup entries in the prior DMA lookup gap (Round 275; static only)

The direct `device_get_binding` sites at `0x81e6` and `0x823e` lie in the
manifest gap `[0x81b2,0x827c)`. Bounded candidate spans `[0x81d8,0x822a)` and
`[0x8230,0x826a)` each load the literal `0x000237f2`, whose string is
`EXT_POWER`; neither call supplies the DMA registry object's
`dma-controller@82000` name. Exact-word screening finds candidate Thumb-tagged
values `0x8231`/`0x81d9` at `0x20a08`/`0x20a0c`, but does not establish table
ownership, registration, selection, or invocation. The local wrappers inspect
an entry `r0`-relative word at `+4` and call helpers `0x16c70`, `0x16c7e`, or
`0x16c8c` on selected paths; the saved entry `r2`/`r3` values are not read again
within the bounded bodies, so intended ABI/caller values remain unresolved.
This closes only these two direct lookup leads as non-DMA name arguments. It
does not exclude indirect/computed lookups, dispatch, or DMA object routes
elsewhere, and does not resolve the object `0x1e218` to API dispatcher `0x1858`
or configure slot `0xdae4` edge. Candidate ADC0 FIFO0 request-enable routing
remains open. See
`research/source-captures/keyboard-candidate-ext-power-lookup-gap-round275-2026-12-13.md`
and `tests/test_dma_ext_power_lookup_gap_round275.py`.

### Round 276: exact DMA registry name-pointer occurrence screen

An every-byte-offset scan of the pinned candidate image finds little-endian word `0x23aff` only at `0x1e218`, the DMA registry record's name field; the NUL-terminated bytes `dma-controller@82000` occur only at `0x23aff`. The odd low bit is part of this string address, not a Thumb-code tag. This excludes only additional exact stored-word copies in the image. It does not rule out arithmetic/PC-relative pointer construction, dynamic strings or arguments, indirect lookup, or runtime generation, and it does not show whether the registry object is looked up or dispatched. The DMA-object-to-dispatcher edge and effective ADC0 FIFO0 request-enable path remain unresolved. See `research/source-captures/keyboard-candidate-dma-name-pointer-occurrences-round276-2026-12-13.md` and `tests/test_dma_name_pointer_occurrences_round276.py`.
