# Round 188 — literal-forwarding wrapper and table-init/work-setup routine

## Reconstructed entries

### `0x7674`: `load_0x20878_literal_and_tailcall_758c`

Raw extent is 6 bytes, `[0x7674,0x767a)`: `ldr r0,[pc,#4]` loads the literal `0x20878` from `0x767c`, then `b.w 0x758c` tail-calls the Round 187 `replace_global_pointer_0x20006548_with_0x20878` entry. This is the same literal used by the independently cataloged `0x760c` wrapper, confirming the `0x20878` argument by a second raw path. A NOP at `0x767a` precedes the literal pool.

### `0x7680`: `zero_fill_0x20006428_table_init_work_and_tailcall_7674`

Raw extent is 48 bytes, `[0x7680,0x76b0)`. It calls the already-cataloged `k_work_init(0x20006538, 0x7431)`, then calls the still-uncatalogued `0x17ac8(0x1e5f0)`; if that result is nonzero, it calls the still-uncatalogued `0x17a90(0x1e5f0, 1)`. It then zero-fills 68 consecutive 32-bit words starting at `0x20006428` and tail-calls `0x7674`.

The `0x20006428` base matches the table indexed by Round 187's `write_zero_based_index_sequence_at_r3_for_r2_words_if_r0_and_r1_zero_else_minus22` helper and returned (with size `0x44`=68) by the already-cataloged `store_u32_0x20006428_to_output_return_0x44`. This is consistent cross-round evidence for a 68-word (272-byte) global table, but no semantic role is assigned to it here. The handler literal `0x7431`, and the roles of `0x17ac8`/`0x17a90`/`0x1e5f0`, remain unresolved and are not named.

## Caller evidence

Raw scan confirms `0x76ac` (inside the newly bounded `0x7680`'s own loop-exit path) and `0x168e4` both branch to `0x7674`; `0x168e4` falls in an uncatalogued interval and is not counted as a verified caller. No raw caller to `0x7680` itself was found in the full-image scan; it is reachable only as a reconstructed, bounded entry, not yet tied to a proven caller.

## Verification

- Test-first focused tests: 3/3 passed.
- Full suite: 205/205 passed.
- Official progress: **791/1010 (78.32%)**.
- Manifest/source headers reconcile 1010/1010, with no duplicates, mismatches, or extra headers.
- Adjacent-predecessor extent sweep: 557 gaps, 20 overlaps, 31,718 uncovered bytes; census remains provisional (gap count rose by 2 as this round's two new boundary edges split the surrounding gap).
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations tested.
- `git diff --check`: clean.
- Static/offline only; no device interaction, build, flash/reset, commit, push, or deployment.

## Open leads

- `0x17ac8`, `0x17a90`, and the memory region at `0x1e5f0` remain uncatalogued.
- The large uncatalogued code cluster beginning near `0x7a00` (including the raw call at `0x7cd2` to the independently cataloged `0x760c`) was surveyed but not reconstructed this round; it spans multiple distinct functions (observed prologues around `0x7b40`, `0x7ba4`, `0x7bca`(inline), `0x7c1c`, `0x7c20`, `0x7ca0`) and needs its own dedicated round.
