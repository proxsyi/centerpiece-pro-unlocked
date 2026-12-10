# Round 178: Fixed ldaexh/stlexh Misrecognition (Atomic Slot Claim)

## Summary

Fixed a second instance of the decompiler's exclusive-access-instruction
misrecognition bug (Round 162 fixed the word-sized `LDAEX`/`STLEX` forms;
this one is the half-word forms `ldaexh`/`stlexh`). The old 18-byte claim
at `0x1df80` cut off mid-instruction and Ghidra emitted a bogus
`halt_baddata()` call for the undecoded remainder.

## Evidence

Raw `objdump` of `0x1df80` shows the true 50-byte extent ending cleanly
with `bx lr`, immediately before the already-cataloged
`get_fpscr_rounding_mode_bits` at `0x1dfb2` (no overlap):

```
1df80: ldrb r3, [r1, #2]      ; flag byte at param_2+2
1df82: lsls r2, r3, #31       ; test bit0
1df84: bmi.n 0x1df8c
1df86: mov.w r0, #0xffffffff
1df8a: bx lr
1df8c: adds r3, r0, #1        ; candidate = param_1 + 1
1df8e: beq.n 0x1df86          ; param_1 == -1 -> fail
1df90: adds r3, r0, #1
1df92: ldaexh r2, [r1]        ; load-acquire exclusive halfword
1df96: cmp r2, #0
1df98: bne.n 0x1dfa4
1df9a: stlexh ip, r3, [r1]    ; store-release exclusive halfword
1df9e: cmp.w ip, #0
1dfa2: bne.n 0x1df92          ; retry on failure
1dfa4: bne.n 0x1df86          ; old value was nonzero -> fail
1dfa6: ldrb r3, [r1, #2]
1dfa8: uxtb r0, r0            ; return value = original param_1 byte-truncated
1dfaa: bic.w r3, r3, #8       ; clear bit3 of flag byte
1dfae: strb r3, [r1, #2]
1dfb0: bx lr
```

Named `atomic_claim_counter_slot_if_flag_bit0_set` — behaviorally
descriptive of the observed atomic try-claim-and-clear-flag pattern,
without asserting unverified protocol semantics for what the slot
represents.

## Metrics

- Denominator: 1001 (unchanged — renamed in place, no split).
- Coverage: 769/1001 (76.82%) -> 770/1001 (76.92%).
- Full test suite: 165/165 passing.
- Manifest/source reconciliation: 1001/1001, zero mismatches.
- Adjacent-extent sweep: overlaps unchanged at 23; gap bytes 32,172 -> 32,140.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Treemap: 21 modules (unchanged).

## Files touched

- `MANIFEST.csv` — 1 row corrected (18 -> 50 bytes, renamed).
- `src/module_0001c000_0001dfff.c` — body corrected; 1 call site updated.
- `tests/test_round178_atomic_claim_slot.py` — new regression test (3/3).
