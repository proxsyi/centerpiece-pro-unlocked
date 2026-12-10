# Round 185 — settings-path tail split

## Boundary reconstruction

The 140-byte catalog claim at `0x7404` ran through the independently supported entry at `0x7430`. Raw Thumb bytes show the `0x7404` entry is 38 bytes, `[0x7404,0x742a)`: it checks/registers the settings context, initializes the pointer slots, loads the configured path, restores its saved registers, and tail-branches at `0x7424` to `0x16864`. Its error path returns the status in `r0`. The next entry at `0x7430` has its own prologue; the literal pool at `0x742c` is outside both instruction extents.

The 102-byte target `[0x16864,0x168ca)` has its own register-save/stack frame and return path. The previously merged source body was split here: it scans path prefixes, calls `fs_stat`, creates missing prefixes with `fs_mkdir` while switching/restoring the clock, and returns the observed error status. The wrapper now returns this target's result. Its independently cataloged caller at `0xb6ea` tests `r0` and handles a nonzero status.

A raw `BL` at `0x75c2` targets `0x168ca`, immediately after the reconstructed extent. That call is inside the still-uncatalogued `0x758c` candidate; until that caller's boundaries are reconciled, `0x168ca` remains an open raw lead and is not added as a named function. This preserves the distinction between a decoded callsite and a proven, bounded caller.

## Follow-up — Round 187

The candidate at `0x758c` is now bounded as `[0x758c,0x75fa)` (110 bytes), and the `0x75c2` call is mapped to `write_zero_based_index_sequence_at_r3_for_r2_words_if_r0_and_r1_zero_else_minus22` at `0x168ca` (26 bytes). On this call path, that helper writes the sequence `0..67` into the words beginning at `0x20006428`; it does not zero-fill. See `docs/ROUND187-GLOBAL-POINTER-AND-INDEX-HELPER.md` for the ABI and remaining gap callers.

## Changes and verification

- Corrected `0x7404` from 140 to 38 bytes and named its registration/path-processing flow.
- Added `0x16864` as `stat_and_create_missing_directory_prefixes` (102 bytes), moved the matching decompiled body to its raw entry, and updated the `0xb6d0` caller reference.
- Round 184/185 focused tests: 8/8 passed; full suite: 196/196 passed.
- Official progress: **786/1005 (78.21%)**, with **219 unnamed**.
- Manifest/source headers reconcile 1005/1005: no duplicate addresses, mismatches, or extra headers.
- Adjacent-predecessor extent sweep: 553 gaps, 20 overlaps, 31,940 uncovered bytes; denominator remains provisional.
- Address-order audit still reports unrelated inversions, left untouched: manifest `0x84f8 → 0x833c`; source `module_00008000_00009fff.c` `0x85ac → 0x8324`; source `module_0000e000_0000ffff.c` `0xfc60 → 0xfbd0 → 0xfb30`.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, build, flash/reset, commit, push, or deployment.
