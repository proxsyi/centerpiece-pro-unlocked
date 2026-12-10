# Round 57: selector forwarding and indexed-flag dispatch

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Three previously unnamed catalog entries received local behavior names from exact Thumb instructions, confirmed boundaries, and direct callers. Coverage before regeneration is **561/918 (61.11%)**; **357** current catalog entries remain unnamed.

## Names and evidence

- `0x00015d0c` — `forward_arguments_with_selector_3` (32 bytes): constructs a call to `0x15c90` with selector `3` in `r0`, the original `r0–r2` shifted into `r1–r3`, the original `r3` as the first stack argument, and the low bytes of the first two incoming stack words as the next outgoing stack arguments. Raw callers are `0xea66` and `0xea7e`.
- `0x00015dca` — `dispatch_by_indexed_flag` (26 bytes): reads the object pointer from the first descriptor word, forms `1 << descriptor[4]`, and tests that bit in the word reached through object offset `+0x10`. It loads the callback table through object offset `+8`, selecting slot `+0x10` when the bit is clear and slot `+0x0c` when set, then tail-branches to the selected callback. Raw callers `0x571c`, `0x5722`, and `0x572c` are within `0x56ec`.
- `0x00015de4` — `update_indexed_flag_and_dispatch` (42 bytes): combines the descriptor halfword at `+6` with incoming `r1`; uses bit 0 of that combined value to set or clear `1 << descriptor[4]` in the word reached through object offset `+0x10`; then tail-branches through callback-table slot zero at object offset `+8`, with the object, index, and combined flags in `r0–r2`. Raw callers `0x56f6`, `0x5702`, `0x570c`, and `0x5716` are within `0x56ec`.

## Verification and limits

`python3 tools/progress.py` reported **561/918 (61.11%)**. Source/manifest reconciliation found **918 manifest rows and 918 source headers**, with no missing or extra addresses, no name mismatches, no duplicate addresses, and sorted manifest entries. The unit test passed (1/1), `git diff --check` passed, and treemap generation covered 21 modules. Hardware metrics remain 15/38 normal-mode commands confirmed live, 259,584/262,144 flash bytes backed up and hash-verified, and 0/10 write-class operations tested. No device interaction, firmware build, flash, reset, commit, or push occurred.
