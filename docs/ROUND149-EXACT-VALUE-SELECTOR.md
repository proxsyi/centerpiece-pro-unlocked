# Round 149 — exact-value selector at `0x10988`

## Result

Renamed the existing 42-byte function at `0x10988` to `select_0x40038000_for_u32_low_byte_2_6_or_10_else_zero`. The verified extent is `[0x10988,0x109b2)`; the aligned word at `0x109b4` is outside the function and decodes little-endian to `0x40038000`.

Raw Thumb behavior:

```text
10988: cmp     r0, #1
1098a: bls     0x109ae              ; return zero for input <= 1
1098c: subs    r3, r0, #2
1098e: uxtb    r3, r3
10990: cmp     r3, #1
10992: bls     0x109a4
10994: subs    r3, r0, #6
10996: uxtb    r3, r3
10998: cmp     r3, #1
1099a: bls     0x109a4
1099c: subs    r0, #10
1099e: uxtb    r3, r0
109a0: cmp     r3, #1
109a2: bhi     0x109ae
109a4: cmp     r3, #0
109a6: ldr     r0, [pc, #12]        ; literal at 0x109b4
109a8: it      ne
109aa: movne   r0, #0
109ac: bx      lr
109ae: movs    r0, #0
109b0: bx      lr
```

The result is `0x40038000` exactly when the input's low byte is 2, 6, or 10; otherwise it is zero. For neighboring low-byte values 3, 7, and 11, the candidate compare path reaches the literal load but then zeroes `r0`. The label describes the observed value mapping and does not assign a peripheral identity to the constant.

## Caller and ABI correction

A full-image raw Thumb scan found exactly one direct `BL` to `0x10988`, at `0x1af58` inside the cataloged function beginning at `0x1af54` (extent `[0x1af54,0x1afc0)`). The caller copies its incoming `r0` to `r1` before the call, leaves the code in `r0`, and tests the returned `r0` pointer at `0x1af5c`. The target reads the single `r0` argument and writes only `r0`; it does not write `r1`. The caller's `r1` therefore remains the original code and is later used for the raw tests against 6/7 and 10/11.

Corrected the source call from the decompiler-inferred two arguments to one. Replaced the false 64-bit result/high-word model with the 32-bit pointer-like selector return, and explicitly preserved the input code for the later comparisons. The enclosing caller's incoming third register is now represented as its third source parameter; its direct caller at `0xc6dc` establishes `r0=6`, `r1` as the context pointer, and `r2=0`.

## Validation and limits

- Test-first regression: the focused Round 149 tests failed first on the old label/source model, then passed **3/3** after the corrections. Full suite: **47/47**.
- The official progress generator reports **719/979 (73.44%)**, with 260 unnamed. The provisional 75% threshold remains 735, 16 more names at the present denominator. Strict tally excluding the 14 `thunk_FUN_########` labels is **705/979**.
- Treemap regenerated at 21 modules. All 979 manifest rows reconcile to source headers: no duplicate addresses, missing/extra headers, address/name/size mismatches, parse failures, source-order errors, or manifest-order errors. `git diff --check` is clean; the firmware SHA-256 is unchanged.
- The denominator remains provisional: the raw adjacent-extent census has known gaps and overlaps; manifest/source agreement cannot prove omitted entries are absent.
- Source-only static analysis of the pinned image (`firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`). No device interaction, firmware build, flash, reset, commit, push, deployment, or Photon notification occurred. The 75% notification threshold has not been reached.
