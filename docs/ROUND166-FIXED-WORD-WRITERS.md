# Round 166 — Two fixed-register-field writers

## `0x1abf8`: fixed-word write to `0x40000220`

Raw code at `[0x1abf8,0x1ac06)` (14 bytes) loads `0x40000000`, writes constant `0x800` to offset `+0x220` (absolute `0x40000220`), and returns — ignoring any incoming argument. This is structurally identical to the already-cataloged `write_word_0x800_to_0x40000240` (`0x1ac14`, Round 146), differing only in the target offset. The existing decompiled source body already modeled this correctly (`_DAT_40000220 = 0x800;`); only the placeholder name needed correcting. Renamed to `write_word_0x800_to_0x40000220`. A full-image scan found 4 direct callers, all inside already-cataloged functions, and all were updated.

## `0x1ac06`: packed-value indexed word store

Raw code at `[0x1ac06,0x1ac14)` (14 bytes): `ubfx r3,r2,#0,#20` (extract the low 20 bits of the third argument as the value to store), `add.w r0,r0,r1,lsl#2` (compute `base + index*4`), `lsrs r2,r2,#20` (extract the high 12 bits of the third argument as an additional byte offset), `str r3,[r0,r2]`. The existing decompiled body already modeled this exactly (`*(uint *)(param_1 + param_2 * 4 + (param_3 >> 0x14)) = param_3 & 0xfffff;`); only the placeholder name needed correcting. Renamed to `store_masked_low20_value_with_high12_byte_offset_at_indexed_word`. Four call sites across three already-cataloged functions were updated; all pass small values (`0xd`, `0x10`, and runtime-computed fields) whose high-12-bit offset component is 0 in every observed call, so the additional byte-offset behavior is verified from raw instructions, not from any observed nonzero use.

## Investigated but not fixed this round

Looked into `FUN_0000fc60` (claimed 390 bytes, overlapping the already-cataloged `SystemCoreClockUpdate`) as a candidate for the same kind of fix as Round 163. Raw tracing showed this is **not** a simple tail-call fold: the decompiled body references internal labels at addresses before `0xfc60` (e.g. `0xfbcc`, `0xfbea`, `0xfbf6`, `0xfc08`, `0xfc3a`), inside the gap `[0xfb30,0xfc60)` that follows the already-cataloged `CLOCK_EnableUsbhs0DeviceClock` (whose own extent is itself short by 6 bytes — it ends with `bx lr` at `0xfb28`, followed by a nop and its own literal pool through `0xfb30`, not the claimed 42 bytes ending at `0xfb2a`). The region `[0xfb30,0xfcd0)` resolves into at least two separate, mutually-jumping code blocks (`[0xfb30,0xfbd0)` and `[0xfbd0,0xfc60)`) with push/pop balance that is not yet fully traced, plus `0xfc60` itself, which has three independent direct callers (`0x4188`, `0x4220`, `0xc664`) and so is a genuine, separately-reachable entry point despite sharing tail logic with the other blocks. Splitting this correctly needs a full register/stack-balance trace across the whole cluster. No source or manifest changes were made for this candidate; it remains an open, documented lead rather than a guessed fix.

## Validation and limits

- Round 166 focused regression tests: 4/4; full suite: 110/110.
- Generated progress: 738/981 (75.23%).
- Strict non-placeholder count: 724/981, excluding 14 `thunk_FUN_########` labels.
- Reconciled all 981 manifest rows with 981 source headers across 21 files: zero duplicates, missing/extra records, or name/size mismatches.
- Adjacent-extent sweep unchanged this round: 541 gaps, 27 overlaps, 32,864 gap bytes (the `FUN_0000fc60` overlap and `CLOCK_EnableUsbhs0DeviceClock` undersize remain open and are among the tracked 27 overlaps).
- Treemap generated for 21 modules; `git diff --check` clean. Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up and hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, or deployment. The `FUN_0000fc60`/`CLOCK_EnableUsbhs0DeviceClock`/`[0xfb30,0xfc60)` cluster remains an open lead for a future round with dedicated register/stack tracing.
