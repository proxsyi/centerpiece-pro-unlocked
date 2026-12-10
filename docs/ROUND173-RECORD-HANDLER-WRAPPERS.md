# Round 173 — Named a record-handler cluster; sharpened the overlap lead found in Round 172

## Named this round

`0x16d42` (94 bytes, `FUN_00016d42`) renamed to `build_record_and_invoke_handler_at_0x9624`; its existing decompiled body already matched raw bytes exactly, so only the name needed fixing.

Three further small wrapper functions immediately follow it, newly discovered and catalogued (all three independently registered in a function-pointer table, verified via distinct table slots):

| Address | Size | Table slot | Behavior |
|---|---|---|---|
| `0x16da0` | 20 | `0x20a30` | Loads `*(param_1+4)` as the record pointer, sets flag `r1=0`, tail-branches into `build_record_and_invoke_handler_at_0x9624` (`tailcall_record_handler_with_flag_0_and_offset4_as_r0`) |
| `0x16db4` | 20 | `0x20a2c` | Byte-identical except `r1=1` (`tailcall_record_handler_with_flag_1_and_offset4_as_r0`) |
| `0x16dc8` | 12 | `0x20a78` | Byte-identical to the Round 171 dead-store return-0 pattern (`return_zero_with_dead_r2_r3_store_at_0x16dc8`) |

## Sharpened open lead (not fixed this round): the real shape of the overlap bug from Round 172

Round 172 flagged `FUN_00016cea`'s 130-byte manifest row as "hiding at least three independent functions." Tracing it further this round shows the bug is more specific and more interesting than a simple boundary overclaim:

- The raw bytes at `0x16cea`, `0x16d08`, and `0x16d26` are each genuinely small (28-30 byte) dispatcher stubs: extract a byte field via `ubfx`, compare against `7` or `12`, and either `bx lr` with an error/zero return or tail-branch (`b.w`) into one of two external targets (`0x847c`/`0x8540` for the first stub, `0x84b8`/`0x8574` for the second, `0x84f8`/`0x85ac` for the third).
- The *existing* decompiled source bodies for these three manifest rows, however, contain large, detailed logic — bitfield manipulation on `DAT_000084b0`/`DAT_000084f0`-style arrays, indexed loops over six-element tables — that does not correspond to any instruction in the raw 28-30 byte stub extents.
- This strongly suggests Ghidra inlined the real bodies of the tail-call targets (`0x847c`, `0x8540`, `0x84b8`, `0x8574`, `0x84f8`, `0x85ac`) into the dispatcher's pseudocode and then reported the combined result under the dispatcher's own (much larger) claimed extent — the same class of bug fixed in Round 163 (tail-call folding), but here spanning a `b.w` Thumb tail-branch boundary rather than a direct fallthrough, and with three independent stubs sharing the pattern.

Resolving this correctly requires first determining the real extents of `0x847c`, `0x8540`, `0x84b8`, `0x8574`, `0x84f8`, and `0x85ac` as independent functions. That is left for a future round; this round only records and verifies the facts (raw stub bytes, tail-branch targets, and the three existing overlapping row sizes) rather than attempting a fix.

## Validation and limits

- Round 173 focused regression tests: 5/5 (covering the rename, the three new wrappers, and the sharpened open lead as verified facts); full suite: 139/139.
- Generated progress: 754/990 (76.16%).
- Strict non-placeholder count: 752/990.
- Reconciled all 990 manifest rows with 990 source headers across 21 files: zero duplicates, missing/extra records, or name/size mismatches.
- Adjacent-extent sweep: 541 gaps, 27 overlaps (unchanged — the three-way overlap cluster from the open lead remains among them), 32,880 gap bytes (down from 32,932).
- Treemap generated for 21 modules; `git diff --check` clean. Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up and hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, or deployment. The `0x16cea`/`0x16d08`/`0x16d26` overlap cluster and its six tail-call targets remain an open, documented lead.
