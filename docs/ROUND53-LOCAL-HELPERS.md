# Round 53: delimited-byte and rule-dispatch helpers

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Six previously unnamed catalog entries received local behavior names, based on raw Thumb, established function extents, and direct-caller evidence. Coverage is **547/918 (59.59%)**; **371** cataloged entries remain unnamed. This is not 100% completion.

## Names and evidence

- `0x00016080` — `apply_boolean_value_and_forward_opcode_06` (38 bytes): if `r1 == 1`, loads the byte at `r0`, normalizes it to a boolean, and calls `0x64e4`; then tail-calls `0x6c3c` with `(6, original r0, 1)` and the saved incoming `r3`. Other `r1` values return. Raw caller `0x1615a` is within `0x160ec`.
- `0x00016294` — `tailcall_if_table_slot_2c_present` (10 bytes): loads a pointer through `[r0+8]`, then loads its word at `+0x2c`; branches through that word if nonnull, otherwise returns with incoming `r0` unchanged. Raw caller `0x6bd6` is within `0x6bbc`.
- `0x00016414` — `consume_c0_db_encoded_byte` (108 bytes): state byte at context `+12` waits for `0xc0`, collects bytes, and handles `0xdb` escape mode where `0xdc` decodes to `0xc0` and `0xdd` to `0xdb`. In collection mode, an unescaped `0xc0` returns the accumulated count and clears it. Bad escapes reset state and return `-1`; capacity exhaustion resets count, leaves collection state active, and returns `-12`. Buffer, count, and capacity are at offsets `+0`, `+4`, and `+8`. Raw caller `0x6b2c` is in the input handler.
- `0x00016a20` — `dispatch_lookup_result_by_flag` (132 bytes): looks up the key at the first word of the input record via `0x7fe0`; reads the table pointer at lookup-object offset `+8`, then chooses that table's callback slot `+8` or `+12` from whether the third incoming stack argument is nonzero, and tail-dispatches with the original record and forwarded arguments. Missing lookup returns `-22`, null callback returns `-122`. Raw caller `0x16b10` lies in `0x16aa4`.
- `0x00016b2e` — `match_value_against_rule_list` (96 bytes): scans `count` rules with 16-byte stride. The kind byte at `+12` selects a zero test, exact equality with word `+4`, inclusive unsigned range `+4…+8`, packed-value predicate, or unsigned `≤67` test. Match returns `0`, exhausted scan returns `-22`, and a zero count returns `-19`. Raw callers `0x16bbc` and `0x16bd0` are in `0x16b94`.
- `0x00016bf8` — `lookup_record_then_match_value_pair` (64 bytes): looks up the input key through `0x7fe0`; uses table callback `+0x18` to fill a local pair, or copies the pair through table pointer `+0x1c` when that callback is null. It propagates a negative callback result, returns `-19` when lookup/fallback is unavailable, and otherwise sends the resolved pair plus input words `+4` and `+8` to `0x16b94`. Raw caller `0x7842` is within `0x7804`.

These labels describe observed behavior and data flow only; they do not attribute the helpers to a specific RTOS, vendor, protocol, or peripheral.

## Verification and limits

`python3 tools/progress.py` reported **547/918 (59.59%)**. Source/manifest reconciliation found **918 manifest rows and 918 source headers**, no missing or extra addresses, no name mismatches, no duplicate addresses, and sorted manifest entries. The unit test passed (1/1), `git diff --check` passed, and treemap generation covered 21 modules. Hardware metrics remain 15/38 normal-mode commands confirmed live, 259,584/262,144 flash bytes backed up and hash-verified, and 0/10 write-class operations tested. No device interaction, firmware build, flash, reset, commit, or push occurred.

The current catalog census still has unresolved raw/source boundary discrepancies documented in `docs/ROUND52-LOCAL-HELPERS.md`; therefore the denominator may grow. No claim of 100% coverage is made.
