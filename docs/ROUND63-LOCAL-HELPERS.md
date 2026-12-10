# Round 63: word-and-byte lookup dispatch

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Named `0x000173b4` as `lookup_by_word_and_byte_then_dispatch` and corrected its return type. Coverage advances from 591 to **592/918 (64.49%)**, with **326** current catalog entries unnamed.

## Evidence

The manifest range is 58 bytes (`0x173b4–0x173ed`). Exact Thumb disassembly shows the routine masks `r2` to a byte, calls `0x90f0` with `r1` and that low byte, saves the lookup result, then calls `0x16aa4` with the lookup result and rearranged incoming arguments. It returns the `0x16aa4` result in `r0`; the source's prior `void` signature discarded it.

Raw caller `0x9564` (`0x9564–0x95d7`) calls the function at `0x95c6` after setting `r0` to its context, `r1` to a selected table byte, `r2` to the loop index, and `r3` to a caller argument. The caller tests `r0` after return, confirming status propagation. The label describes the visible lookup-and-forward mechanics only; the internals and identity of `0x16aa4` remain outside this name.
