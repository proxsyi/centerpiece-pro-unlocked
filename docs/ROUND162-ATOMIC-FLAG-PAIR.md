# Round 162 — Atomic flag acquire/release pair at `0x20007820`

## Reconstructed behavior

Two adjacent entries, previously miscataloged at 4 bytes each with decompiler "bad instruction data" warnings, are corrected using raw bytes and `objdump` disassembly.

`[0xeaa8,0xeac0)` (24 bytes): `movs r2,#1; ldr r3,[pc,#16]; ldaex r1,[r3]; stlex r0,r2,[r3]; cmp r0,#0; bne.n <retry>; bx lr`, followed by a 4-byte literal pool word at `0xeabc` holding `0x20007820`. `LDAEX`/`STLEX` are ARMv8-M exclusive-access, load-acquire/store-release instructions; the loop retries until the exclusive store succeeds, so the function atomically stores the constant `1` to `*0x20007820`. Named `atomic_store_u32_1_to_0x20007820_retry_until_success`.

`[0xeac0,0xead8)` (24 bytes): identical structure except `movs r2,#0`, with its own literal pool word at `0xead4` also holding `0x20007820`. Named `atomic_store_u32_0_to_0x20007820_retry_until_success`.

Both corrected extents end exactly where the already-cataloged `test_u32_0x20007820_nonzero` (`0xead8`, 14 bytes, Round 135) begins, and both literal pool targets match the same global word that routine tests. This closes the 4-byte undersized boundaries that previously truncated these functions at their first `LDAEX` instruction (the original decompiler did not recognize the opcode and fell back to `halt_baddata()`).

## Caller evidence

A full-image direct-`BL` scan found four calls to each address. `0xeaa8`'s callers are at `0x3de4`, `0x3e0a` (inside cataloged `dispatch_command11_cal`, `[0x3c88,0x3e1a)`), `0x3e38` (in an uncataloged gap `[0x3e1a,0x3e74)`), and `0x6e88` (inside cataloged `FUN_00006d88`, `[0x6d88,0x6f42)`). `0xeac0`'s callers are at `0x3994` (in an uncataloged gap `[0x3970,0x39b8)`), `0x3cb0` (inside `dispatch_command11_cal`), `0x3e50` (same gap as the `0xeaa8` site), and `0x6eb6` (inside `FUN_00006d88`). The two 90-byte and 72-byte gaps containing call sites `0x3e38`/`0x3e50` and `0x3994` are not cataloged by this round; they remain leads for future census work, not proven dispatch targets.

All four known cataloged callers were updated in source to call the corrected names; no caller boundary, ABI, or runtime-reachability claim is made beyond the existing records for `dispatch_command11_cal` and `FUN_00006d88`.

## Validation and limits

- Round 162 focused regression tests: 4/4; full suite: 93/93.
- Generated progress: 733/980 (74.80%), 247 unnamed; two additional names reach the provisional 735 threshold. Strict non-placeholder count: 719/980, excluding 14 `thunk_FUN_########` labels.
- Reconciled all 980 manifest rows with 980 source headers across 21 files: zero duplicates, missing/extra records, or name/size mismatches. The adjacent-extent sweep improved from 544/28/33,542 to 542 gaps/28 overlaps/33,502 gap bytes as a direct result of correcting the two undersized extents; it remains otherwise provisional.
- Treemap generated for 21 modules; `git diff --check` clean. Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up and hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, deployment, or Photon message. The raw function census and denominator remain provisional; the two uncataloged caller gaps remain open leads.
