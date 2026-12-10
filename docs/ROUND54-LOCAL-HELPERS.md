# Round 54: rule-table pair matcher and optional tail-call

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Two more previously unnamed catalog entries received local behavior names from raw Thumb, confirmed extents, and direct callers. Current coverage before regenerating progress: **549/918 (59.80%)**; **369** catalog entries remain unnamed.

## Names and evidence

- `0x00016b94` — `match_pair_against_rule_table` (100 bytes): accepts a two-value query and an outer table. Each outer entry is 16 bytes and contains two `(rule_count, rule_pointer)` pairs. For an entry it checks the first query value with `0x16b2e`; only a match (or an empty first rule list with a zero query value) proceeds to the second value. A successful second check returns `0`. A null/empty outer table returns `0` only when both values are zero, otherwise `-19`; exhausting a nonempty table returns `-22`. Raw direct calls to `0x16b2e` are at `0x16bbc` and `0x16bd0`; caller `0x16c20` is in `0x16bf8`.
- `0x00016c8c` — `tailcall_slot_08_or_return_minus134` (14 bytes): loads a nested callback from `[r0+8]` then `[table+8]`; tail-branches to it when nonnull and otherwise returns `-134`. Raw callers `0x8204` and `0x8254` are in `advance_if_first_word_matches`.

## Outstanding boundary discrepancy

Raw Thumb confirms `0x17364` and `0x1736a` are six-byte wrappers that set `r1` to `1` or `0` and tail-branch to `0x8e74`. Their current decompiler pseudocode instead duplicates a much larger body, so it does not match their manifest extents or raw instructions. The shared target `0x8e74` and subsequent target `0x95e4` remain absent from the source/manifest census; the caller/stack ABI and full target bodies still require reconciliation. This round deliberately did not preserve the duplicated pseudocode as verified behavior or assign those wrappers local names. Coverage remains a percentage of the current 918-entry catalog, whose completeness is not established.

## Verification and limits

`python3 tools/progress.py` reported **549/918 (59.80%)**. Source/manifest reconciliation found **918 manifest rows and 918 source headers**, with no missing or extra addresses, no name mismatches, no duplicate addresses, and sorted manifest entries. The unit test passed (1/1), `git diff --check` passed, and treemap generation covered 21 modules. Hardware metrics remain 15/38 normal-mode commands confirmed live, 259,584/262,144 flash bytes backed up and hash-verified, and 0/10 write-class operations tested. No device interaction, firmware build, flash, reset, commit, or push occurred.
