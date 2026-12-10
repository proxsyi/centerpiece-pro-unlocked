# Round 197 — fault-report-and-idle-forever handler at `0x17a6a`

## Discovery

While disassembling the small uncatalogued gap between `ring_buf_get`'s end
(`0x17a6a`) and `0x17a90` (a Round 188/195 open lead), the raw bytes resolved
to a real 38-byte function rather than dead padding.

## Reconstructed entry

`0x17a6a`: `lock_interrupts_then_report_fault_and_idle_forever` (38 bytes,
`[0x17a6a,0x17a90)`).

The raw prologue (`mov r2,#32; mrs r3,BASEPRI; msr BASEPRI_MAX,r2; isb sy`)
is byte-identical to the already-cataloged `arch_system_halt`'s inlined
`arch_irq_lock()` prefix (see `module_0001c000_0001dfff.c`). After the
barrier this function diverges from `arch_system_halt`: it calls the
still-uncatalogued `0x199c2`, re-passes its own incoming argument to the
still-uncatalogued `0xbebc`, and then loops calling the already-cataloged
`arch_cpu_idle` forever — rather than an empty infinite loop. A trailing
`bx lr` at `0x17a8e` is unreachable dead code after the infinite
self-branch at `0x17a88`, kept inside this function's extent only because
it falls before the next catalogued entry (`0x17a90`).

No caller of this function has been found yet; `0x199c2`, `0xbebc`, and the
identity of the single incoming argument remain unestablished beyond this
raw data flow. No RTOS/vendor name is asserted — "report fault and idle" is
a mechanical description of the observed call pattern, not an attributed
Zephyr symbol.

## Verification

- Test-first focused tests: 2/2 passed.
- Full suite: 235/235 passed.
- Official progress: **803/1019 (78.8%)**.
- Manifest/source headers reconcile 1019/1019 exactly, no duplicates,
  mismatches, or extras.
- Adjacent-predecessor extent sweep: 562 gaps (down from 563), 20 overlaps,
  31,144 gap bytes (down from 31,182) — one of the Round 188/195 gap leads
  is now closed; census remains provisional.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live;
  259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations
  tested.
- `git diff --check`: clean.
- Static/offline only; no device interaction, build, flash/reset, commit,
  push, or deployment.

## Open leads

- `0x199c2` and `0xbebc` remain uncatalogued; no caller of
  `lock_interrupts_then_report_fault_and_idle_forever` has been located yet.
- `0x1e5f0` (uncatalogued data region referenced as a context struct
  address) remains open.
