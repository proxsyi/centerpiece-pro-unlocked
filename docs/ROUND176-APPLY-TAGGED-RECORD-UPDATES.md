# Round 176: Closed the Round 172 Open Lead (0x172ac)

## Summary

Catalogued the 150-byte table-registered function at `0x172ac`, left
uncatalogued since Round 172 because its callees had unresolved boundary
problems at the time. All nine callees are now independently named
(resolved across Rounds 172-175), making this a pure control-flow
reconstruction from raw bytes with no new unverified dependency names
required.

## Evidence

`objdump` of `[0x172ac, 0x1733e)` (146 bytes) shows a single function:
`push {r3,r4,r5,lr}` prologue, a tag-checked record lookup via
`return_offset8_if_tag_equals_0x2193c_else_zero` (0x965c), branching on a
flag byte at record offset 10 into two paths that both funnel into the
same three already-named dispatcher pair
(`dispatch_field_value_7_or_12_tailcall_pair_else_{minus22,minus22_at_0x16d08,zero}`),
then two more already-named helpers
(`sum_827c_results_for_set_low8_bits` / `sum_82c8_results_for_set_low8_bits`,
`store_input_and_merge_masked_byte` / `clear_fixed_byte_and_remove_mask_bits`),
and finally one or two calls to the already-named `dispatch_selector_7_or_12`
(0x15e0e) before returning 0 via `pop {r3,r4,r5,pc}`. Table registration at
slot `0x20c6c` (verified in Round 172) still points at this address.

Immediately following it, `[0x1733e, 0x17342)` (4 bytes) is a separate,
trivial `movs r0,#0; bx lr` stub, named `return_zero_0x1733e` following the
existing `return_zero_0x<addr>` convention for this pattern.

Named the main function `apply_tagged_record_updates_and_notify_selector` —
behaviorally descriptive without asserting unverified protocol semantics
for the record's fields.

## Metrics

- Denominator: 997 -> 999 (+2: main function and its neighbor stub).
- Coverage: 764/997 (76.63%) -> 766/999 (76.68%).
- Full test suite: 155/155 passing.
- Manifest/source reconciliation: 999/999, zero mismatches.
- Adjacent-extent sweep: overlaps unchanged at 24; gap bytes 32,600 -> 32,450
  (150 bytes previously floating in the gap this lead created are now
  accounted for).
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Treemap: 21 modules (unchanged).

## Files touched

- `MANIFEST.csv` — 2 new rows.
- `src/module_00016000_00017fff.c` — 2 new function bodies.
- `src/module_00008000_00009fff.c` — corrected the Round 172 doc comment
  describing this as an open lead.
- `tests/test_round176_record_dispatcher_172ac.py` — new regression test (6/6).
- `tests/test_hid_record_lookup_and_dispatch_round172.py` — updated to
  confirm this round's resolution instead of documenting the open lead.

## Remaining open leads (carried forward, unchanged)

- `FUN_0000fc60` mutually-jumping multi-block cluster (Round 166).
- SVC #2 ABI question for `set_base_priority_zero_then_software_interrupt_2` (Round 169).
- No new leads surfaced this round.
