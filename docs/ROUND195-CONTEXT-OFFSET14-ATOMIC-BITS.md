# Round 195 — context-offset-0x14 atomic bit 3/4 helpers

## Reconstructed entries

### `0x17a90`: `set_or_clear_context_offset14_atomic_bit4`

Raw extent is 56 bytes, `[0x17a90,0x17ac8)`. A sibling of the already-cataloged `test_context_offset14_atomic_bit6`/`atomic_load_word_and_test_bit`: if `*(param_1+0x14)` is null, returns `0` immediately. Otherwise it runs an `ldaex`/`stlex` atomic retry loop on the word at that pointer `+100`, setting bit 4 when `param_2` is nonzero or clearing it when zero, and returns `0`.

### `0x17ac8`: `test_context_offset14_atomic_bit3`

A distinct 16-byte entry, `[0x17ac8,0x17ad8)` — the same size and shape as `test_context_offset14_atomic_bit6`, but tests bit 3 and inlines the atomic load (`lda`+`ubfx`) rather than calling `atomic_load_word_and_test_bit`.

## Caller evidence

Round 188's `zero_fill_0x20006428_table_init_work_and_tailcall_7674` calls `test_context_offset14_atomic_bit3((int)(void *)0x1e5f0)` and, conditionally, `set_or_clear_context_offset14_atomic_bit4((int)(void *)0x1e5f0,1)`. Both call sites were updated from their placeholder `FUN_00017ac8`/`FUN_00017a90` references; the Round 188 regression test was updated to match.

## Verification

- Test-first focused tests: 4/4 passed.
- Full suite: 229/229 passed.
- Official progress: **801/1018 (78.68%)**.
- Manifest/source headers reconcile 1018/1018, with no duplicates, mismatches, or extra headers.
- Adjacent-predecessor extent sweep: 563 gaps, 20 overlaps, 31,182 uncovered bytes; census remains provisional.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations tested.
- `git diff --check`: clean.
- Static/offline only; no device interaction, build, flash/reset, commit, push, or deployment.

## Open leads

- `0x1e5f0` (the context struct address passed by the Round 188 caller) remains uncatalogued as a data region; no function at that exact address has been established.
- A small uncatalogued gap remains between `ring_buf_get`'s end (`0x17a6a`) and `0x17a90` (includes the misdecoded data/stub bytes around `0x17a84`/`0x17a8e`).
- `FUN_00009a80` keeps its existing stale decompiled body (Round 189 note).
