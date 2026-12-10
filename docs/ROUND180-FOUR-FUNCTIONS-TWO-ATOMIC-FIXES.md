# Round 180: Four More Small Functions, Two More Atomic Boundary Fixes

## Summary

1. **`0x1de2c`** (22 bytes) -> `release_slot_and_decrement_counter_if_claim_succeeded`.
   Body already correct except a dropped-argument call to
   `atomic_claim_counter_slot_if_flag_bit0_set`; fixed the call to pass
   `param_1`/`param_2` through (matches raw: both registers flow
   unchanged into the `bl`).
2. **`0x1a95e`** (claimed 22 bytes, real 12 bytes) -> boundary
   correction, same bug class as Rounds 163/173/174/177/179. Raw is
   just `ldr r2,[r0,#16]; orr.w r2,r2,#8; str r2,[r0,#16]; b.w 0x10004`
   — a flag-set then tail call. The old 22-byte claim had the
   tail-call target's body (`wait_for_control_bits_then_write_two_division_results`,
   0x10004, already separately named) duplicated underneath it.
   Confirmed by direct comparison: the inlined logic was byte-for-byte
   identical to 0x10004's own decompiled body. Renamed
   `set_flag_bit3_at_offset16_then_tailcall_0x10004`. This also
   resolves a pre-existing 10-byte manifest overlap with the next
   function (`DMA_GetRemainingBytes` at 0x1a96a) — the fixed extent
   now ends exactly where that function starts.
3. **`0x17afc`** (claimed 24 bytes, real 50 bytes) -> third instance of
   the `ldaex`/`stlex` decompiler misrecognition bug (word-sized form,
   same class as Round 162; half-word form fixed in Round 178). The
   old claim cut off mid-instruction at the `ldaex`, emitting a bogus
   `halt_baddata()`. Real body walks a linked chain (next pointer at
   `field+0x60`), checking a field via `release_reference_and_run_callback_or_schedule_work`
   and atomically clearing bit2 of a flag word at `field+0x64`, looping
   while the bit had been set. Renamed
   `clear_flag_bit2_and_follow_chain_until_unset_or_check_fails`.
   Updated its 2 external call sites.
4. **`0x1d77c`** (24 bytes) -> `arch_irq_unlock`. Body already correct;
   matches the well-known Zephyr ARM Cortex-M `arch_irq_unlock`
   pattern (restore BASEPRI from the given key, with a special-case
   full `arch_swap()` context switch when unlocking to 0 outside an
   exception while privileged) — consistent with the many other
   verified canonical Zephyr names already present in this codebase
   (`z_impl_k_sem_init`, `arch_swap`, `sys_dlist_remove`,
   `isCurrentModePrivileged`, etc.). Updated its 4 external call sites.

## Evidence

- `0x1de2c`: `mov r4,r2; bl 0x1df80; ...; pop {r4,pc}` — r0/r1 (param_1/
  param_2) flow unchanged into the call.
- `0x1a95e`: `ldr r2,[r0,#16]; orr.w r2,r2,#8; str r2,[r0,#16]; b.w
  0x10004` — 12 bytes total, ends exactly at `0x1a96a` where
  `DMA_GetRemainingBytes` begins.
- `0x17afc`: `ldr r0,[r4,#20]; cbz ...; bl 0x9fc8; cbnz ...; ldaex
  r2,[r3]; bic.w r1,r2,#4; stlex r0,r1,[r3]; cmp/bne; lsls r3,r2,#29;
  bpl ...; ldr r3,[r4,#20]; ldr r4,[r3,#96]; b 0x17b00; ...; pop
  {r4,pc}` — 50 bytes, ending cleanly.
- `0x1d77c`: `mov r3,r0; cbnz r0,...; mrs r2,IPSR; cbnz r2,...; b.w
  0xbf0c (arch_swap); msr BASEPRI,r3; isb sy; bx lr` — 24 bytes,
  matches the existing decompiled body exactly.

## Metrics

- Denominator: 1002 -> 1002 (net 0: the 0x1a95e shrink doesn't add or
  remove a row, nor does the 0x17afc extent fix).
- Coverage: 774/1002 (77.25%) -> 778/1002 (77.64%).
- Full test suite: 175/175 passing.
- Manifest/source reconciliation: 1002/1002, zero mismatches.
- Adjacent-extent sweep: overlaps improved 23 -> 22 (the 0x1a95e fix
  closed a pre-existing overlap); gap bytes improved 32,140 -> 32,114.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Treemap: 21 modules (unchanged).

The caller of `clear_flag_bit2_and_follow_chain_until_unset_or_check_fails`
at `0xa0ca` (`module_0000a000_0000bfff.c`) also carried a
`halt_baddata()` warning in its decompiled body. This proved to be a
boundary/control-flow reconstruction bug, resolved in Round 181. See
`docs/ROUND181-REFERENCE-RELEASE-CHAIN.md`. The raw call at `0x75d0` is an
external call site in an uncatalogued manifest gap; its caller entry and
boundaries remain unresolved.

## Files touched

- `MANIFEST.csv` — 4 rows renamed/corrected (1 size change: 0x1a95e
  22->12; 1 size change: 0x17afc 24->50).
- `src/module_0001c000_0001dfff.c` — renamed `0x1de2c`, fixed its
  callee arg-passing and its own caller; renamed `0x1d77c`'s caller
  site `0x1d77c` reference.
- `src/module_0001a000_0001bfff.c` — rewrote `0x1a95e` body to the
  real 12-byte tail-call form.
- `src/module_00016000_00017fff.c` — rewrote `0x17afc` to its real
  50-byte chain-walk body.
- `src/module_0000a000_0000bfff.c`, `src/storage.c` — updated 2
  external call sites for `0x17afc`.
- `src/queue_scheduler.c` — renamed `0x1d77c`, updated 3 of its 4
  external call sites (4th in `module_0001c000_0001dfff.c`).
- `tests/test_round180_four_functions.py` — new regression test (5/5).
