# Round 160 — `r0` pass-through leaf at `0x1a788`

## Reconstructed behavior

The exact two-byte extent is `[0x1a788,0x1a78a)`. Firmware bytes `70 47` decode as `BX LR`: the leaf returns the incoming `r0` unchanged and performs no data access. The next cataloged entry, `LPADC_Init`, starts at `0x1a78a` (its first bytes are `4f f0 80 43`); neither boundary was extended.

The source and manifest now name the leaf `pass_through_r0`, modeled as `uint pass_through_r0(uint incoming_r0) { return incoming_r0; }`.

## Caller and return-flow evidence

A full-image direct-`BL` scan found one call to `0x1a788`, at `0xfff4` inside `SystemInit` `[0xffb4,0xfffa)`. `SystemInit` leaves its entry `r0` untouched before that call and then returns with `pop {r3,pc}`. Its only direct caller is at `0x180a2` inside `FUN_000180a0` `[0x180a0,0x180b4)`; that wrapper also leaves `r0` untouched and returns it. The wrapper's only direct caller is at `0xbe8c` inside `FUN_0000be8c` `[0xbe8c,0xbed6)`, where the next instruction at `0xbe90` sets `r0=32` before `r0` is used to write `BASEPRI` at `0xbe92`. Thus this statically mapped direct-call chain does not observe the pass-through result. This supports the existing `SystemInit` source call's `0U` as an observationally irrelevant placeholder, not as the observed register value.

The decompiler's source body for `FUN_0000be8c` is not instruction-for-instruction consistent with its raw entry after the call; the return-clobber conclusion above comes from raw instructions only. The chain proves direct-call and register-flow facts, not runtime reachability or a higher-level purpose for the leaf.

## Validation and limits

- Round 160 focused regression tests: 4/4; full suite: 84/84.
- Generated progress: 730/980 (74.49%), 250 unnamed; five additional names reach the provisional 735 threshold. Strict non-placeholder count: 716/980, excluding 14 `thunk_FUN_########` labels.
- Reconciled all 980 manifest rows with 980 headers across 21 source files: no duplicate addresses, missing/extra records, name/size mismatches, or source-order errors. The adjacent-extent sweep remains provisional: 544 gaps, 28 overlaps, 33,542 gap bytes.
- Treemap generated for 21 modules; `git diff --check` clean at the verification point. Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up and hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, deployment, or Photon message. The raw function census and denominator remain provisional.
