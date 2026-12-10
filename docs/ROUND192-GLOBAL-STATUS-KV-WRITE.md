# Round 192 — global status byte KV write (resolves `0x756c`)

## Reconstructed entry

### `0x756c`: `write_global_status_byte_to_kv_0x236aa`

Raw extent is 26 bytes, `[0x756c,0x7586)`. It calls the already-cataloged `check_global_value_matches_0x20878`, stores its byte result into a 1-byte stack local, and calls the already-cataloged `storage_kv_write_dispatch(0x236aa, &local, 1)` to persist it. The return path (`add sp,#12; ldr.w pc,[sp],#4`) pops `lr` directly into `pc`, a manual-epilogue variant equivalent to `pop {..,pc}`. The literal pool word at `0x7588` resolves exactly to `0x236aa`, confirming the KV key.

This resolves the long-standing open hypothesis ("whether `0x756c` is an independent entry") recorded since Round 181: it is confirmed as a distinct, independently bounded 26-byte function, not part of the adjacent `0x7548` or `0x758c` entries.

## Caller evidence

The raw `BL` at `0x7d7e` (inside Round 190/191's surveyed `0x7d6c` cluster) targets `0x756c`; this is the verified caller. No other raw callers were found.

## Verification

- Test-first focused tests: 3/3 passed.
- Full suite: 217/217 passed.
- Official progress: **796/1015 (78.42%)**.
- Manifest/source headers reconcile 1015/1015, with no duplicates, mismatches, or extra headers.
- Adjacent-predecessor extent sweep: 562 gaps, 20 overlaps, 31,418 uncovered bytes; census remains provisional.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations tested.
- `git diff --check`: clean.
- Static/offline only; no device interaction, build, flash/reset, commit, push, or deployment.

## Open leads

- `0x7d6c` (164 bytes) itself remains uncatalogued; its other callees (`0xeb88`, `0xeb58`) are the only ones still unnamed among its call set — the rest (`0x9308`, `0x935c`, `0x1d8ac`, `0xa6c`, `0x14f54`, `0x148b0`, `0x66f8`, and now `0x756c`) are all catalogued.
- `0x17ac8`, `0x17a90`, and `0x1e5f0` remain uncatalogued (Round 188 leads).
- `FUN_00009a80` keeps its existing stale decompiled body (Round 189 note).
