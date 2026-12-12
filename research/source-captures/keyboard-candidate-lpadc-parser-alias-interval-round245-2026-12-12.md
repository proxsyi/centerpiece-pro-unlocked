# Round 245 — LPADC parser alias bounds and registry initializer path

**Evidence class:** candidate-static raw-image characterization. No runtime object value, dispatch, interrupt execution, LPADC-record mutation, or hardware parity is established.

## Pinned candidate

Image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

The four known 36-byte LPADC records occupy `[0x20000990,0x20000a20)`. This round follows the computed writer from Round 229 and independently checks candidate registry entries from Rounds 230–233; it does not claim a complete writer or caller census.

## `0x1889e` computed record writer: conditional alias range

Manifest entry `parse_and_initialize_endpoint_descriptor` is bounded to `[0x1889e,0x18918)` (122 bytes). Raw instructions load `r6=[r0+16]`, set `index=(byte[r1+4]&31)`, and branch to the write path only for unsigned index `0..14`. The slot start is `r6+0xb4+36*index`. The helper at `[0x1a94a,0x1a95e)` calls the byte-fill routine for 35 bytes from slot+1 and stores zero at slot byte 0, so the clear covers a 36-byte interval. Later candidate stores target slot-relative offsets `0` and `4`.

For an arbitrary byte-valued context base `B`, slot interval `[B+0xb4+36*i, B+0xb4+36*i+36)` intersects record interval `[S,E)` exactly when `S-35-(0xb4+36*i) <= B <= E-1-(0xb4+36*i)`. Across valid indices `i=0..14`, the per-index ranges overlap and their union is **`0x200006c1..0x2000096b` inclusive**. This is only an arithmetic condition for possible overlap, not evidence that `r6` ever has one of those values. In particular, Round 229's `B=0x200008dc` is one concrete aligned example: slots 0–3 then start at the four known record addresses. It is not the full range of bases that could overlap the records.

The candidate row `[0x1e590,0x1e5a8)` stores operation-table pointer `0x223b0` at `+8`, and that table's first two words are `0x1889f` and `0x18a05`. The same row's `+0x10` word is `0x200002e0`; if this is the row passed to the parser, that base's 15 slots are disjoint from the known records. The table's method pointer is a reference lead, not proof the parser receives this row. Round 233 shows same-input forwarding only inside a bounded dispatcher; Rounds 234–235's known direct dispatcher callers use other candidate objects. A whole-image forced-Thumb listing contains no decoded `BL` or unconditional `B` transfer to `0x1889e`; the exact Thumb-tagged word `0x1889f` occurs at `0x223b0`. Computed/indirect callers and runtime input remain open.

## `0x1892e` stack-local defaults path and later effects

`0x1892e` is in a manifest gap; its surrounding code is not assigned a new manifest boundary here. At `0x18968`, it sets `r0=sp` and calls `lpadc_config_set_defaults` at `0x1a83e`. That 28-byte helper clears 21 bytes beginning at input+3, then writes halfword 1 at offset 0, byte 0 at offset 2, and word 128 at offset 4. The caller subsequently adjusts stack-local fields and calls `LPADC_Init` at `0x1a78a` with `r1=sp`. The defaults helper therefore writes the caller's stack buffer, not a direct pointer to the known record range.

The rest of the bounded candidate path is not a blanket no-write proof. It also stores through dynamic `r7+0x40`, invokes dynamic callback `[r5+0x14]` at `0x189b2` with `r0` restored from `r6`, stores `r6` through dynamic `r8`, and conditionally calls `z_impl_k_sem_give` with `r8+0x48`. If this candidate receives row `0x1e590`, its static fields give `r5=0x22358`, `r7=0x400a0000`, and `r8=0x200002e0`; then the direct store at `0x189a0` targets `0x400a0040` and the store at `0x189b4` targets `0x200002e0`, not the LPADC record interval. The row's `[r5+0x14]` word is Thumb value `0x18919`, which clears to code at `0x18918`; that gap code replaces the incoming `r0` with IRQ number 22, calls priority helper `0x18014`, then tail-calls `arm_irq_enable` at `0xc024`. The bounded enable helper writes the NVIC set-enable register using literal `0xe000e100` and bit 22. This callback path does not directly store into the LPADC records, but it can enable an interrupt; its downstream runtime effects and any alternate callback values remain outside this trace.

Candidate registry pair `[0x1e158,0x1e160)` contains `(0x1892f,0x1e590)` and lies in a range selected by dispatcher index 3. The inspected `z_cstart` dispatches indices 0, 1, and 2 only, so this pair is not reached through those specific startup calls. Other callers, computed dispatch, actual invocation, later callback/interrupt effects, and all writer completeness remain unresolved.

## Regression and next work

`tests/test_lpadc_parser_alias_interval_round245.py` pins the image hash, parser bounds/formula, the complete computed base interval, row/table words, stack-buffer call and helper stores, and the candidate row's later dynamic/MMIO effects. Focused characterization: **2 passed**.

Next offline work: continue bounded callback and indirect-caller provenance, especially any path that supplies the ADC registry row to the parser/consumer or alters its `+0x10` field. Do not turn an arithmetic alias or table pointer into a runtime writer claim or Rust board configuration.

No Rust source changed; the latest Rust gates remain the previously verified Round 238 host tests, clippy, and Cortex-M33 release/ELF checks. No USB/HID access, device reset, write, erase, flash, or parity operation occurred. No staging, commit, or push; the mixed worktree is preserved.
