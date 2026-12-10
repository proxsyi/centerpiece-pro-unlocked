# Round 51: shared callback-table scan and indexed status helpers

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Three previously unnamed manifest functions received local behavior labels, and raw Thumb inspection found one additional function entry omitted from the former 917-entry source/manifest inventory. The omitted entry is a shared tail-branch target at `0x000080a4`; it is now represented separately, with the absorbed pseudocode behavior split from the two callers. Current coverage is **537/918 (58.50%)**, with **381** cataloged functions still unnamed. This is continued progress toward 100%, not completion. The expanded count is evidence that source/manifest reconciliation alone did not establish complete raw function coverage.

Firmware SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Names and raw evidence

- `0x000080a4` — `scan_keyed_callback_entries_from_index` (62 bytes): raw Thumb saves the supplied object pointer and starting index, computes an 8-byte-entry bound from the literal-backed range at `0x80e4`–`0x80e8`, and scans entries from that index. On a first-word match it stores the current index byte at object offset `+4`, loads and invokes the entry's indirect callback with the object pointer, and follows the observed return-value branches. It returns zero on exhaustion or callback results 1–2, and propagates other nonzero callback results. It is a shared tail-branch target from `0x811a` and `0x8158`; no table or callback identity is asserted.
- `0x000080ec` — `find_key_pair_then_scan_callback_entries_from_one_based_index` (54 bytes): raw code scans 8-byte records in the literal-backed range at `0x8124`–`0x8128`, compares both words against the supplied object key and second argument, and tail-branches to `0x80a4` with the matched position incremented to one-based form. It returns `-22` if no pair matches. The source caller at `0x8c38` supplies the object pointer and second key value.
- `0x0000812c` — `find_key_pair_then_scan_callback_entries_from_zero_based_index` (54 bytes): the same local two-word comparison over the separate range at `0x8164`–`0x8168`, but it tail-branches to `0x80a4` with the matched zero-based position. It returns `-22` if no pair matches. Raw caller `0x87aa` supplies `r0 = r6` and `r1 = r8`; its source-level caller mapping remains unresolved.
- `0x000082c8` — `decrement_indexed_count_and_update_status` (70 bytes): raw code reads the indexed 32-bit count, returns `-22` when it is nonpositive, otherwise decrements it and clears the corresponding mask bit when the new count is zero. It then recomputes and stores a status byte and returns whether that byte changed. Raw caller `0x16cda` supplies the low byte of the current index. The global byte meanings remain opaque.

## Source and inventory corrections

- Added `0x80a4` as an explicit source function and manifest entry. The prior pseudocode bodies at `0x80ec` and `0x812c` included the shared target's callback scan; they now return through the explicit helper after their pair-key search.
- Renamed the two pair-key wrappers and updated the mapped source call to `0x80ec`.
- Renamed the indexed decrement/status helper and updated its two source call sites.
- The raw caller at `0x87aa` has no matching source call expression in the current source files; this discrepancy is recorded rather than repaired by guesswork.

## Verification and limits

`python3 tools/progress.py` reported **537/918 (58.50%)**. Manifest/source reconciliation found **918 rows and 918 source headers**, with zero missing addresses, extra headers, or name mismatches. Hardware metrics remain 15/38 normal-mode commands confirmed live, 259,584/262,144 flash bytes backed up and hash-verified, and 0/10 write-class operations tested. `python3 -m unittest discover -s tests -v` passed (1/1), and `git diff --check` passed. No device interaction, firmware build, flash, reset, commit, or push occurred.
