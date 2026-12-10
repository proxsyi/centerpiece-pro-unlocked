# Round 196 — corrected `FUN_00009a80` ABI and renamed to `dispatch_tagged_event_0x22208`

## Problem

`FUN_00009a80` had a stale decompiled body modeled as `void(void)` — no visible
arguments — carried forward from an earlier automated pass. Every known call
site (three in `src/rpc_registry.c`, two added in Rounds 189/194 in
`src/module_00006000_00007fff.c`) passed two plain arguments, e.g.
`FUN_00009a80(0x10005,local_30)` and `FUN_00009a80(DAT_000078d0,1)`. This
caller/callee ABI mismatch was flagged as an open item since Round 189.

## Raw evidence

Disassembly of `[0x9a80,0x9aa8)` (40 bytes) shows:

- `push {r0,r1,r2,r3,r4,r5,r6,lr}` — the incoming `r0`/`r1` arguments are
  pushed onto the stack along with scratch registers.
- `stmia.w r3,{r0,r1}` then `ldmia.w r3,{r0,r1}` — the two argument registers
  are copied through the stack (register-renaming artifact of the compiler),
  ending up stored at local offsets `+8` (`param_1`) and `+12` low 16 bits
  (`param_2`, truncated via `strh.w`).
- A literal word `0x22208` (confirmed via `struct.unpack` at `0x9aa8`) is
  written to local offset `+0`; local offset `+4` is zeroed.
- `bl 0x16c38` calls the already-cataloged
  `scan_keyed_callback_entries_from_zero_index`, passing the address of this
  16-byte local record.
- `scan_keyed_callback_entries_from_index` (the function
  `scan_keyed_callback_entries_from_zero_index` tail-calls) matches
  `*param_1` (here, the literal `0x22208`) against a table of keyed
  callback-pointer pairs and, on a match, invokes the matched handler with
  the record's address — letting the handler read back `param_1`/`param_2`
  through the record.

This resolves the function as a two-argument "post a tagged event keyed
`0x22208`, with two payload values, to whichever handler is registered for
that key" dispatcher — not a bodyless `void(void)`.

## Changes

- Renamed `FUN_00009a80` → `dispatch_tagged_event_0x22208` and rewrote its
  body in `src/rpc_registry.c` to reflect the corrected two-argument ABI and
  real local-record construction.
- Updated all 5 known call sites (`src/rpc_registry.c` x3,
  `src/module_00006000_00007fff.c` x2) and `MANIFEST.csv` accordingly.
- Updated the pre-existing Round 189 and Round 194 regression-test
  assertions that referenced the old `FUN_00009a80` spelling.

## Verification

- New focused tests (`tests/test_round196_tagged_event_dispatch.py`): 4/4
  passed, red-first against the raw disassembly and literal/struct layout.
- Full suite: 233/233 passed.
- Official progress: **802/1018 (78.78%)** — a pure rename; the denominator
  is unchanged.
- Manifest/source headers reconcile 1018/1018 exactly, with no duplicates,
  mismatches, or extras.
- Adjacent-predecessor extent sweep unchanged: 563 gaps, 20 overlaps, 31,182
  gap bytes; census remains provisional.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live;
  259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations
  tested.
- `git diff --check`: clean.
- Static/offline only; no device interaction, build, flash/reset, commit,
  push, or deployment.

## Resolved

- Round 189's open item ("`FUN_00009a80`'s stale decompiled body (0-arg
  model) vs real 2-arg call sites") is now resolved.
