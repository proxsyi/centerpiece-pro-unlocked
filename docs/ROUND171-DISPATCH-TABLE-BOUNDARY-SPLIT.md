# Round 171 — Split a 246-byte boundary overclaim into 7 real functions

## Finding

`FUN_000171fa` had been catalogued as a single 246-byte function `[0x171fa,0x172f0)`. Raw disassembly shows the real function returns via `bx lr` at `0x17248` (ends `[0x171fa,0x1724a)`, 80 bytes), and a fresh `push {r3,lr}` prologue begins immediately at `0x1724a` — a completely separate, independently table-dispatched function. Walking forward from there turned up **six** more small functions packed into the claimed range, each with its own prologue/epilogue and each independently registered in a function-pointer table (verified: each address appears exactly once as a Thumb function pointer at a distinct table slot in `0x20b90`-`0x20c6c`):

| Address | Size | Table slot | Behavior |
|---|---|---|---|
| `0x171fa` | 80 | `0x20ba0` | Tests a variant byte, dispatches to the already-named `clear_indexed_flag_and_dispatch_if_changed`/`set_indexed_flag_and_dispatch_if_changed` (renamed `dispatch_variant_byte_at_offset4_set_or_clear_flag`) |
| `0x1724a` | 12 | `0x20bec` | Dead-stores `r2`/`r3` to a stack slot about to be deallocated, returns 0 (`return_zero_with_dead_r2_r3_store`) |
| `0x17256` | 26 | `0x20be8` | Calls already-named `invoke_flag_0_for_values_3_to_0_then_flag_1_for_input` with a byte argument, returns 0 |
| `0x17270` | 12 | `0x20c30` | Same dead-store pattern, returns 1 (`return_one_with_dead_r2_r3_store`) |
| `0x1727c` | 12 | `0x20c34` | Byte-identical to `0x17270` |
| `0x17288` | 12 | `0x20c54` | Byte-identical to `0x1724a` |
| `0x17294` | 24 | `0x20c50` | Calls still-uncatalogued `FUN_00009c00`, dead-stores `r2`/`r3`, returns 0 |

The "dead-store" functions perform `stmia.w sp,{r2,r3}` into a stack slot that the immediately following `add sp,#8` deallocates before it is ever read — the only instruction-level-verifiable effect is the return value; the stack write has no observable consequence and is not claimed as meaningful.

All seven are now their own manifest rows at their correct raw extents. No overlaps were introduced; the six new rows are exactly contiguous (`0x1724a` through `0x172ac`).

## Honest accounting of the exposed gap

The function actually at `0x172ac` (previously silently inside the false 246-byte claim, already investigated in a prior round as calling `0x965c`) remains uncatalogued, as does the span up to the next already-named function at `0x17342`. Removing the false 246-byte claim **exposes** this ~164-byte region as a genuine, honest gap rather than a masked one — the adjacent-extent sweep's gap-byte count increases slightly (32,864 → 32,932) as a direct, expected consequence of this correction, not a regression. `0x172ac` remains an open lead for a future round.

## Validation and limits

- Round 171 focused regression tests: 5/5; full suite: 130/130.
- Generated progress: 749/987 (75.89%). Denominator grew by 6 (six new rows); numerator grew by 7 (six new rows plus the corrected/renamed dispatch function).
- Strict non-placeholder count: 747/987.
- Reconciled all 987 manifest rows with 987 source headers across 21 files: zero duplicates, missing/extra records, or name/size mismatches.
- Adjacent-extent sweep: 541 gaps, 27 overlaps, 32,932 gap bytes (small, expected increase — see above).
- Treemap generated for 21 modules; `git diff --check` clean. Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up and hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, or deployment. `0x172ac` and `FUN_00009c00` remain open, documented leads.
