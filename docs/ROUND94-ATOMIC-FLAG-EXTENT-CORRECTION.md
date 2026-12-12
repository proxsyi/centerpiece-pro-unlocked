# Round 94 — atomic flag extraction and extent correction

- Entry: `0x17ad8`
- Corrected extent: 16 bytes, `[0x17ad8, 0x17ae8)`; the prior 8-byte extent ended before reachable instructions.
- Name: `test_context_offset14_atomic_bit6`.

Raw Thumb flow loads the word at input `+0x14`; if null it returns zero in `r0`. Otherwise it adds `0x64`, performs `LDA` acquire-load, extracts bit 6 with `UBFX`, and returns that bit in `r0`. The next entry starts exactly at `0x17ae8` with the atomic helper. Register `r1` is untouched; at caller `0x9f3a`, `r1` carries an index that is used immediately after the call, so the reconstructed 64-bit expression preserves that residual register as the high half and the Boolean result as the low half.

Raw direct calls found at `0x9f3a` and `0xa166`. The decompiled source also associates a call with the `0x17b88` pseudocode block; however, raw instructions at `0x17b88` instead call `atomic_load_word_and_test_bit` and later branch to `0xa15c`, with no call to `0x17ad8`. That pseudocode cross-reference is therefore not treated as caller evidence and remains a decompiler discrepancy.

Static/offline only. No device interaction, firmware build, flash/reset, commit, or push.

## Round 200 follow-up

The bounded raw evidence resolves the former source-address discrepancy: the
`0x17b88` pseudocode block had absorbed the separately entered `0xa15c` handler.
`0x17b88` is a 32-byte bit-8 guard wrapper that tail-calls `0xa15c`; the direct
`BL` to `0x17ad8` at `0xa166` belongs to `0xa15c`, not to the wrapper. The
manifest and source now split those entries and mark both `raw-reconstructed`.
See `docs/ROUND200-WORK-ITEM-GUARD-TAILCALL-SPLIT.md`. This remains
candidate-static evidence; runtime reachability is not established.
