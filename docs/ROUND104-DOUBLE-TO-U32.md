# Round 104: double-to-unsigned-integer conversion

## Result

Named the 64-byte entry at `0x00000a2c` as `double_to_u32_trunc_saturating`. Corrected its three direct source callers to pass the low/high words of the double produced by the preceding arithmetic helper.

## Raw body and extent

Firmware: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`  
SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`  
Extent: `[0x0a2c, 0x0a6c)`, 64 bytes. The final instruction is `bx lr` at `0x0a6a`; the next catalogued entry begins at `0x0a6c`.

The input is an IEEE-754 double bit pattern in `r0` (low word) and `r1` (high word); the result is in `r0`. The first instruction tests the sign bit and returns zero for every negative input. Positive finite values below one return zero; in-range values use the significand/exponent shift and truncate toward zero. Positive overflow and positive infinity return `0xffffffff`; NaN returns zero.

Instruction anchors: sign rejection at `0x0a2c`–`0x0a2e`; exponent/range handling at `0x0a30`–`0x0a52`; zero returns at `0x0a54`–`0x0a58`; infinity saturation versus NaN at `0x0a5a`–`0x0a6a`.

## Direct caller evidence

- `0x0aaa` follows `__aeabi_dmul` at `0x0aa6`, which leaves its double result in `r0:r1`.
- `0x0acc` follows `__aeabi_dsub` at `0x0ac8`, which leaves its double result in `r0:r1`.
- `0x123c` follows `__aeabi_dadd` at `0x1238`, which leaves its double result in `r0:r1`.

The source now captures those double results and passes their low/high words explicitly. In the `0x0a9c` caller, the first conversion result is forwarded to `__aeabi_ui2d`; its source prototype now accepts the raw float word and models the returned pair as `r0`=second converted word, `r1`=first converted word. The `__aeabi_f2d` source signature was reduced to its raw single-word input, with its overwritten scratch register represented locally. The wrapper's broader behavior is named and further documented in Round 105. In caller `0x1110`, the double-add result is captured before conversion and its truncated result is stored as a halfword.

## Boundary

Static/offline reconstruction only. No device interaction, firmware build, flash, reset, commit, or push was performed.