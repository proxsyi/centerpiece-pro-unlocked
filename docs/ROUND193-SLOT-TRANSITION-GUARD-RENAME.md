# Round 193 — slot-transition guard rename (`0xeb58`/`0xeb88`)

## Summary

`0xeb58` and `0xeb88` (the only remaining uncatalogued callees of the surveyed `0x7d6c` cluster) were already correctly bounded and correctly decompiled from a prior pass — their bodies needed no correction, only real names:

- `0xeb58` → `process_pending_slot_transition_and_sleep` (40B): guards on `*(struct+8)!=0 && *(struct+9)==0 && *global_word!=0`; on pass, calls the already-cataloged `set_or_clear_pair_of_8_byte_slots_from_0x60`, marks `struct+9=1`, and tail-calls `z_impl_k_sleep(3,0)`.
- `0xeb88` → `is_pending_slot_transition_armed` (26B): a pure predicate returning the same three-condition check as a boolean, without acting on it.

## Evidence

Raw literal pools at `0xeb80`/`0xeba4` both resolve to `0x20007808`, and `0xeb84`/`0xeba8` both resolve to `0x20007818` — confirming both functions reference the identical pair of globals, so `is_pending_slot_transition_armed` is a query-only counterpart of `process_pending_slot_transition_and_sleep`'s guard.

`0xeb88` has 11+ verified callers across many modules (`module_00000000`, `module_00002000`, `module_00004000`, `module_00006000`, `module_00014000`, `response_builder.c`), and `0xeb58` is called from `usb_hid_dispatch.c` and `module_00004000`. All call sites were mechanically renamed; no behavior changed.

## Verification

- Test-first focused tests: 5/5 passed.
- Full suite: 222/222 passed.
- Official progress: **798/1015 (78.62%)** — two renames with no new manifest rows, so the denominator is unchanged while the named count rose by 2.
- Manifest/source headers reconcile 1015/1015, with no duplicates, mismatches, or extra headers.
- Adjacent-predecessor extent sweep unchanged: 562 gaps, 20 overlaps, 31,418 uncovered bytes (renames do not affect boundaries).
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations tested.
- `git diff --check`: clean.
- Static/offline only; no device interaction, build, flash/reset, commit, push, or deployment.
- `research/` candidate-audit packets were not modified, per standing constraint; their historical `FUN_0000eb58`/`FUN_0000eb88` references remain as originally recorded.

## Remaining scope for `0x7d6c`

With `0x756c` (Round 192) and these two renames resolved, every direct callee of the still-uncatalogued `0x7d6c` (164 bytes) is now named. `0x7d6c` itself remains open for a future round.

## Open leads

- `0x7d6c` was catalogued in Round 194 as `wait_for_kscan_stop_then_flush_keymap_bindings_and_emit_action_table`, which confirmed via literal strings that this guard pair really does track a keyboard-scan stop/armed state.
- `0x17ac8`, `0x17a90`, and `0x1e5f0` remain uncatalogued (Round 188 leads).
- `FUN_00009a80` keeps its existing stale decompiled body (Round 189 note).
