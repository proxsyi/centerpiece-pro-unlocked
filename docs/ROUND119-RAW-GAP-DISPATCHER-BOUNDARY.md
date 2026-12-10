# Round 119: raw gap sweep and dispatcher boundary

Date: 2026-12-06

Static/offline reconstruction only. No device interaction, firmware build, flash, reset, commit, or push.

## Census lead

A sorted sweep of the current manifest extents found 546 positive uncovered intervals and 30 overlaps. The largest positive interval is `[0x1316c,0x13920)`, 1,972 bytes, between `configure_indexed_context_slot` and the cataloged `device_get_binding` entry. Round 76 had already bounded a direct callee at `0x1316c` through `0x132cc` (352 bytes); this round examined the following dispatcher candidate.

## Dispatcher candidate at `0x132cc`

The exact raw range `[0x132cc,0x13920)` is 1,620 bytes. Entry instructions save `r4`–`r11` and `lr`, then reserve 20 local stack bytes. The direct caller at `0x1ce66` sets `r0` from its context pointer and calls `0x132cc`; the callee's input dataflow is through `r0`, and the caller checks the returned `r0` status. The raw body returns 0 on its success paths and 1 on its error path.

The body reads context fields including offsets `0x5c`, `0x5e`, and `0x5f`. A 16-entry `TBH` at `0x13354` selects internal basic blocks from the byte at context offset `0x5f` after subtracting one: selector values 1–6 map respectively to `0x13378`, `0x13424`, `0x134c0`, `0x1358c`, `0x13654`, and `0x136a4`; 7 and 9–14 share `0x138d2`; 8 maps to `0x136f0`; 15 maps to `0x13790`; and 16 maps to `0x1382a`. The path at `0x136f0` uses a second 16-entry Thumb-pointer table at `0x13714`, indexed by the byte-swapped halfword at context offset `0x60`; its entries also target only internal basic blocks. The body loads indirect operations through a table pointer at context offset `0x14`, invokes selected callbacks, and updates fields and output bytes in the context. In the caller beginning at `0x5ef4`, the instructions at `0x5f00` load a five-word record at `0x1f090` with values `(0, 0x20000b74, 1, 0x1c200, 0)`. The caller passes the first three words in `r1`–`r3` and the last two on the stack, with the context index in `r0`; raw `configure_indexed_context_slot` saves entry `r2` in `fp` and stores it at context offset `0x14` at `0x13150`. A word-aligned scan of raw flash finds `0x20000b74` only at `0x1f094` (the config record); it does not expose the RAM callback slots or their initialization path. Every decoded switch-table target and non-call branch target is within `[0x132cc,0x13920)`. The lookahead at `0x13920` begins the separately cataloged `device_get_binding` prologue.

The binary scan found no aligned word equal to the Thumb pointer `0x132cd`; the direct call at `0x1ce66` is independent entry evidence. The context-field semantics and the complete per-selector callback matrix remain unresolved, so no source/manifest entry or function name was added in this round. This avoids inventing a protocol/domain label or a placeholder C body. The census denominator remains provisional, and coverage remains 682/969 (70.38%), 287 unnamed, based on Round 118's verified count.

Hardware metrics are unchanged: 15/38 normal-mode commands live; 259,584/262,144 flash bytes backed up and hash-verified; 0/10 write-class operations tested.
