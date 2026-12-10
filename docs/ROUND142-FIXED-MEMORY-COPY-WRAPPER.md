# Round 142 — fixed memory-copy wrapper at `0x40fc`

## Result

Renamed the existing 16-byte entry at `0x40fc` to `copy_0x1710_bytes_from_0x4001680_to_0x20007d50` and corrected its source ABI/model. Raw code loads destination `0x20007d50` into `r0`, source `0x4001680` into `r1`, and length `0x1710` into `r2`, then calls `copy_bytes` at `0x1de88`. The callee copies bytes forward and preserves the destination in `r0`; the wrapper restores the saved link and returns with that same `r0` value. The source model now uses destination/source ordering, removes fabricated extra arguments, and returns the destination pointer.

## Boundaries and caller evidence

The exact entry extent is `[0x40fc,0x410c)`. It contains `push {r3,lr}`, `movw r2,#0x1710`, PC-relative loads of `r1`/`r0`, `bl 0x1de88`, and `pop {r3,pc}`. The two following little-endian pool words are at `0x410c` (`0x04001680`) and `0x4110` (`0x20007d50`); they are outside the entry extent. The existing `copy_bytes` callee is cataloged separately at `0x1de88` (26 bytes).

A full-image raw scan found one direct `BL` to `0x40fc`, at `0x6e84`, within cataloged entry `[0x6d88,0x6f42)`. The caller invokes the wrapper after its state check and proceeds to a separate call at `0x6e88`; it does not consume the wrapper's returned `r0`. No runtime behavior or meaning of the source memory region is inferred from these static addresses.

## Validation and limits

- Focused Round 142 tests: 3/3 passed. They verify the manifest name/extent, literal words, raw call sequence, sole full-image caller and catalog containment, and source return model.
- Full repository suite: 29/29 passed.
- Progress generator: 711/979 (72.63%); 268 unnamed. Provisional 75% threshold is 735, requiring 24 more generator-counted names. Excluding 14 `thunk_FUN_########` placeholders, the strict tally is 697/979.
- Treemap generated for 21 modules; `git diff --check` clean.
- Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, or deployment. The overall raw function census and denominator remain provisional.
