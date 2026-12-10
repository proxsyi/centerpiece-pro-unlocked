# Round 174: Tail-Call Dispatcher Boundary Split (0x16cea/0x16d08/0x16d26)

## Summary

Resolved the open lead carried forward from Rounds 172-173: three manifest
rows (`FUN_00016cea` 130B, `FUN_00016d08` 118B, `FUN_00016d26` 128B) were
boundary overclaims. Each is actually a tiny 28-30-byte dispatcher stub
(`ubfx r3,r0,#16,#8; cmp; beq; cmp; beq; mvn r0,#21; bx lr` with two `b.w`
tail branches) whose *existing* decompiled body contained large bitfield/
loop logic that does not correspond to any instruction inside its own raw
extent. That logic actually belongs to the two tail-call targets each stub
branches into — Ghidra had inlined the callees' real bodies under the
caller's claimed range, the same class of bug fixed in Round 163, but
spanning a `b.w` tail-call boundary instead of straight-line fallthrough.

## Evidence

Raw `objdump` of each 28-30-byte stub confirms the dispatcher shape and its
two tail-call targets:

- `0x16cea` (30B): field value 7 -> `b.w 0x847c`; field value 0xc ->
  `b.w 0x8540`; else `mvn r0,#21 (-22); bx lr`.
- `0x16d08` (30B): field value 7 -> `b.w 0x84b8`; field value 0xc ->
  `b.w 0x8574`; else -22.
- `0x16d26` (28B): field value 7 -> `b.w 0x84f8`; field value 0xc ->
  `b.w 0x85ac`; else `movs r0,#0; bx lr`.

Each of the six targets independently ends in its own `bx lr` (or falls
into a short continuation ending `bx lr`/`pop`), confirming they are real,
separate functions, not part of the dispatcher:

| Target | Size | Behavior |
|---|---|---|
| `0x847c` | 50B | in-range (0xe0-0xe7): tail-calls `update_indexed_counter_and_bitfields`; else: set a bit in a per-item bitfield table and increment a counter, return 0 |
| `0x84b8` | 52B | clear-counterpart of `0x847c`; tail-calls `decrement_indexed_count_and_update_status` in-range, else clears the bit and decrements the counter |
| `0x84f8` | 48B | test-counterpart; in-range tail-calls still-uncatalogued `FUN_00008324`, else tests the bitfield bit and returns bool |
| `0x8540` | 46B | registers a 16-bit value into the first free slot of a 6-slot table at `0x8570` |
| `0x8574` | 34B | clears the slot(s) in the 6-slot table at `0x8598` matching a given value |
| `0x85ac` | 30B | tests the 6-slot table at `0x85cc` for a matching value, returns bool |

The three dispatchers' *bodies* were reduced to the genuine 3-way branch;
the inlined logic was moved verbatim (no new logic invented, only relocated
and given its own signature) into the six new rows.

## Open lead carried forward

`FUN_00008324` (tail-call target of the in-range branch of `0x84f8`)
remains uncatalogued. Its logic (`1 << (param_1+0x20 & 0xff)` tested against
a separate global bitmask at `0x8338`) had also been misattributed to the
`0x16d26` dispatcher's body prior to this fix; it is referenced by name
only, not catalogued or bodied in this round.

## Metrics

- Denominator: 990 -> 996 (3 dispatchers already counted; +6 new entries, net +6).
- Coverage: 754/990 (76.16%) -> 763/996 (76.61%).
- Overlaps: 27 -> 24 (the three oversized dispatcher claims no longer
  overlap their own tail-call targets' real addresses).
- Gap bytes: 32,880 -> 32,620 (the six targets' real bytes are now
  accounted for instead of floating in an ambiguous zone).
- Full test suite: 145/145 passing.
- Manifest/source reconciliation: 996/996, zero mismatches.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Treemap: 21 modules (unchanged module count).

## Files touched

- `MANIFEST.csv` — 3 rows shrunk, 6 rows added.
- `src/module_00016000_00017fff.c` — 3 dispatcher bodies corrected.
- `src/module_00008000_00009fff.c` — 6 new function bodies added.
- `tests/test_dispatcher_tailcall_split_round174.py` — new regression test (6/6).
- `tests/test_hid_record_lookup_and_dispatch_round172.py`,
  `tests/test_fun00016cea_cluster_split_round173.py` — updated to reflect
  this round's resolution of the open lead they had documented.
