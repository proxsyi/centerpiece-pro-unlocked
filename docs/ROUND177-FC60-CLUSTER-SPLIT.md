# Round 177: Resolved the Round 166 FUN_0000fc60 Cluster Lead

## Summary

Resolved the oldest carried-forward open lead. `FUN_0000fc60` had been
catalogued at a 390-byte claimed extent that overlapped three already-named
neighbors (`SDK_DelayAtLeastUs`, `GetOsc32KFreq`, `SystemCoreClockUpdate`).
Raw tracing shows it is actually a 3-function sibling-call chain spanning
addresses *before* 0xfc60 as well as at it — the manifest's single address
anchor was correct for the externally-called entry point, but its claimed
size badly overran into unrelated, already-named functions.

## Evidence

- `0xfc60` (98 bytes) has exactly 3 external `bl` callers in the firmware
  image; it ends `b.w 0xfbd0` (a genuine tail call, confirmed by raw
  `objdump`), not a fallthrough.
- `0xfbd0` (136 bytes) has zero external `bl` callers — reachable only via
  the tail call above — and itself ends `b.w 0xfb30`.
- `0xfb30` (156 bytes) has zero external `bl` callers, reachable only via
  the tail call from `0xfbd0`, and ends `pop {r4, pc}` (the real return to
  whichever of the 3 external callers started the chain).
- This is the same decompiler tail-call-folding bug fixed in Rounds 163,
  173 and 174, but spanning *two* consecutive `b.w` boundaries instead of
  one.

Critically, Ghidra's own prior merged decompilation of the false 390-byte
claim was already **behaviorally correct** — it's split here verbatim at
the two real tail-call boundaries (confirmed by the raw `LAB_0000fbf6`
label landing exactly at the `0xfbd0`→`0xfb30` tail-call site), rather than
re-derived from scratch. This kept transcription risk low despite the
logic's complexity (three-tier threshold comparisons against hardware
status words, a 9-bucket magnitude cascade, and masked-field register
writes).

Named behaviorally without asserting unverified vendor/peripheral
identity, per project convention — the `0x9f000`-based addresses accessed
are unusual for a Cortex-M peripheral map and were not confidently
identified:
- `0xfc60` → `select_measured_clock_channel_and_relay_to_trim_selector`
- `0xfbd0` → `select_trim_mode_by_measured_clock_thresholds`
- `0xfb30` → `write_pll_trim_fields_for_bucketed_threshold`

Updated the 3 external call sites (2 in `module_00004000_00005fff.c`, 1 in
`module_0000c000_0000dfff.c`) to use the new name. One of the three
call sites (`bl 0xfc60` at `0xc664`) passes an argument the existing
decompiled call site had already dropped (a pre-existing Ghidra
call-site/prototype mismatch, not introduced this round); left as the
existing argument-less call rather than invent an unverified value.

## Metrics

- Denominator: 999 -> 1001 (net +2: the old 390-byte single claim is
  replaced by 3 correctly-sized rows).
- Coverage: 766/999 (76.68%) -> 769/1001 (76.82%).
- Full test suite: 162/162 passing.
- Manifest/source reconciliation: 1001/1001, zero mismatches.
- Adjacent-extent sweep: overlaps improved 24 -> 23 (the false
  `FUN_0000fc60`/`SystemCoreClockUpdate`-family overlap is gone); gap
  bytes 32,450 -> 32,172.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Treemap: 21 modules (unchanged).

## Files touched

- `MANIFEST.csv` — 1 row replaced by 3 correctly-sized rows.
- `src/module_0000e000_0000ffff.c` — split `FUN_0000fc60`'s existing
  (already-correct) body into 3 functions.
- `src/module_00004000_00005fff.c`, `src/module_0000c000_0000dfff.c` —
  updated 3 call sites.
- `tests/test_round177_fc60_cluster_split.py` — new regression test (7/7).

## Remaining open leads

- SVC #2 ABI question for `set_base_priority_zero_then_software_interrupt_2` (Round 169).
- No new leads surfaced this round. All previously-tracked open leads
  from Rounds 166-176 are now resolved.
