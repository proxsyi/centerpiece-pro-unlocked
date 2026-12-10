# Round 64: indexed helper fan-out wrapper

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Named `0x0001738e` as `invoke_flag_0_for_values_3_to_0_then_flag_1_for_input`. Coverage advances to **593/918**; the catalog still has **325** unnamed entries.

## Evidence and caveat

The manifest-sized 38-byte Thumb range (`0x1738e–0x173b3`) pushes `r4,lr`, saves the original `r0`, calls `0x1736a` with values `3`, `2`, `1`, and `0`, then calls `0x17364` with the original `r0`, explicitly sets `r0` to zero, and returns. Exact 6-byte disassemblies of `0x17364` and `0x1736a` show each sets `r1` to `1` or `0` respectively and tail-branches to `0x8e74`.

The two 6-byte wrappers have decompiler bodies that conflict with their raw extents, and the shared target `0x8e74` remains unresolved. This name records only the caller sequence and the raw wrapper flag values; it does not assign semantics to the shared target.

Combined validation is recorded in `docs/ROUNDS58-65-VALIDATION.md`.
