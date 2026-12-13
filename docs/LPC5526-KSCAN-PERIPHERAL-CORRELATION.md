# LPC5526 kscan peripheral correlation

**Purpose:** compare the physically identified `LPC5526JBD100` against the candidate firmware's statically reconstructed ADC/DMA path before implementing any board-facing scanner. This is an offline source/header comparison; it is not proof that the candidate's ADC task ran on the keyboard, that its channels map to physical keys, or that any register sequence is safe to execute.

## Evidence sources and confidence boundaries

| Claim | Evidence | Status |
|---|---|---|
| Physical part is `LPC5526JBD100` | Chip marking on the supplied board photo; corroborated by live bootloader flash size and official NXP part data; see `HARDWARE-SOFTWARE-MAP.md` §2.1 | Confirmed physical identification |
| Candidate bytes are present in the readable flash prefix | The 153,296-byte candidate equals backup range `[0,153296)` byte-for-byte; the full readable backup and its hash are recorded in `HARDWARE-SOFTWARE-MAP.md` §7 | Confirmed byte identity for readable prefix; not authentication or proof of runtime execution |
| Candidate LPADC FIFO register path matches LPC5526 layout | Candidate reads `ADC0+0xE0` and `ADC0+0x300`, writes watermark value `2` to `+0xE0`, and sets bit 0 at `+0x1C`; exact-part `PERI_ADC.h` identifies FCTRL0/FCOUNT/FWMARK, RESFIFO0 and DE.FWMDE0 at those offsets | Strong register/field correspondence from static code and exact-part header; no runtime proof |
| Exact-part NXP pack contains LPADC, DMA, SCT, IOCON | Official `NXP.LPC5526_DFP.26.06.00.pack`, locally unpacked; `LPC5526_features.h` and CMSIS peripheral headers | Confirmed target silicon support |
| Candidate selector and exact-part DMA request number | Candidate writes DMA0 `ENABLESET` bit 21 and passes channel index 21 to `DMA_CreateHandle`; exact-part `fsl_inputmux_connections.h` defines `kINPUTMUX_Adc0FIFO0ToDmac0Ch21RequestEna` as request-enable bit 21. | Static register/enum correspondence only. `DMA0.ENABLESET` (`DMA0+0x20`) is distinct from `INPUTMUX.DMA0_REQ_ENA_SET` (`INPUTMUX+0x748`); no candidate write to the latter bit is established. The candidate `DMA_Init` path at `0x1007c` enables the DMA0 clock gate, resets DMA0, sets `DMA0.SRAMBASE`, and enables `DMA0.CTRL`. Other candidate routing code remains unverified |
| Physical sensor-to-ADC pin/channel/key mapping | No schematic, verified PCB net tracing, or live input-sample capture ties any LPADC input to a key | Unknown; do not assign channels or configure pins by guess |

## Exact-part SDK findings

All points below are read from NXP's own device-specific files in the pack, not inferred from an LPC55S69 reference project:

- `LPC5526_features.h` reports `FSL_FEATURE_SOC_LPADC_COUNT = 1`, `FSL_FEATURE_SOC_DMA_COUNT = 2`, and `FSL_FEATURE_SOC_SCT_COUNT = 1`.
- LPADC feature macros report two result FIFOs, B-side channels present, 15 command slots, and the LPADC feature set for this part. The CMSIS `ADC_Type` layout places `RESFIFO[0]` at offset `0x300` and `RESFIFO[1]` at `0x304`.
- `LPC5526_COMMON.h` defines non-secure `ADC0_BASE = 0x400A0000`, `DMA0_BASE = 0x40082000`, `DMA1_BASE = 0x400A7000`, and `SCT0_BASE = 0x40085000`.
- The exact-part `fsl_dma.h` maps ADC0 FIFO0 and FIFO1 to DMA request sources 21 and 22. Its DMA descriptor is four 32-bit words: transfer config, source end address, destination end address, and next-descriptor pointer. `PERI_DMA.h` specifies 23 DMA channels.
- The official LPADC, DMA, and SCTimer driver sources each pass a host-side compiler syntax check targeting Cortex-M33 with `CPU_LPC5526JBD100` and the exact pack headers. This confirms the vendor's driver interfaces are available for the identified part; it does **not** establish hardware operation or justify copying those C drivers into the Rust implementation.

## Candidate-to-target comparison

The installed readable image prefix is now byte-identical to the pinned public candidate, and the candidate's ADC0 FIFO register path has more than an address-only match. Candidate routines at `0x1fa4`/`0x2ee4` poll `ADC0+0xE0`, read `ADC0+0x300`, write `0x00020000` to `+0xE0`, and enable bit 0 at `+0x1C`. In the LPC5526 exact-part header, those are `FCTRL[0]`/`FCOUNT`, `RESFIFO[0]`, watermark level 2, and FIFO0 DMA enable. The pinned disassembly and header comparison are recorded in `research/source-captures/keyboard-candidate-lpadc-dma-exact-part-crosscheck-2026-12-11.md`.

The 72-transfer candidate path at `0x1fa4` calls the descriptor builder at `0x1a50`, which creates two linked four-word descriptors. Its transfer configurations decode to 69 plus 3 32-bit transfers, fixed source increment 0, and destination increment 1; the source is `0x400A0300` and the destination begins at `0x20005430`. These descriptor fields and the target's four-word descriptor shape correspond to the exact-part DMA API.

The candidate also uses DMA0 base `0x40082000`, enables DMA common bit 21, and passes selector 21 to its setup helper. The exact-part SDK assigns request source 21 to ADC0 FIFO0 (and 22 to FIFO1). Round 252 corrects an earlier misread of the `DMA_Init` table: with DMA0 base, `DMA_GetInstance` returns index 0; the literal at `0x100bc` points to table `0x22a20`, whose first halfword is `0x14`. The raw code therefore writes `1 << 20` to `SYSCON.AHBCLKCTRLSET[0]` at `0x40000220`, matching the exact-part DMA0 clock-enable bit. It then resets DMA0 using reset word `0x14`, writes candidate descriptor-table base `0x20001c00` to `DMA0.SRAMBASE` at base `+8`, and sets `DMA0.CTRL.ENABLE` at base `+0`. This bounded initialization path does not configure `INPUTMUX.DMA0_REQ_ENA_SET`; it also does not establish what other candidate functions or runtime data configure. Round 252's image-pinned test/capture documents the correction. The exact-part `INPUTMUX` has base `0x40006000`, `DMA0_REQ_ENA` at `+0x740`, and `DMA0_REQ_ENA_SET` at `+0x748`; `kINPUTMUX_Adc0FIFO0ToDmac0Ch21RequestEna` selects request-enable bit 21. The candidate's separate generic `INPUTMUX` calls and runtime route records remain under audit. This does not prove the candidate actually executes or establish the effective ADC0 FIFO0 request route. Separate candidate paths remain: the candidate also has a generic INPUTMUX store helper, a statically traced SCT input setup (`SCT0_INMUX[1]=16`, `[2]=13` in the `0x6154` tail target), a PINTSEL path, and dynamic DMA trigger-routing code. Round 210 decodes the separate call at `0x3210`: literal `0x0e000013` packs offset `0xe0` and selector 19, yielding candidate-static `DMA0_ITRIG_INMUX[1]=SCT0 DMA request 0`. This trigger-input selection is not the separate `DMA0_REQ_ENA_SET` write at `INPUTMUX+0x748` and does not establish ADC0 FIFO0 request-enable bit 21. A bounded disassembly of the cataloged function at `0xdae4` (`dma_mcux_lpc_configure`, manifest extent 952 bytes) shows two calls to the generic helper `0x1ac06`, both with base `0x40006000`; their indexes and encoded values come from runtime configuration/context. The helper's high 12 encoded bits determine the register byte offset and its low 20 bits the stored payload. Without tracing those configuration records, these calls do not identify the target register or value. The exact part separates `DMA0_ITRIG_INMUX[]` at `INPUTMUX+0xe0` from `DMA0_REQ_ENA_SET` at `+0x748`; only the latter enables the ADC0 FIFO0 request mapping named by `kINPUTMUX_Adc0FIFO0ToDmac0Ch21RequestEna` (bit 21). No evidence in this pass shows a write to `+0x748` or request-enable bit 21. The effective register offsets remain unknown. The helper stores only payload bits 0–19, so neither `0xdd52` nor `0xdd64` can set ADC0 FIFO0 request-enable bit 21 even if its destination is `INPUTMUX+0x748`. A whole-image raw little-endian scan found no absolute `0x40006740` or `0x40006748` literal; the five `0x40006000` occurrences and the `0xd9e4` false lead are detailed in the [candidate trace](../research/source-captures/keyboard-candidate-lpadc-dma-exact-part-crosscheck-2026-12-11.md). No absolute-literal result excludes computed addresses or other write paths. The effective route remains unresolved. The earlier reading of call `0x3210` as a write of `0x000e1300` to `SCT0_INMUX[1]` is superseded by the raw-literal correction above; it targets `DMA0_ITRIG_INMUX[1]` instead. These are static discrepancies/partial correspondences, not proof of runtime failure or physical wiring. **The effective request route remains unresolved; do not copy unexplained writes into replacement firmware.**

Round 268 further bounds the candidate register setup. In `[0x1fa4,0x2062)`, the code enables ADC0 `DE.FWMDE0`, calls the DMA transfer helper with count 72 and destination `0x20005430`, then calls `0x15e2c` with `(ADC0,1,0,0)`. That helper selects `TCTRL[6]`; `LPADC_SetConvTriggerConfig` writes `0x01000001` at ADC0 `+0xb8` (CMD1, `HTEN=1`). This trigger-control write, the ADC FIFO-DMA-enable bit, DMA channel 21 enable, and INPUTMUX request-enable bit 21 are separate register layers. The bounded caller/helper analysis still does not establish an `INPUTMUX.DMA0_REQ_ENA_SET` write. See `research/source-captures/keyboard-candidate-lpadc-trigger-register-and-dma-request-boundary-round268-2026-12-13.md` and `tests/test_lpadc_dma_trigger_request_boundary_round268.py`.

The byte match and static register correspondence do not prove that this path executes at runtime or that any command/channel selects a particular physical sensor. Board pin mux, analog channel selection, scan timing, trigger polarity, calibration, and the eight-by-nine software-slot to physical-key mapping remain unknown. The protected flash tail is also outside the backup.

Round 204 further bounds candidate command selection: `0x2368` uses command
slots 1–3 with records `0x20000990`, `0x200009b4`, and `0x200009d8` only when
its second argument is 9; its other branch uses slot 1 with record
`0x200009fc`. Fixed setup sites `0x1fa4` and `0x245c` use the first three
records. The candidate setter reads a word at record `+4`, the exact-part SDK
`channelNumber` offset, but the record values/producers and physical input
mapping are not known. This narrows software call-site behavior only; it does
not identify physical LPADC channels or prove runtime execution. See
`research/source-captures/keyboard-candidate-lpadc-command-records-round204-2026-12-11.md`.

Round 205 finds additional command-record consumers: sample reader `0x2ee4`
passes slot 1 with `0x200009fc`; scanner setup `0x32a8` passes slots 1–3 from
`0x20000990` with computed pointer offsets 36 and 72. Its bounded caller at
`0xeb14` reaches the setup function on the zero-state-byte branch; caller
`0x2fdc` conditionally calls the sample reader. This does not expose the
records' runtime values or writer set, nor identify physical LPADC channels,
board pins, or sensor order. See
`research/source-captures/keyboard-candidate-lpadc-additional-record-consumers-round205-2026-12-11.md`.

Round 206 locates the four candidate reset-copy templates. Startup calls
`z_data_copy` at `0x149d8`, which copies image bytes beginning at `0x23c3c` into
SRAM `[0x20000000,0x20001900)` on the candidate reset path. The 36-byte
templates at `0x20000990`, `0x200009b4`, `0x200009d8`, and `0x200009fc` have
`+4` words `0`, `2`, `3`, and `0`, respectively. The exact-part SDK field at
that offset is `channelNumber`, which the candidate setter reads. These are
image-derived initial templates only: they do not establish that startup ran
on the physical keyboard, that values remain unchanged before setup, or which
physical analog input, sensor, or key any value denotes. The later writer set,
runtime values, and hardware channel/pin mapping remain open. See
`research/source-captures/keyboard-candidate-lpadc-record-initial-values-round206-2026-12-11.md`
and `tests/test_lpadc_record_initial_values_round206.py`.
That characterization also pins all exact-byte occurrences of the four
little-endian record pointers in the image. This excludes only additional
identical pointer words; it does not detect calculated/aliased pointers or
establish the set of code paths that write the records.

### Separate candidate PINTSEL path (static only)

Candidate entry `0xd140` accepts an unsigned selector value through 64 inclusive and calls the packed writer `0x1ac06` with base `0x40006000`, a slot index in `r1`, and `selector + 0x0c000000` in `r2`. The writer's high-12-bit offset and low-20-bit payload, combined with exact-part `PINTSEL[]` offset `0xc0`, count 8, stride 4, and `INTPIN` mask `0x7f`, correspond to `PINTSEL[slot] = selector` when the runtime slot is 0–7. The new-allocation branch selects among slots 0–7; the existing-map branch loads a runtime table byte whose complete writer/range invariant is not yet audited. No physical port/pin is inferred.

The generated label `configure_sctimer_output_channel` is not treated as validated: this traced path performs the PINTSEL write and then calls `0x10384`. The adjacent `0x1ac14` helper ignores its arguments and writes `0x800` to `SYSCON.AHBCLKCTRLCLR[0]` at `0x40000240`, not to the ADC request-enable register. Static entry reachability, table state, and device behavior remain unknown. Host characterization is in `tests/test_pintsel_inputmux_round199.py`.

### Candidate mapping-table fill/range discrepancy (2026-12-11)

The candidate raw call at `0xd100` passes destination `0x20009c1a`, fill byte `0xff`, and count 64 to the verified byte-fill helper `0x1ded6`, which writes `[destination,destination+count)`. Indexed read paths at `0xd140`, `0xd1c8`, and `0xd1fc` accept selector 64 and use literals resolving to that base. Therefore selector 64 addresses `0x20009c5a`, the first byte beyond this specific 64-byte fill; the `0xd1fc` path compares the mapped byte with `0xff` before using it. This does not prove the byte is otherwise uninitialized, that the candidate has a bug, or that these paths execute. The enclosing boundary for the fill call and complete alias/writer census remain unresolved; no physical pin or runtime claim follows. See `research/source-captures/keyboard-candidate-lpadc-dma-exact-part-crosscheck-2026-12-11.md` for the exact instruction/literal evidence and limitations.

### Round 211: exact INPUTMUX base-literal crosswalk (candidate-static)

The whole-image search found five exact little-endian `0x40006000` words and ten PC-relative loads. Their bounded callers are `[0x31e0,0x3260)`, `[0x6154,0x63cc)`, `[0xd140,0xd1ba)`, `[0xd998,0xd9e2)`, and `[0xdae4,0xde9c)`. The `0x31e0` path selects `DMA0_ITRIG_INMUX[1]`; `0x6154` selects `SCT0_INMUX[1]/[2]`; `0xd140` uses the packed helper with fixed offset `0xc0` and a byte-sized slot index (maximum conservative computed offset `0x4bc`, below `0x748`); `0xd998` passes the base to a helper that ignores it and writes fixed `SYSCON`; and `0xdae4` has two dynamic packed-helper calls whose payload mask cannot set bit 21. The fixed helpers at `0x1abf8` and `0x1ac14` write `SYSCON` addresses `0x40000220` and `0x40000240`, respectively, rather than the passed base.

No exact absolute words for `0x40006740`, `0x40006744`, or `0x40006748` were found. The full-image forced-Thumb pass produced 11 direct `BL` decodings to the three known helpers, all checked inside current manifest extents; this is candidate-static direct-call evidence only. The dynamic `0xdae4` destinations, computed aliases, alternate register bases, and indirect call/write paths remain unresolved; the 226 forced-Thumb `BLX` decodings were not all target-traced. The `DMA0_REQ_ENA_SET`/ADC0 FIFO0 request-enable route is therefore not established. This bounds exact-literal/direct-call evidence only; no runtime or physical mapping conclusion follows. See `tests/test_dma_inputmux_base_literal_audit_round211.py` and `research/source-captures/keyboard-candidate-inputmux-base-literal-audit-round211-2026-12-11.md`.

### Round 212: dynamic configure context guard and first-slot bound (candidate-static)

Candidate object `0x1e218` points to context `0x223d8` and API table `0x223ec`; the image's context `+4`, `+8`, and byte `+13` are zero. In `[0xdae4,0xde9c)`, the conditional path at `0xdc02` checks context `+4`/`+8` before either packed-writer call and returns `-6` through cleanup if either is zero. Therefore, if this entry receives object `0x1e218` and uses its candidate context, the observed zero `+4` field prevents the dynamic mux-write branch. This is conditional static reasoning, not evidence that the entry receives the object or executes.

For a path that passes the nonzero guards, `r1` is initialized to zero before the branch, copied to `sl`, compared against the count byte at context `+13`, and incremented only within the count-guarded loop. Any path reaching the first writer has `sl` in `[0,count-1]`; its runtime value is unresolved. The full forced-Thumb scan yielded no direct `BL` decoding to `0xdae4`, which does not exclude indirect dispatch through the candidate table. This refines the operand-bound evidence but does not resolve the dynamic destinations, computed/indirect writer census, or ADC0 FIFO0 request-enable route. See `research/source-captures/keyboard-candidate-dma-dynamic-context-record-round212-2026-12-11.md` and `tests/test_dma_dynamic_context_record_round212.py`.

### Round 213: candidate configure-table dispatcher cross-check (static only)

Exact little-endian word scans of the pinned candidate found no stored `0x1858`/Thumb `0x1859` dispatcher pointer; `0x1e218` occurs only at `0x1e00c` and `0x24e88`, table pointer `0x223ec` only at `0x1e220`, and method pointers `0xdae5`/`0xda4d` only at `0x223ec`/`0x223f0`. The whole-image forced-Thumb pass yielded two direct `BL` decodings to `0x1858`, at `0x19274` and `0x192b4`, within separate cataloged PWM methods. Immediately before those calls, each method loads `r0` from an indexed array. The previously bounded manager example selects child `0x1e5d8` with table `0x22518`, not the candidate DMA object/table. This does not establish a path from either `0x1e218` data reference to the dispatcher or exclude computed/indirect calls; no runtime ownership or invocation is proved. Continue tracing record `0x24e84` ownership/consumption and the conditional path through `0x18dce`/`0x10220`, while keeping computed and alternate-base request writers unresolved. See `research/source-captures/keyboard-candidate-dma-configure-table-dispatch-round213-2026-12-11.md` and `tests/test_dma_dispatch_target_occurrence_round213.py`.

### Round 214: candidate DMA0 IRQ vector-table consumer (static only)

If the candidate reset copy executes, the initialized-data interval maps image `[0x23c3c,0x2553c)` to SRAM `[0x20000000,0x20001900)`, placing the IRQ table base at `0x20001244`. Candidate words at image offsets `0x24e80`/`0x24e84` are `0`/`0x1801d`; at `0x24e88`/`0x24e8c` they are `0x1e218`/`0x18dcf`. The base address is not itself the first template word. Exact-part `DMA0_IRQn = 1` selects vector offset `0x44`, whose word `0x0000c199` targets `_isr_wrapper` at `0xc198`. The wrapper computes the slot from IPSR and loads argument/handler at stride eight, so DMA0's index 1 selects `0x2000124c`, conditionally supplying object `0x1e218` and Thumb handler `0x18dce`. This supports a candidate-static vector consumer path into the earlier DMA IRQ stub analysis, not evidence that startup runs, the table remains unchanged, an IRQ fires, or any DMA/ADC request is routed on hardware.

The bounded generic slot writer at `0xbb50` uses 8-byte pairs; its direct wrapper at `0x18024` has one observed whole-image forced-Thumb direct `BL` caller, in `[0x6154,0x63cc)`. That call selects slot 12 and supplies literals `0x5f35` and `0x1e5c0`, not the DMA0 slot. This is not a complete writer/alias census and does not exclude computed/indirect stores or subsequent overwrites. The image-pinned regression and evidence capture are `tests/test_dma_irq_vector_table_consumer_round214.py` and `research/source-captures/keyboard-candidate-dma0-irq-vector-consumer-round214-2026-12-11.md`. Effective ADC0 FIFO0 request-enable routing, board pin/channel mapping, and runtime behavior remain unknown.

### Round 215: bounded `MOVT` screen (candidate-static)

The pinned image's complete forced-Thumb listing contains 58,333 parsed instruction lines, 158 `movw` decodings, and zero `movt` decodings. This bounds only absolute-address synthesis that would appear as a decoded `MOVW`/`MOVT` pair in that listing; it does not rule out arithmetic from literal-loaded bases, aliases, indirect writer paths, or instruction-boundary misclassification. No `INPUTMUX+0x748` writer or ADC0 FIFO0 request-enable route is established by this negative screen. See `tests/test_dma_mmio_movt_scan_round215.py` and `research/source-captures/keyboard-candidate-inputmux-movt-census-round215-2026-12-11.md`.

## Next evidence needed before board scanner code

1. Reconcile the candidate's DMA request helper/MMIO routing instruction-by-instruction against LPC5526 `INPUTMUX` and DMA definitions; numeric selector 21 alone is insufficient.
2. Obtain a trustworthy board-revision schematic/netlist or perform authorized, non-invasive continuity tracing to map sensor outputs and scan-drive lines to package pins. Do not use SDK `pin_mux.c` defaults as a substitute; that template is not the Centerpiece Pro board design.
3. Cross-check pin analog/digital mux functions against the official LPC5526 package pin tables, then map only confirmed physical nets to LPADC channels and scan-drive GPIO/SCT outputs.
4. Keep the read-only backup/recovery evidence separate from authorization. The current user instruction requires separate approval before any device write or flash; no write/erase/program command is permitted under this work item.

Until these checks close, continue only host-testable Rust abstractions and offline comparisons. Never flash the current `kb-mcu` demonstration binary as a keyboard replacement: it is not a complete USB/ADC keyboard firmware.
