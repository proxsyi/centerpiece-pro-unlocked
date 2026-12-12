# Round 141 — nonreturning halt wrapper at `0x1d248`

## Result

Renamed the existing six-byte entry at `0x1d248` to `invoke_arch_system_halt_noreturn`. The raw body saves `r3`/`lr` and directly calls the existing entry `arch_system_halt` at `0x1d236`. That target masks `BASEPRI` and enters a self-branch loop, so the wrapper does not return on the observed path. Replaced the decompiler's fabricated pointer-copy continuation with the raw call-only model.

## Raw extent and boundaries

The wrapper occupies `[0x1d248,0x1d24e)`:

- `0x1d248: push {r3, lr}`
- `0x1d24a: bl 0x1d236`

Raw bytes are `08 b5 ff f7 f4 ff`. The preceding cataloged entry at `0x1d236` ends at `0x1d248`; a separate cataloged four-byte tail thunk starts at `0x1d24e`. Its branch to `0x1ded6` is not part of the wrapper.

At the Round 141 checkpoint, the manifest extent was `[0x13974,0x13a62)`. Round 249 supersedes that extent: the pinned candidate raw span is `[0x13974,0x139a4)` (48 bytes), with one direct `BL 0x1d248` at `0x1398a`. Its path reaches the call after priority-mask setup and a load. Raw restoration and tail-branch bytes follow the call, but the halt wrapper's target loops forever; the continuation is therefore not established as executed. The old 238-byte source/decompilation range was overlong and mixed later dispatcher decodings into the entry's catalog span.

A second textual source call appears in the Ghidra pseudocode for `thunk_FUN_00013974` at `0x18008`, which branches to the same entry at `0x13974`; it is not a second raw `BL` to `0x1d248`. Both source references now use the verified wrapper name. No broader claim about fatal-path registration or device behavior is made.

## Round 249 follow-up

The corrected candidate model is named `handle_fatal_error_halt_and_abort_thread`, status `raw-reconstructed`. It applies `BASEPRI_MAX` with `0x20`, reads the thread pointer through literal `0x20007d10` plus offset 8, calls the nonreturning halt wrapper, and retains the later raw restoration/tail-call model as an unreachable continuation on that pinned path. The span hash is `768d404d7208d21c65c8c66d15a43f70264ead67cc1465b54db5a0e70def5489`. This candidate bound is not proof of complete symbol ownership or runtime execution; see the Round 249 source capture and regression.

## Coverage, validation, and limits

- Coverage is **710/979 (72.52%)**, with 269 unnamed. The provisional 75% threshold is 735, requiring 25 more names. The strict header tally excluding 14 `thunk_FUN_########` placeholders is 696/979; the existing generator's counting rule was not changed.
- Focused Round 141 tests: 5/5 passed; these assert the manifest extent/name, exact raw bytes, full-image direct caller and catalog containment, source model, and stale-name cleanup.
- Full repository tests: 26/26 passed; treemap: 21 modules.
- All 979 manifest rows reconcile to 979 source headers by address, name, and size; no duplicates, missing/extra entries, or ordering errors.
- Adjacent-extent sweep: 543 gaps, 29 overlaps, 33,624 gap bytes; census remains provisional.
- `git diff --check` clean; firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, or push.
- Coverage and full source/manifest reconciliation are recorded from the final validation run in the changelog and canonical project tracking. The raw function census remains provisional.
