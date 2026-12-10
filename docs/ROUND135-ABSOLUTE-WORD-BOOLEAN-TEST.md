# Round 135 — nonzero test for the word at `0x20007820`

**Scope:** source-only, static reconstruction of the existing entry at firmware address `0x0000ead8` in `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`.

## Raw body and corrected extent

The entry is 14 bytes, `[0xead8,0xeae6)`:

| Address | Instruction | Observed effect |
|---|---|---|
| `0xead8` | `LDR r3,[pc,#12]` | Loads the word at `0xeae8`. |
| `0xeada` | `LDA r0,[r3]` | Loads a 32-bit word from the literal-derived address. |
| `0xeade` | `SUBS r0,#0` | Tests the loaded word. |
| `0xeae0` | `IT NE` | Makes the next instruction conditional. |
| `0xeae2` | `MOVNE r0,#1` | Normalizes a nonzero word to one; zero stays zero. |
| `0xeae4` | `BX lr` | Returns the Boolean result in `r0`. |

The literal at `0xeae8` is `0x20007820` (decoded little-endian). The NOP at `0xeae6` and literal pool `[0xeae8,0xeaec)` are outside the body; the next cataloged entry begins at `0xeaec`. The previous two-byte extent and `halt_baddata()` pseudocode did not cover the raw return path. The source label is now `test_u32_0x20007820_nonzero`, and the catalog size is 14 bytes.

The disassembler identifies `LDA` in the raw sequence. The source expression records the volatile word read and its zero/nonzero result; it is a value-level model and does not claim to reproduce the instruction's acquire-ordering semantics.

## Direct callers

A full-image raw Thumb scan found three direct `BL` sites, in two containing functions:

| Call site | Raw return handling |
|---|---|
| `0x3caa` | `CBZ r0` at `0x3cae`; a nonzero result reaches the following call to `0xeac0`. |
| `0x3e04` | `CBNZ r0` at `0x3e08`; zero reaches the following call to `0xeaa8`. |
| `0x4062` | `CBNZ r0` at `0x4066`; zero continues to the call at `0x4068`. |

The first two callers are represented in `dispatch_command11_cal`; the third is in the 112-byte function at `0x404c`. Corrected that caller to hold only the helper's `r0` result in its 32-bit local. Because this leaf leaves `r1` unchanged, the caller retains its previously tracked `r1` value instead of falsely treating it as the getter's high return word.

## Validation limits

The manifest still has 975 entries; the updated extent sweep reports 544 gaps, 29 overlaps, and 33,892 uncovered bytes. This bookkeeping and interval sweep do not prove census completeness. No higher-level meaning or runtime dispatch claim is made for the RAM word. Static/offline only: no device interaction, firmware build, flash, reset, commit, or push.
