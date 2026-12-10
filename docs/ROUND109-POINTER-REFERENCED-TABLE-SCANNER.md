# Round 109 — pointer-referenced table scanner at `0x99f4`

## Result

Added the previously uncataloged entry at `0x99f4` as `scan_8byte_key_table_and_update_12byte_rows`, with a 140-byte extent in `MANIFEST.csv` and a register-oriented explanatory source translation in `src/rpc_registry.c`.

## Raw boundary evidence

- The binary contains the word `0x000099f5` at `0x1e1d0`. Clearing its Thumb bit gives entry `0x99f4`.
- The surrounding words at `0x1e1b0` through `0x1e1ec` form repeated odd code-looking values followed by zero words. The surrounding producer/dispatch path is not established; this is recorded only as a pointer reference, not proof of invocation or callback registration.
- At `0x99f4`, raw code begins `movs r0,#0; ldr r1,[pc,#112]`; it then pushes `{r3,r4,r5,r6,r7,lr}` and initializes the loop state. This independently supports the pointer target as an entry despite the prologue beginning at `0x99f8`.
- Main code reaches its return path at `0x9a20` (`bl 0x998c`), `0x9a24` (`movs r0,#0`), `0x9a26` (`pop {r3,r4,r5,r6,r7,pc}`). The loop body occupies `0x9a28`–`0x9a64`; `0x9a66` is a NOP.
- Literal words at `0x9a68`–`0x9a7c` are, in order, `0x2562c`, `0x256b4`, `0x256bb`, `0x25625`, `0x200018dc`, and `0x20001900`. The first two initialize the eight-byte-stride scan; the final two bound the 12-byte-stride row scan. The middle pair feeds the end-of-table arithmetic. These are data, not instructions.
- The next independently cataloged function begins at `0x9a80`. Thus the entry extent `[0x99f4,0x9a80)` is 140 bytes, including its literal pool and alignment padding.

## Behavior directly supported

Raw code iterates an eight-byte-stride table from `0x2562c` to `0x256b4`, loading each entry's byte at offset `+4`. For each such byte it scans 12-byte-stride rows from `0x200018dc` up to (but not including) `0x20001900`, comparing the row byte at offset `+8`. On matches, control flow updates halfwords at row offsets `+4` and `+6`; values are derived from a running counter and prior matching-row state. When the outer table is exhausted and a prior row pointer is nonzero, the literal arithmetic computes `(0x256bb - 0x2562c) >> 3`, conditionally zeroes that value only if `0x25625 > 0x256b4`, then subtracts one. The comparison is false for the observed constants, so it stores `16` to the remembered row's `+6` halfword. It then calls `0x998c` and returns zero in `r0`.

The raw entry saves and restores incoming `r3` along with `r4`–`r7`; the source function is a register-level behavioral model and does not encode that extra caller-saved-register preservation. The raw no-row-match path sets the scan pointer to zero and can execute a halfword store to address `0x4`; whether that path occurs with the firmware's actual tables is unresolved, so the model preserves rather than sanitizes the observed path.

## References and limits

- No direct `BL` caller of `0x99f4` was identified. The word at `0x1e1d0` is the pointer-reference evidence; runtime dispatch and its register setup remain unknown.
- The entry itself has a direct call to `0x998c` at `0x9a20`. The caller's return is discarded after `r0` is explicitly reset to zero.
- The label describes observed table strides and updates only; it does not assign protocol, subsystem, or vendor semantics.
- Analysis used the local firmware image `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` offline. No device interaction, build, flash, reset, commit, or push was performed.
