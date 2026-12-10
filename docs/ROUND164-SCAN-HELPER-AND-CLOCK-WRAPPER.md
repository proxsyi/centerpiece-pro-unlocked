# Round 164 — Scan helper return value and PLL150M clock wrapper

## `0xeaec`: scan helper return value and extent

Raw code at `[0xeaec,0xeb08)` (28 bytes, including its literal pool) scans 72 16-byte records starting at `0x200059f4`, testing the byte at offset `+0xc` of each. It returns the nonzero byte if found before reaching the end of the table, or the last-tested (zero) byte otherwise. The existing manifest/source entry was `void`-returning and 22 bytes (excluding the literal pool and nop padding); this was a dual bug: the return value was dropped, and the sole cataloged caller (`FUN_0000404c`, `[0x404c,0x40bc)`, call site `0x4068`) already used the call in an `if ((int)result == 0)` pattern — meaning the decompiled caller depended on a return value the callee's model discarded. Corrected to `undefined4 scan_72_records_offset_0xc_return_first_nonzero_or_zero(void)`, returning the tested byte, and widened the extent to 28 bytes to include the literal pool, which ends exactly where the next cataloged entry (`read_u32_at_0x2000781c`) begins.

## `0x15c4a`: PLL150M boot-clock wrapper

Raw code at `[0x15c4a,0x15c58)` (14 bytes) calls `BOARD_BootClockPLL150M` (`0x413c`, already named) and tail-calls `0xfd24` via `b.w`. `0xfd24` is the start of the independently cataloged `SystemCoreClockUpdate` (610 bytes) — the existing decompiled body for this wrapper already modeled that tail call by name, so only the wrapper itself needed a real name. Renamed to `boot_clock_pll150m_then_update_core_clock`. A full-image scan found 11 direct callers; three fall inside already-cataloged functions (`settings_registry_id2_clear_on_erase_fail` ×2, and one in a storage/littlefs mkdir retry path in `module_00006000_00007fff.c`) and were updated; the remaining eight call sites are in uncataloged gaps and remain open leads, not claimed as reachable.

Note: `SystemCoreClockUpdate` (`0xfd24`) itself still overlaps the unrelated, independently inflated `FUN_0000fc60` entry (`[0xfc60,0xfdea)`, 390 bytes) — raw inspection shows `FUN_0000fc60`'s true extent is much smaller and actually contains at least three separate small functions ending before `0xfd24`. This is a second tail-call-folding artifact of the same kind fixed in Round 163, but splitting it is out of scope for this round; it remains a tracked, unresolved overlap.

## Validation and limits

- Round 164 focused regression tests: 4/4 + 4/4 = 8/8; full suite: 106/106.
- Generated progress: **736/981 (75.03%)** — the provisional 75% threshold is reached.
- Strict non-placeholder count: 722/981, excluding 14 `thunk_FUN_########` labels.
- Reconciled all 981 manifest rows with 981 source headers across 21 files: zero duplicates, missing/extra records, or name/size mismatches.
- Adjacent-extent sweep: 541 gaps (down from 542, the `0xeaec` fix closed a 6-byte gap), 27 overlaps (unchanged — the `0xfc60`/`SystemCoreClockUpdate` overlap remains open), 32,864 gap bytes.
- Treemap generated for 21 modules; `git diff --check` clean. Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up and hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, or deployment. The raw function census and denominator remain provisional; the `FUN_0000fc60`/`SystemCoreClockUpdate` overlap and eight uncataloged `boot_clock_pll150m_then_update_core_clock` call sites remain open leads.
