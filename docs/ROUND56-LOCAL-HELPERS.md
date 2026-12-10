# Round 56: formatted I/O wrappers and record submission

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Five previously unnamed catalog entries received local behavior names, and the sized-output wrapper's termination pointer was corrected from raw Thumb. Coverage before regeneration is **558/918 (60.78%)**; **360** current catalog entries remain unnamed.

## Names and evidence

- `0x000149b4` — `call_145b0_then_copy_optional_field_14` (30 bytes): forwards incoming register arguments and two incoming stack words to `0x145b0`. If the third incoming stack word is a nonnull output pointer, copies the word at offset `+0x14` from the object reached through a global pointer at `+8` to that output. Raw caller `0x193e` is in `0x1858`.
- `0x00014f94` — `format_into_sized_buffer_and_terminate_current_pointer` (82 bytes): creates a 28-byte callback context, starts its output cursor at `dst`, and bounds the end to `dst + min(size, 0x80000000) - 1` for nonzero size. After calling `0x15144`, if size is nonzero, writes NUL through the context's updated cursor. Raw Thumb showed that `0x15144` updates the current-cursor field at context offset `+0x10`; the previous pseudocode incorrectly nulled the original destination. Callers include `0x4b1e` and `0x4cd2`.
- `0x00014fec` — `format_into_buffer_and_terminate_at_count` (74 bytes): uses a callback context ending at `dst + 0x7fffffff`; calls `0x15144` and, only for a nonnegative count, stores NUL at `dst + count`. Raw callers include `0x3028` and four sites in `keymap_flush_dirty_bindings`.
- `0x0001503c` — `scan_formatted_input_with_context` (58 bytes): creates and zeroes a 28-byte input context, sets its mode byte at `+2` to `1`, stores the supplied input pointer at `+0x10`, then calls `0x155d0` with the format and variadic cursor. Raw caller `0x4e5e` is in `0x4d9c`.
- `0x00015d2c` — `build_0604_record_and_submit` (42 bytes): writes tag `0x0604` at record offset `0`, byte length `4` at offset `2`, one byte from the first argument at offset `3`, and two halfwords at offsets `4` and `6`; submits the stack record through `0x4324`. Raw caller `0x3866` is in `0x3798`. The fields' higher-level meanings are unresolved.

## Verification and limits

`python3 tools/progress.py` reported **558/918 (60.78%)**. Source/manifest reconciliation found **918 manifest rows and 918 source headers**, with no missing or extra addresses, no name mismatches, no duplicate addresses, and sorted manifest entries. The unit test passed (1/1), `git diff --check` passed, and treemap generation covered 21 modules. Hardware metrics remain 15/38 normal-mode commands confirmed live, 259,584/262,144 flash bytes backed up and hash-verified, and 0/10 write-class operations tested. No device interaction, firmware build, flash, reset, commit, or push occurred.
