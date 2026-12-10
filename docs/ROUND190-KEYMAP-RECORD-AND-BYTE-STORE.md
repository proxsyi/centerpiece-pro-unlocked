# Round 190 — keymap-metadata status record and secondary byte store

## Reconstructed entries

### `0x7d2c`: `build_keymap_metadata_status_record`

Raw extent is 58 bytes, `[0x7d2c,0x7d66)`. It builds a 16-byte local metadata block (leading word `0x76c1`, second word `0`, trailing two words left to the callee), passes its address to the already-cataloged `initialize_keymap_root_callback_metadata`, zero-fills bytes `[2,0x30)` of the output object via `fill_bytes_with_value`, writes fixed header fields `1`/`5`/`1` at output offsets `0`/`8`/`12`, and copies the 16-byte metadata block to output offset `16`. This mirrors the metadata-construction half of Round 189's `build_selected_setting_status_record_and_emit_telemetry` but omits that function's status comparison and telemetry call, and takes only one parameter.

### `0x7e1c`: `store_r1_byte_to_0x20001219`

A distinct 6-byte entry, `[0x7e1c,0x7e22)`: `ldr r3,[pc,#4]` loads the literal `0x20001219`, then `strb r1,[r3,#0]; bx lr`. This is separate from the existing `store_byte_to_0x20001219` (which stores its `r0` argument); the new entry stores the byte passed in `r1` instead. The literal at `0x7e24` resolves exactly to `0x20001219`, confirming the same target global as the existing entry.

## Caller evidence and limits

No raw caller was found in the full-image scan for either entry; both are reconstructed as bounded, standalone extents, not yet tied to proven callers. This is the same situation as Round 189's `0x7ca0`.

## Verification

- Test-first focused tests: 3/3 passed.
- Full suite: 211/211 passed.
- Official progress: **794/1013 (78.38%)**.
- Manifest/source headers reconcile 1013/1013, with no duplicates, mismatches, or extra headers.
- Adjacent-predecessor extent sweep: 560 gaps, 20 overlaps, 31,522 uncovered bytes; census remains provisional.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations tested.
- `git diff --check`: clean.
- Static/offline only; no device interaction, build, flash/reset, commit, push, or deployment.

## Open leads (deferred this round)

- `0x7d6c` (164 bytes, `[0x7d6c,0x7e10)`): a timer/retry-loop routine calling multiple still-uncatalogued targets (`0xeb88`, `0xeb58`, `0x9308`, `0x756c`, `0x935c`, `0x1d8ac`, `0xa6c`, `0x14f54`, `0x148b0`, `0x66f8`). Needs dedicated reconstruction.
- `0x7e28` was catalogued in Round 191 as `resolve_keymap_table_address_and_stride_by_selector`.
- `0x17ac8`, `0x17a90`, and `0x1e5f0` remain uncatalogued (Round 188 leads).
- `FUN_00009a80` keeps its existing stale decompiled body (Round 189 note).
