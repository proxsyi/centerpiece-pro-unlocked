# Round 140 — status/count wrapper at `0x1dde8`

## Scope and result

Static/offline reconstruction only. Renamed the existing 20-byte entry at `0x1dde8` to `call_0x1defe_and_increment_u32_at_r1_if_nonnegative_return_status`. Corrected its two-register input ABI and preserved the signed status returned in `r0`. Corrected the cataloged `scan_input_from_format_string` extent from 1,000 to 1,004 bytes after raw branches at `0x159b8` and `0x159ba` were confirmed to target internal blocks; the next entry begins at `0x159bc`. The denominator is unchanged.

## Raw behavior and ABI

The exact extent is `[0x1dde8,0x1ddfc)`. Raw Thumb instructions:

- Save `r4` and `lr`; copy incoming `r1` to `r4`.
- Call `0x1defe` with incoming `r0` as the object pointer.
- Compare its returned `r0` with zero.
- If `r0 >= 0`, increment the 32-bit word at `[r4]` (the incoming pointer in `r1`).
- Restore `r4` and return with `r0` unchanged, so the target status propagates on both paths.

The corrected source model takes an object pointer and an `int *` counter, passes the object to `FUN_0001defe`, increments the counter only for a nonnegative result, and returns that signed result. The raw target at `0x1defe` returns `0xffffffff` on its observed error paths and only has one direct raw caller, at `0x1ddec`; its C return type is now `int`. Its guarded body can invoke a function pointer loaded from object offset `+8`; the callback's identity and registration path are not claimed here.

## Direct callers

A full-image Thumb disassembly found exactly ten direct `BL` sites to `0x1dde8`:

- Nine within the corrected `scan_input_from_format_string` extent `[0x155d0,0x159bc)`: `0x155fe`, `0x15734`, `0x157ea`, `0x15884`, `0x1589e`, `0x158b6`, `0x158e6`, `0x1592e`, and `0x159b0`. Each sets `r0` to the object held in `r8` and `r1` to the local counter at `sp+0x1c` immediately before the call.
- One at `0x1de4c` within cataloged `FUN_0001de42` `[0x1de42,0x1de6c)`, setting `r0=r5` and `r1=r6`.

All ten caller sites lie in exactly one manifest extent. The nine scanner call paths consume the returned status; `FUN_0001de42` propagates it. Source now has ten two-argument calls to the renamed entry and no remaining `FUN_0001dde8` references.

## Coverage metric caveat

`python3 tools/progress.py` reports **709/979 (72.42%)**, with 270 unnamed; the provisional 75% threshold is 735, requiring 26 more names. The current progress classifier excludes only exact `FUN_########` definitions. The reconciled source/manifest headers contain 14 `thunk_FUN_########` labels which that classifier counts as named; excluding those mechanically yields 695/979. The counting rule was not changed, so the official progress snapshot remains comparable with prior rounds. The raw extent census also remains provisional.

## Validation and safety boundary

- Focused Round 140 tests: 5/5 passed.
- Full repository tests: 21/21 passed.
- All 979 manifest rows reconcile to one source header by address, name, and size; no duplicates or source/manifest ordering errors.
- Adjacent-extent sweep: 543 positive gaps, 29 overlaps, 33,624 adjacent-gap bytes; census remains provisional.
- Treemap: 21 modules; `git diff --check` clean.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands confirmed live; 259,584/262,144 bytes backed up and hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, or push. 75% has not been reached; no Photon text was sent.
