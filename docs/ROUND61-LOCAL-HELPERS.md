# Round 61: scan-code and binding-state helpers

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Six helpers received descriptive local names after comparison of source behavior with exact manifest-sized Thumb disassembly. Coverage after this round is **584/918 (63.62%)**; **334** current catalog entries remain unnamed.

## Names and evidence

- `0x0000833c` — `expand_scan_code_masks_to_indices` (110 bytes): walks input bytes as bit masks and writes set-bit-derived indices into a six-entry output; for an input count greater than six it fills all six output entries with `1`. The output is not named as a bitmap because the raw code stores indices.
- `0x000090a0` — `find_highest_eligible_slot` (50 bytes): begins with the lower bound returned by `0x9064`, scans candidate slots down from 3, skips `0xff`, applies `0x9094`, and returns the lookup result for the first eligible value.
- `0x00009134` — `update_binding_record_and_mark_dirty` (128 bytes): bounds-checks two indices, resolves a 12-byte record, compares it with supplied fields, and on change sets the corresponding dirty bit and writes three words.
- `0x000091fc` — `assign_first_unused_index_to_free_slot` (74 bytes): scans four slots for `0xff`, computes the lowest unused index in the 0–3 bitset, stores that index in the free slot, and returns the slot; returns `-28` if full.
- `0x00009308` — `validate_binding_flags_and_slot_pairs` (70 bytes): verifies the four groups of 68 flags contain no set bit, compares paired slot bytes, and returns `0` only when all groups validate.
- `0x00009564` — `select_and_apply_key_binding` (116 bytes): optionally stores a selected pointer, scans candidate slots downward, checks availability and eligibility, then invokes `0x173b4` with the selected slot and parameters; returns its result or `-134` if none qualifies.

The exact raw ranges were disassembled from the pinned binary. No upstream/vendor/RTOS identity is asserted. Caller evidence was not established for several helpers; their labels describe their own raw mechanics.

## Verification and limits

Final combined validation is recorded in `docs/ROUNDS58-65-VALIDATION.md`. The 918-entry denominator remains unproven as a complete raw function census. Hardware metrics remain 15/38 normal-mode commands confirmed live, 259,584/262,144 flash bytes backed up and hash-verified, and 0/10 write-class operations tested.
