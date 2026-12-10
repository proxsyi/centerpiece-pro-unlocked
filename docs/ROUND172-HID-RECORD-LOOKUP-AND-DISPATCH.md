# Round 172 — Named a tag-check helper; documented two open leads rather than guessing

## Named this round

`0x965c` (14 bytes): `ldr r2,[r0]; ldr r3,[pc,#12]→0x2193c; cmp r2,r3; ite eq; addeq r0,#8; movne r0,#0; bx lr`. Compares the word at `*param_1` against the fixed literal `0x2193c`; on match returns `param_1+8`, otherwise `NULL`. The existing decompiled body already matched this exactly. Renamed to `return_offset8_if_tag_equals_0x2193c_else_zero` — a purely behavioral name; the `0x2193c` value is reported as a verified literal, not asserted to be a "type tag" in any broader protocol sense, since that is not independently confirmed.

## Open lead 1 (not named this round): the 150-byte function at `0x172ac`

While tracing `0x965c`'s callers, found that the function occupying `[0x172ac,0x17342)` (150 bytes, left uncatalogued by Round 171's split since it was already investigated once before) is a single, separately table-registered entry (table slot `0x20c6c`, consistent with the Round 171 table cluster) that calls `return_offset8_if_tag_equals_0x2193c_else_zero` and then branches on fields of the returned record, including a range check against `0xe0`-`0xe7`. Its control flow has multiple converging branches (two entry paths share a tail block), and several of its callees (`FUN_00016cea`, `FUN_00016d08`, `FUN_00016d26`) turned out to have their own unresolved boundary problem (see lead 2 below). Rather than hand-derive and commit a pseudocode body for this control flow without being able to mechanically verify it, this function is left uncatalogued and documented as an open lead with its address, extent, and table registration recorded for a future round.

## Open lead 2 (not fixed this round): `FUN_00016cea`'s manifest row is itself a boundary overclaim

Investigating lead 1's callees surfaced a second, independent boundary bug: the existing manifest row for `FUN_00016cea` claims 130 bytes (`[0x16cea,0x16d6c)`), but raw disassembly shows at least **three** separate 24-28 byte functions, each ending in its own `bx lr`, packed into that span (`0x16cea`, `0x16d08`, `0x16d26`), followed by a fourth, larger function beginning at `0x16d42` whose own extent has not yet been determined. This is the same class of bug fixed in Round 171 (and, separately, Round 163), recurring in a different region. It is documented here as a concrete, high-confidence lead for the next round rather than fixed now, since fully resolving it requires determining the fourth function's true end first.

## Validation and limits

- Round 172 focused regression tests: 4/4 (covering the tag-check rename and both open leads as documented facts); full suite: 134/134.
- Generated progress: 750/987 (75.99%).
- Strict non-placeholder count: 748/987.
- Reconciled all 987 manifest rows with 987 source headers across 21 files: zero duplicates, missing/extra records, or name/size mismatches.
- Adjacent-extent sweep unchanged (rename only, no extent change): 541 gaps, 27 overlaps, 32,932 gap bytes.
- Treemap generated for 21 modules; `git diff --check` clean. Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up and hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, or deployment. `0x172ac` and `FUN_00016cea`'s true sub-function boundaries remain open, documented leads for the next round.
