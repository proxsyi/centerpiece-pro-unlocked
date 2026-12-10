# Round 194 — kscan-stop wait, keymap flush, and action-table emission

## Reconstructed entry

### `0x7d6c`: `wait_for_kscan_stop_then_flush_keymap_bindings_and_emit_action_table`

Raw extent is 164 bytes, `[0x7d6c,0x7e10)`. This was the last directly-uncatalogued member of the cluster surveyed starting Round 190; every callee it uses was already named by Round 193.

Raw control flow:

- Calls the already-cataloged `is_pending_slot_transition_armed`. If false, proceeds directly to the housekeeping block below.
- If true, calls `process_pending_slot_transition_and_sleep`, records a start tick via `thunk_sys_clock_tick_get`/`FUN_00000a6c(.,.,10,0)`, then loops: re-check `is_pending_slot_transition_armed`; if still armed, recompute elapsed time the same way, and once elapsed exceeds `100` time units, print **"Timeout waiting for kscan to stop"** then tail-return through **"Failed to stop kscan, aborting settings"** (both strings independently confirmed via the literal pool at `0x7e14`/`0x7e18` resolving to `0x22e58`/`0x22e7a` and matching the ASCII bytes at those image offsets). Otherwise it calls `z_impl_k_sleep(10,0)` and retries.
- Once no longer armed, it calls `validate_binding_flags_and_slot_pairs`, `write_global_status_byte_to_kv_0x236aa`, `keymap_flush_dirty_bindings`, and the existing `FUN_00009a80` with tag `0x10005` (the same tag Round 189 observed in the sibling record builder).
- If `validate_binding_flags_and_slot_pairs` returned nonzero, it emits four action-table records via `build_and_emit_68_action_codes_for_selector` for selectors `0..3`.
- The function tail-calls the existing `FUN_0000eb38` only when it reaches this point after the wait loop was entered (i.e. the initial armed-check was true); otherwise it returns normally.

The confirmed "kscan" strings strongly support that the shared struct at `0x20007808`/flag word at `0x20007818` (checked by `is_pending_slot_transition_armed`/`process_pending_slot_transition_and_sleep`, Round 193) really does track a keyboard-scan stop/armed state. Those two names remain unchanged this round to limit churn; the stronger "kscan" semantics are recorded here as corroborating evidence rather than as a rename.

## Caller evidence

No raw caller was found for `0x7d6c` in the full-image scan; it is reconstructed as a bounded, standalone extent, matching the pattern of its other cluster siblings (`0x7ca0`, `0x7d2c`, `0x7e1c`, `0x7e28`).

## Verification

- Test-first focused tests: 3/3 passed.
- Full suite: 225/225 passed (one pre-existing global call-count regression test, `test_tick_count_wrapper_round159.py`, was updated from 11 to 13 `thunk_sys_clock_tick_get()` occurrences to reflect this round's two new verified calls).
- Official progress: **799/1016 (78.64%)**.
- Manifest/source headers reconcile 1016/1016, with no duplicates, mismatches, or extra headers.
- Adjacent-predecessor extent sweep: 563 gaps, 20 overlaps, 31,254 uncovered bytes; census remains provisional.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations tested.
- `git diff --check`: clean.
- Static/offline only; no device interaction, build, flash/reset, commit, push, or deployment.

## Open leads

This round closes the entire `0x7ca0`-`0x7e28` cluster surveyed since Round 189. Remaining open leads project-wide:

- `0x17ac8`/`0x17a90` were catalogued in Round 195; `0x1e5f0` itself (the context struct address they're called on) remains uncatalogued. `FUN_00009a80`'s ABI was corrected in Round 196 (`dispatch_tagged_event_0x22208`).
