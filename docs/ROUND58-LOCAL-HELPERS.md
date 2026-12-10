# Round 58: byte and string comparison helpers

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Six standard byte/string mechanics were assigned local descriptive names. Raw Thumb bodies were independently disassembled from the firmware at the exact manifest addresses and sizes; source pseudocode and boundaries agree for these six entries. Coverage is **567/918 (61.76%)**; **351** current catalog entries remain unnamed.

## Names and observed mechanics

- `0x0001dce6` — `compare_byte_ranges` (32 bytes): compares unsigned bytes over the requested count; returns the first byte difference or zero when equal.
- `0x0001dd06` — `find_character_in_string` (26 bytes): scans a NUL-terminated string and returns the matching position; a NUL search returns the terminator, while a non-NUL miss returns null.
- `0x0001dd20` — `count_initial_chars_present_in_set` (34 bytes): counts the initial bytes of the first string that each occur in the second string.
- `0x0001dd42` — `compare_strings_with_limit` (36 bytes): compares bytes up to the supplied limit, stopping at a mismatch or NUL; a zero limit returns zero.
- `0x0001dd66` — `copy_string_and_zero_fill_remaining` (32 bytes): copies at most the requested number of bytes, stopping after copying NUL; passes the advanced destination cursor, zero fill byte, and remaining count to `0x1ded6`.
- `0x0001dd86` — `count_initial_chars_absent_from_set` (32 bytes): counts the initial bytes of the first string that do not occur in the second string.

Evidence includes exact Thumb instructions for all six bodies: unsigned byte loads and first-difference return at `0x1dce6`; NUL-sensitive scan at `0x1dd06`; nested set-membership loops at `0x1dd20` and `0x1dd86`; bounded NUL-aware comparison at `0x1dd42`; and cursor/remaining-count updates plus zero-fill helper call at `0x1dd66`. No vendor or RTOS identity is asserted.

## Audit leads not applied

The latest read-only sweep found additional candidate names across storage, USB, keymap, timer, and thread-related code. They remain leads until independently checked against exact raw bodies and ABI. In particular, the module `0x1c000–0x1dfff` sweep reported overlapping/ambiguous entries at `0x1d3e4` and `0x1d68e`; this round deliberately did not rename them.

## Verification and limits

At the Round 58 boundary, `python3 tools/progress.py` reported **567/918 (61.76%)**. Reconciliation found 918 manifest rows and 918 source headers with no missing/extra/mismatched addresses, no duplicates, sorted rows, and no incomplete reads. The unit test passed (1/1), `git diff --check` passed, and the treemap covered 21 modules. The final validation after Rounds 59–60 is in `docs/ROUNDS58-60-VALIDATION.md`. The denominator of 918 may be incomplete; unresolved raw shared-tail boundaries remain documented in prior round evidence. Hardware metrics remain 15/38 normal-mode commands confirmed live, 259,584/262,144 flash bytes backed up and hash-verified, and 0/10 write-class operations tested.
