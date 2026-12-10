# Round 186 — zero-argument context initialization wrapper

## Boundary and raw behavior

Catalogued `0x760c` as `initialize_global_state_if_argument_is_zero`, 32 bytes, exact extent `[0x760c,0x762c)`. Its prologue saves `r3`, `r4`, `r5`, and `lr`; the next independently cataloged entry at `0x7630` starts with a separate prologue. The literal at `0x762c` is outside this extent and resolves to `0x00020878`.

Raw Thumb control flow establishes:

- If incoming `r0` is nonzero, return `-22` (`mvn.w r4,#21`, then the common return path).
- If incoming `r0` is zero, call `0x758c` with `r0=0x20878`.
- Preserve and return that call's status. When it is nonnegative, call `0x74f4` with `r0=0`; the helper's return is overwritten by the saved status.

The label describes the guarded initialization flow; the bodies/roles of `0x758c` and `0x74f4` remain under separate reconstruction and are not assigned semantic names here.

## Caller evidence and limits

The cataloged caller `handle_selected_setting_exact_name_match` (`0x7630`) loads `0x20001218`, reads its byte into `r0`, calls `0x760c` at `0x765a`, then returns the resulting `r0`. Source call and regression assertions now match that setup and status propagation.

A full raw scan also finds a second direct `BL` at `0x7cd2`. It falls within an uncatalogued code interval beginning at `0x7ca0`; that caller's full extent has not been reconciled, so it remains a lead and is not counted as a verified caller. Separately, `0x758c` still contains the unresolved call at `0x75c2` to `0x168ca`; this round does not claim that target or its caller is cataloged.

## Follow-up — Round 187

`0x758c` and its `0x168ca` target are now separately catalogued and tested; the call at `0x75c2` has a bounded caller. The `0x7cd2` site remains in the uncatalogued `0x7ca0` interval and is still excluded from verified caller totals.

## Follow-up — Round 189

`0x7ca0` is now catalogued as `build_selected_setting_status_record_and_emit_telemetry`; the `0x7cd2` call to `0x760c` is its internal call, not an external caller gap.

## Verification

- Focused Round 186 and updated Round 182 tests: 8/8 passed.
- Full suite: 199/199 passed.
- Official progress: **787/1006 (78.23%)**, with **219 unnamed**.
- Manifest/source headers reconcile 1006/1006 with no duplicate addresses, mismatches, or extra headers.
- Adjacent-predecessor extent sweep: 554 gaps, 20 overlaps, 31,908 uncovered bytes; census remains provisional.
- Existing address-order inversions remain untouched: manifest `0x84f8 → 0x833c`; source `module_00008000_00009fff.c` `0x85ac → 0x8324`; source `module_0000e000_0000ffff.c` `0xfc60 → 0xfbd0 → 0xfb30`.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations tested.
- Static/offline only; no device interaction, build, flash/reset, commit, push, or deployment.
