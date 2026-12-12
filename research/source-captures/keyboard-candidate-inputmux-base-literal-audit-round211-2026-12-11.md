# Candidate INPUTMUX base-literal crosswalk — Round 211 (2026-12-11)

## Scope and evidence boundary

This is a bounded offline audit of exact candidate-image references to the LPC5526 INPUTMUX base while following the unresolved `DMA0_REQ_ENA_SET` / ADC0 FIFO0 request-enable question. It does **not** claim an exhaustive census of computed or indirect MMIO writers, runtime reachability, or device behavior.

Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

Exact-part layout from `PERI_INPUTMUX.h`: `PINTSEL[]` starts at `+0xC0` (8 registers, 4-byte stride), `DMA0_ITRIG_INMUX[]` at `+0xE0`, `DMA0_REQ_ENA` at `+0x740`, `DMA0_REQ_ENA_SET` at `+0x748`, and `DMA0_REQ_ENA_CLR` at `+0x750`. These remain distinct register blocks.

## Exact base-literal occurrence and load crosswalk

A whole-image byte search for little-endian `0x40006000` found exactly five occurrences, all word-aligned. Their raw PC-relative loads and bounded containing functions are:

| Pool word | Candidate load(s) | Containing extent | Bounded use |
|---|---|---|---|
| `0x326C` | `0x31F4` | `0x31E0..0x3260` | Carries the base into the `0x3210` call to `0x1AC06`; the packed value `0x0E000013` selects `DMA0_ITRIG_INMUX[1]` at offset `0xE4`, selector 19 (`SCT0 DMA request 0`). The adjacent `0x3206` call to `0x1ABF8` does not use the passed base. |
| `0x63AC` | `0x6196`, `0x61A0`, `0x61AA` | `0x6154..0x63CC` | `0x6198` calls fixed writer `0x1ABF8`; `0x61A2` passes index 1/value 16 to `0x1AC06`, and `0x61AC` passes index 2/value 13. Exact-part layout maps those latter offsets to `SCT0_INMUX[1]` and `[2]`. |
| `0xD1C4` | `0xD18A`, `0xD196`, `0xD19C` | `0xD140..0xD1BA` | `0xD18C` calls fixed writer `0x1ABF8`; `0xD198` calls `0x1AC06` with index `r4` and encoded value `r7 + 0x0C000000`; `0xD19E` calls fixed writer `0x1AC14`. |
| `0xD9E4` | `0xD9BE` | `0xD998..0xD9E2` | `0xD9C0` calls fixed writer `0x1ABF8`; the base value is ignored by that callee. The `0xD9E4` word itself is outside the `0xD998` function extent and is cataloged as a literal, not function code. |
| `0xDEB0` | `0xDD4E`, `0xDD5C` | `0xDAE4..0xDE9C` | The two `0x1AC06` calls at `0xDD52` and `0xDD64` use dynamic index/value roots from the configure context, as separately pinned by `tests/test_dma_dynamic_mux_call_operands.py`. |

The full-image forced-Thumb scan produced exactly 11 direct `BL` decodings to the three helpers above: four to `0x1ABF8`, six to `0x1AC06`, and one to `0x1AC14`. Each listed call address was checked against its current manifest extent and bounded raw instructions. The scan classifies candidate callsite bytes only; it does not prove every decoded site is reachable or that no indirect/computed writer exists.

## Callee behavior resolves several apparent base uses

Raw entry instructions show that `0x1ABF8` ignores `r0` and writes constant `0x800` to `SYSCON` address `0x40000220`. Likewise, `0x1AC14` ignores its arguments and writes `0x800` to `SYSCON` address `0x40000240`. Therefore the base loads preceding calls to those two helpers do not represent INPUTMUX writes.

The generic helper at `0x1AC06` computes `base + 4*index + (encoded >> 20)` and stores only `encoded & 0x000FFFFF`. Its payload therefore cannot set bit 21. This helper-specific fact applies even if one of its dynamic destinations were `INPUTMUX+0x748`; it does not prove what destination the dynamic records choose, and it does not exclude another writer.

For `0xD140`, entry `r0` is rejected when greater than 64 and retained in `r7`; the call forms `r2 = r7 + 0x0C000000`. Because the selector is at most 64, the writer's byte offset is `0xC0`. The index in `r1` is `r4`, loaded as a byte from the mapping table or set by a loop bounded to slots 0–7 when the entry is unassigned. Even using the conservative full-byte bound `r4 <= 255`, the largest computed byte offset is `0xC0 + 4*255 = 0x4BC`, below `0x748`. The normal slot interpretation is `PINTSEL[slot]`; the existing mapping table's complete writer/range invariant remains unresolved, so no claim is made that its values are always valid PINTSEL slots.

## Negative searches and limits

- No exact little-endian absolute words for `0x40006740`, `0x40006744`, or `0x40006748` occur anywhere in this candidate image.
- The full-image forced-Thumb listing contained no decoded immediate references to offsets `0x740`, `0x744`, or `0x748` in the searched arithmetic/store forms. This is a lead search only; forced-Thumb decoding includes data and cannot prove absence.
- A whole-image forced-Thumb pass emitted 226 `BLX` decodings. They were not all target-traced; computed function pointers, alternate register bases, and other indirect stores remain unaudited.
- The two dynamic `0xDAE4` helper destinations remain unresolved. Their payload mask cannot set bit 21, but that does not resolve all candidate DMA request-enable behavior.

## Regression coverage and next work

`tests/test_dma_inputmux_base_literal_audit_round211.py` pins the candidate hash, all five exact base words, ten PC-relative loads, the eleven direct helper-call decodings, the three helper bodies, bounded `0xD140` operand ranges, exact-part register offsets, and absence of exact absolute request-enable words. These are static characterization assertions, not execution or hardware evidence. The Round 210 literal-route test separately pins `0x3210`.

Next offline work: trace candidate producers/callers for the dynamic context records used at `0xDAE4`; continue auditing computed and indirect DMA request-enable paths without converting unknowns into Rust board configuration.

## Verification record (2026-12-11)

- Focused Round 211 test: 4 passed; Round 210 route test: 1 passed.
- Full Python suite: 308 passed, 0 failed.
- `tools/progress.py`: 1,030/1,030 named source definitions; `tools/treemap.py`: 21 modules. These are bookkeeping metrics, not hardware parity.
- `cargo test --offline -p kb-core`: 120 passed (95 unit, 25 integration); `cargo clippy --offline -p kb-core --all-targets -- -D warnings`: passed.
- `cargo build --offline --release`: passed. The target artifact is ELF32 little-endian ARM, ARMv8-M.Main, EABI5 hard-float, entry `0x7C1`; size is 7,868 text / 4 data / 8 BSS.

No hardware write, reset, erase, flash, or parity test occurred; these candidate-static observations do not establish runtime behavior or complete the ADC0 FIFO0 request-enable audit.
