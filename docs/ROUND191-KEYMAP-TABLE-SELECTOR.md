# Round 191 — keymap table address/stride selector

## Reconstructed entry

### `0x7e28`: `resolve_keymap_table_address_and_stride_by_selector`

Raw extent is 78 bytes, `[0x7e28,0x7e76)`. It reads a u16 "kind" field at `*(param_2+2)`; if the high byte is not `0x01`, it returns `-0x85`. Otherwise it dispatches on the low byte:

- `1`: selects between the already-cataloged `expand_scan_code_masks_to_indices` (stride `8`) and `return_address_0x20001228` (stride `0x10`), chosen by the mode byte at the shared global `0x20001219` — the same global that both `store_byte_to_0x20001219` and Round 190's `store_r1_byte_to_0x20001219` write.
- `2`: selects `return_address_0x2000121b` (stride `0xd`).
- any other value: returns `-0x16`.

On a selected path, the sub-call's return value is stored through `param_4` and the stride through `param_3`; the function then returns `0`.

## Evidence

- The literal pool word at `0x7e78` resolves exactly to `0x20001219`, confirming the mode check targets the same global documented in Round 190.
- All three sub-call targets (`0x833c`, `0x85d0`, `0x85d8`) were already independently cataloged in prior rounds; no new unresolved callees were introduced.

## Caller evidence and limits

No raw caller was found in the full-image scan; the entry is reconstructed as a bounded, standalone extent, not yet tied to a proven caller — the same situation as the Round 189/190 siblings in this cluster.

## Verification

- Test-first focused tests: 3/3 passed.
- Full suite: 214/214 passed.
- Official progress: **795/1014 (78.4%)**.
- Manifest/source headers reconcile 1014/1014, with no duplicates, mismatches, or extra headers.
- Adjacent-predecessor extent sweep: 561 gaps, 20 overlaps, 31,444 uncovered bytes; census remains provisional.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations tested.
- `git diff --check`: clean.
- Static/offline only; no device interaction, build, flash/reset, commit, push, or deployment.

## Open leads

- `0x7d6c` (164 bytes) remains uncatalogued — a timer/retry routine calling multiple still-uncatalogued targets.
- `0x17ac8`, `0x17a90`, and `0x1e5f0` remain uncatalogued (Round 188 leads).
- `FUN_00009a80` keeps its existing stale decompiled body (Round 189 note).
