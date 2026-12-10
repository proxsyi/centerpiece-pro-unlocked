# Round 189 — selected-setting status record builder

## Boundary

Catalogued `0x7ca0` as `build_selected_setting_status_record_and_emit_telemetry`, raw extent `[0x7ca0,0x7d24)`, 132 bytes. The function begins with `push {r4,r5,r6,r7,lr}; sub sp,#36` and ends with the converged return path `pop {r4,r5,r6,r7,pc}` at `0x7d22`. The literal pool at `0x7d24` (`0x76c1`) and `0x7d28` (`0x10005`) sits outside the extent; the next instruction with its own prologue (`push {r0,r1,r2,r3,r4,r5,r6,lr}`) starts at `0x7d2c` and remains uncatalogued.

## Raw behavior

- Loads `param_2[3]` (byte) and calls the already-cataloged `check_global_value_matches_0x20878`.
- Builds a 20-byte local metadata block: writes `1` (u16) then the literal `0x76c1` into its first word, zeroes the rest, and passes its address to the already-cataloged `initialize_keymap_root_callback_metadata`.
- Compares the two status bytes; on mismatch, calls `initialize_global_state_if_argument_is_zero` with the residual `r0` from the previous call (a decompiler `extraout_r0` pattern — the raw code does not explicitly set `r0` before this call), sets the metadata block's trailing error flag to `2` if negative, builds an 8-byte local block tagged `0x10005`, and calls the already-cataloged `FUN_00009a80(0x10005, local_block)`.
- Unconditionally zero-fills `param_1[2..0x30)` via `fill_bytes_with_value`, writes fixed header fields `1`/`5`/`7` at output offsets `0`/`8`/`12`, and copies the 20-byte metadata block into the output object at offset `16`.

The roles of the `0x76c1` literal (passed as what appears to be a callback/type value) and of `FUN_00009a80`'s emitted record are not inferred beyond this raw data flow; `FUN_00009a80` itself keeps its existing, separately tracked (and already noted as stale) decompilation.

## Caller evidence

No raw caller to `0x7ca0` was found in a full-image scan at this checkpoint; it is reconstructed as a bounded entry from its own instruction extent and literal pool, not yet tied to a proven caller. This remains an open lead.

## Verification

- Test-first focused tests: 3/3 passed.
- Full suite: 208/208 passed.
- Official progress: **792/1011 (78.34%)**.
- Manifest/source headers reconcile 1011/1011, with no duplicates, mismatches, or extra headers.
- Adjacent-predecessor extent sweep: 558 gaps, 20 overlaps, 31,586 uncovered bytes; census remains provisional.
- Existing manifest order inversion (`0x84f8 → 0x833c`) remains untouched.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations tested.
- `git diff --check`: clean.
- Static/offline only; no device interaction, build, flash/reset, commit, push, or deployment.

## Open leads

- `0x7cd2` (raw `BL` to the cataloged `0x760c`) now sits within this bounded `0x7ca0` function and is resolved as its internal call, not an external caller gap.
- The remaining uncatalogued cluster beginning at `0x7d2c` (and the earlier-surveyed `0x7b40`/`0x7ba4`/`0x7c1c`/`0x7c20` prologues) still needs reconstruction.
  (Round 190 catalogued `0x7d2c` and `0x7e1c`; `0x7d6c` and `0x7e28` remain open, along with the earlier-surveyed `0x7b40`/`0x7ba4`/`0x7c1c`/`0x7c20` prologues.)
- `0x17ac8`, `0x17a90`, and `0x1e5f0` remain uncatalogued.
- `FUN_00009a80`'s own decompiled body is stale relative to its real multi-argument call sites; it was not corrected this round.
