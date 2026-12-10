# Round 175: Closed the FUN_00008324 Open Lead

## Summary

Resolved the single open lead carried forward from Round 174:
`FUN_00008324`, the uncatalogued tail-call target of the in-range branch of
`test_bitfield_bit_or_tailcall_0x8324` (0x84f8).

## Evidence

`objdump` of `[0x8324, 0x8338)` (20 bytes) shows a clean, self-contained
function ending `bx lr`:

```
8324: movs r3, #1
8326: ldr r2, [pc, #16]   @ (0x8338)   ; r2 = word stored at 0x8338 (a pointer)
8328: lsls r3, r0                     ; r3 = 1 << param_1
832a: ldrb r2, [r2, #0]               ; r2 = *pointer  (a flag byte)
832c: uxtb r0, r3                     ; r0 = (uint8)(1 << param_1)
832e: ands r3, r2                     ; r3 = (1 << param_1) & flag_byte
8330: subs r3, r3, r0
8332: negs r0, r3
8334: adcs r0, r3                     ; classic bool(r3==0) idiom -> r0 = (r3==0)
8336: bx lr
```

This is exactly the logic that the pre-Round-174 merged decompiled source
had attributed to `FUN_00016d26` (`uVar2 = 1 << (...); return (uVar2 &
*DAT_00008338) == (uVar2 & 0xff);`), confirming the Round 174 fix's
caller/callee split was correct: the caller (`0x84f8`) pre-computes and
masks the shift amount before tail-calling here, so this function receives
the already-shifted value directly and does not repeat that arithmetic.

Named `test_bit_in_flag_byte_pointed_by_0x8338` — a bit test against a flag
byte reached through a literal-pool pointer at `0x8338`, returning whether
the computed single-bit mask is present in that byte.

## Metrics

- Denominator: 996 -> 997.
- Coverage: 763/996 (76.61%) -> 764/997 (76.63%).
- Full test suite: 149/149 passing.
- Manifest/source reconciliation: 997/997, zero mismatches.
- Adjacent-extent sweep: overlaps unchanged at 24; gap bytes 32,620 -> 32,600
  (the 20 newly-accounted-for bytes no longer count as a gap).
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Treemap: 21 modules (unchanged).

## Files touched

- `MANIFEST.csv` — 1 new row.
- `src/module_00008000_00009fff.c` — 1 new function body; updated the
  caller's reference from `FUN_00008324` to the new name; corrected the
  Round-174 doc comment that had described this as an open lead.
- `tests/test_fun00008324_round175.py` — new regression test (4/4).

## Remaining open leads (unchanged from Round 174, carried forward)

- `FUN_0000fc60` mutually-jumping multi-block cluster (Round 166).
- SVC #2 ABI question for `set_base_priority_zero_then_software_interrupt_2` (Round 169).
- `0x172ac` 150-byte table-registered function, uncatalogued (Round 172).
- No new leads surfaced this round.
