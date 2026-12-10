# Round 179: Four Small Functions Named/Corrected

## Summary

Worked through the smallest remaining `FUN_########` placeholders:

1. **`0x180a0`** (20 bytes) -> `call_system_init_then_set_dat_40000308_to_0x4000000`.
   Body was already correct (`SystemInit(); _DAT_40000308 = 0x4000000;`);
   pure rename. Updated its 1 external caller.
2. **`0x640c`** (claimed 20 bytes, real 6 bytes) -> boundary correction.
   Raw is just `ldr r0,[pc,#4]; b.w 0xc578` — a tail call. The old claim
   had the tail-call target's body inlined. Renamed
   `tailcall_write_record_field8_and_set_flag_bit0_with_fixed_value`.
3. **`0xc578`** (14 bytes, newly catalogued) -> real tail-call target,
   named `write_record_field8_and_set_flag_bit0`. No external `bl`
   callers of its own.
4. **`0x160bc`** (20 bytes) -> `notify_highest_eligible_slot_if_record_tag_matches`.
   Body was already correct; fixed a stale `FUN_000090a0()` call
   reference to the already-named `find_highest_eligible_slot`.

Also fixed 2 pre-existing regression tests (Round 147, Round 169) that
hardcoded the old `FUN_000160bc` / `FUN_000180a0` names.

## Evidence

- `0x180a0`: `bl 0xffb4` (SystemInit) then two `mov.w`+`str.w` writing
  `0x4000000` to `0x40000308`, `pop {r3,pc}`.
- `0x640c`: `ldr r0,[pc,#4]@(0x6414); b.w 0xc578` — 6 bytes total, 1
  external caller at `0x6dba`.
- `0xc578`: `ldr r3,[pc,#12]@(0xc588); ldrb r2,[r3,#2]; str r0,[r3,#8];
  orr.w r2,r2,#1; strb r2,[r3,#2]; bx lr` — 14 bytes, 0 external `bl`
  callers (only reached via the tail call above).
- `0x160bc`: `bl 0x9610; cbz r0,...; bl 0x90a0; bl 0x160a6; movs r0,#0;
  pop {r3,pc}` — all three callees already named.

## Metrics

- Denominator: 1001 -> 1002 (+1 net: the 0x640c/0xc578 split adds one row).
- Coverage: 770/1001 (76.92%) -> 774/1002 (77.25%).
- Full test suite: 170/170 passing.
- Manifest/source reconciliation: 1002/1002, zero mismatches.
- Adjacent-extent sweep: overlaps unchanged at 23; gap bytes unchanged at
  32,140 (the 0x640c/0xc578 split moves bytes between rows without
  changing the total gap).
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Treemap: 21 modules (unchanged).

## Files touched

- `MANIFEST.csv` — 3 rows renamed, 1 new row.
- `src/module_00018000_00019fff.c` — renamed `0x180a0`.
- `src/module_00006000_00007fff.c` — shrank `0x640c`, added forward
  declaration, fixed its caller.
- `src/module_0000c000_0000dfff.c` — added `0xc578`.
- `src/module_00016000_00017fff.c` — renamed `0x160bc`, fixed stale
  callee reference.
- `src/module_0000a000_0000bfff.c` — fixed a stale `FUN_000180a0()` call site.
- `tests/test_round179_small_functions.py` — new regression test (5/5).
- `tests/test_pointer_filter_round147.py`, `tests/test_svc2_body_split_round169.py`
  — updated hardcoded old names.
