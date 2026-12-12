# Round 251 — candidate thread-entry `r0` paths and catalog record

**Evidence class:** candidate-static raw-image reconstruction. No firmware execution, live register inspection, or hardware parity was performed.

## Pinned image and entry extent

Image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

Candidate entry `0x13a08` has 44 decoded code bytes `[0x13a08,0x13a34)`, SHA-256 `709da32c625bae210001f141fc5e72c0d405668e83f18ef35b4bbd2560322a0e`. Its two independently resolved literal words occupy `[0x13a34,0x13a3c)`: `0x20009c91` and `0x20005110`. These pool bytes are not included in the function row. The next independently cataloged entry, `zero_ram_region`, starts at `0x13a3c`, immediately after the literal-pool interval. The eight pool bytes are not included in the new function extent.

The thread-start path already pinned in Rounds 246/250 supplies the pointer word `0x13a09`; the bounded `z_thread_entry` body reaches `BLX r5` at `0x9f14`. The new row is therefore supported as a candidate indirect entry, not as proof of scheduling or execution. A whole-image direct-transfer check remains empty for direct transfers to `0x13a08`.

## Candidate body and `r0` flow

At `0x13a08`, the body sets `r2=1`, stores that byte through literal `0x20009c91`, calls `invoke_callback_range_and_clamp_status_byte` with index 3, passes its `r0` through the exact `BX LR` leaf at `0x1dcbe`, then replaces `r0` with index 4 before the second dispatcher call. The second call's result reaches `z_init_static_threads` in `r0`.

The initializer does not consume that incoming value on its bounded paths: a populated thread-record path loads the record's first word into `r0` before `z_setup_new_thread`; the empty-list path calls `z_sched_lock`, whose bounded body does not read or write `r0`; and the common exit tail-branches through `0x14764`. That unlock path writes `r0=0`, calls `0x143d8`, restores BASEPRI, and tail-branches through `0x1d794`, which reloads BASEPRI into `r0` before entering `0x1d77c`. The final conditional tail-transfer/return behavior is intentionally left unresolved here; no exact semantic initializer return value is claimed.

The candidate then directly calls `main` at `0x6d88` with the live `r0` from the initializer/unlock path. `main` passes that register into its initial `SystemCoreClockUpdate` call at `0x6d8a`. The routine's initial mode switch is a `TBH` at `0xfd3c`, with halfword table at `0xfd40` selecting `0xfd48`, `0xfda2`, `0xfec4`, or `0xff8c`. The nested `TBB` at `0xfdae` uses bytes at `0xfdb2`; the other nested `TBB` at `0xfed0` uses bytes at `0xfed4`. Each selected branch either loads/sets `r0` before its first value use or calls `0xfcf0`, whose first core-register data operation overwrites `r0` from `r2`. Thus the incoming `r0` is not used as an input to this initial clock-update path. The table entries and representative first `r0` definitions are pinned by `tests/test_candidate_static_thread_entry_round251.py`.

In `main`, the bounded return path sets `r0=0` at `0x6f3e` and pops to the caller at `0x6f40`; the alternate ordinary path branches back to the repeated loop at `0x6eda`. If `main` returns, candidate code clears bit 0 of the byte at `0x20005110 + 0x0c` and returns the unchanged `main` result. This is raw register-flow characterization only; it does not establish that the candidate thread runs or that the addresses have a recovered application-level meaning.

## Reconstruction decision

Added `candidate_static_thread_entry` as `raw-reconstructed`, 44 bytes, at `0x13a08` in `MANIFEST.csv` and `src/module_00012000_00013fff.c`. The source keeps the name explicitly candidate-scoped and models only the pinned stores, callback indices, initializer/main sequence, cleanup bit clear, and preserved return. Updated the Round 246 regression so its old “no row” checkpoint now expects this later catalog addition while retaining the no-direct-call assertion.

The complete manifest has one pre-existing adjacent-order inversion outside this change: `0x84f8 test_bitfield_bit_or_tailcall_0x8324` is listed before `0x833c expand_scan_code_masks_to_indices`. It was left untouched; the new row is checked against its immediate local neighbors. No unrelated source or manifest ordering was changed.

## Verification and boundary

- Focused Round 246/251 tests: **6 passed**.
- Full serial Python suite: **392 passed, 0 failed**.
- `python3 tools/progress.py`: **1,034/1,034** named definitions; 15/38 historically live-confirmed commands; 259,584/262,144 readable flash bytes; 0/10 write-class operations tested.
- `python3 tools/treemap.py`: **21 modules**.
- `git diff --check`: passed after the source whitespace correction.
- No Rust inputs changed; latest recorded `kb-core`/clippy/Cortex-M33 ELF gates remain Round 238.
- No USB/HID access, reset, device write, erase, flash, or parity operation occurred. Separate approval remains required before device write or flash.
