# Round 169 — Fixed a genuine decompiler body-merge bug and named the helper

## Finding

`FUN_00018094` at `[0x18094,0x180a0)` (12 bytes) is a straight-line sequence with **no branch, compare, or call instruction**: `eors r0,r0` (zero `r0`), `msr BASEPRI,r0` (lower the interrupt-priority mask to 0), `mov.w r0,#2`, `svc 2`. The existing decompiled body, however, additionally contained an `isCurrentModePrivileged()` check, a `SystemInit(2)` call, and a `_DAT_40000308 = 0x4000000` store — none of which correspond to any instruction inside this 12-byte extent.

Those three extra statements are an **exact match** for the body of the very next function, `FUN_000180a0` (`[0x180a0,0x180b4)`, 20 bytes, already identified in Round 160 as calling `SystemInit` via a pass-through-`r0` chain and then writing `0x4000000` to `_DAT_40000308`). This is a decompiler body-merge artifact — the pseudocode for `0x18094` absorbed the tail of the adjacent, separately-reachable function — not a real control-flow fact. Corrected the body to contain only the two statements that match the raw bytes (`setBasePriority(0); software_interrupt(2);`), leaving `FUN_000180a0`'s own body untouched and already-correct.

Renamed the corrected function to `set_base_priority_zero_then_software_interrupt_2`, describing only the verified raw operations. Its sole direct caller (`FUN_0001dcc0` at `0x1dcc0`) was updated to the new name.

## Open ABI question (documented, not resolved)

The sole caller consumes this function's result as part of a 64-bit value (`uVar3` combined with `extraout_r2`), suggesting the underlying SVC #2 handler may return a value that the current `void` signature does not model. Resolving this would require tracing the SVC dispatch table's handler for selector 2, which is out of scope for this round. The discrepancy is noted in a source comment rather than guessed at.

## Validation and limits

- Round 169 focused regression tests: 4/4; full suite: 121/121.
- Generated progress: 740/981 (75.43%).
- Strict non-placeholder count: 738/981.
- Reconciled all 981 manifest rows with 981 source headers across 21 files: zero duplicates, missing/extra records, or name/size mismatches.
- Adjacent-extent sweep unchanged (this was a body-content fix, not an extent change): 541 gaps, 27 overlaps, 32,864 gap bytes.
- Treemap generated for 21 modules; `git diff --check` clean. Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up and hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, or deployment. The SVC #2 return-value ABI question remains an open, documented lead.
