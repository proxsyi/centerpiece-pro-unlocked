# Round 143 — shifted event-wait tail wrapper at `0x1dcb8`

## Result

Renamed the six-byte entry at `0x1dcb8` to `shift_r2_left_once_then_tailcall_k_event_wait_internal` and corrected its ABI model. The exact raw body is `LSLS r2,r2,#1; B.W 0x1dbfc`: it doubles the third argument, tail-branches to the cataloged 132-byte `k_event_wait_internal`, and returns the target's `r0` status unchanged.

## ABI and caller evidence

The wrapper does not adjust `sp` or alter `r0`, `r1`, `r3`, or either stack argument. Its source model now forwards all six target arguments, transforms only `r2`, and returns the target status. The caller's two timeout words are set to `0xffffffff` and stored at `[sp]`/`[sp+4]` immediately before the call; the source call now forwards `uVar6`/`uVar7` accordingly. At the caller site `r3` is not explicitly set; raw `k_event_wait_internal` does not consume its incoming `r3`, so the source pseudocode uses zero for that unused parameter. This is a modeling placeholder, not a claim about the live register value.

A full-image raw scan found exactly one direct `BL`, at `0xa13c`, within cataloged caller `[0xa05c,0xa146)`. After the wrapper returns, the caller resets `r2`, `r3`, and `r0` before a separate call; it does not consume the wrapper result.

## Validation and limits

- Focused Round 143 tests: 3/3 passed, covering raw instructions, six-argument/return source model, exact direct-caller count, and manifest/source containment.
- Full repository suite: 32/32 passed.
- Progress generator: 712/979 (72.73%); 267 unnamed. Provisional 75% threshold is 735, requiring 23 more generator-counted names. Excluding 14 `thunk_FUN_########` placeholders, strict tally is 698/979.
- Treemap generated for 21 modules; manifest/source reconciliation: 979/979, no missing/extra/duplicate entries or name/size mismatches; `git diff --check` clean.
- Adjacent extent census remains provisional: 543 gaps, 29 overlaps, 33,624 gap bytes.
- Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 live commands, 259,584/262,144 bytes backed up/hash-verified, and 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, deployment, or Photon message. The complete raw function census and denominator remain provisional.
