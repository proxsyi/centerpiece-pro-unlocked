# Round 105: float bit-pattern to unsigned 64-bit conversion

## Result

Named the 56-byte entry at `0x00000a9c` `float_bits_to_u64_trunc_saturating`. Corrected the two `SystemCoreClockUpdate` callers to pass the IEEE-754 single-precision bit pattern in `r0`, rather than relying on a numeric float-to-integer conversion in the source model.

## Raw body, constants, and extent

Firmware: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`  
SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`  
Extent: `[0x0a9c, 0x0ad4)`, 56 bytes. It begins with `push {r4,r6,r7,lr}` and ends with `pop {r4,r6,r7,pc}` at `0x0ad2`.

At `0x0ad4`, the caller loads high word `0x3df00000` with `r2=0`, forming double `2^-32`; at `0x0ad8`, it loads high word `0x41f00000` with `r2=0`, forming double `2^32`. The helper converts the input float bits to double `D`, computes `H = double_to_u32_trunc_saturating(D * 2^-32)`, then computes `L = double_to_u32_trunc_saturating(D - double(H) * 2^32)`. It returns `r0=L`, `r1=H`, i.e. the unsigned 64-bit result in the ARM `r0:r1` pair.

Combined with the verified behavior of `double_to_u32_trunc_saturating`, this gives truncation toward zero for nonnegative in-range finite inputs, zero for negative values and NaNs, and `UINT64_MAX` for positive overflow or positive infinity.

## Caller evidence

Both raw callers are in `SystemCoreClockUpdate`:

- `0xfe42` moves the float value from `s16` to `r0`, then calls this helper at `0xfe46`. `orrs r0,r1` at `0xfe4a` tests the returned 64-bit pair for zero; the zero case substitutes `1.0` before the second conversion call at `0xfe56`.
- The second call's `r0:r1` result feeds the 64-bit multiply/accumulate at `0xfe5e`–`0xfe62`, followed by the divider helper call at `0xfe66`.

Source now uses a union bit-cast for both calls to model the raw `VMOV r0,s16` transfer. The function prototype accepts the float word as `uint` bits and returns `ulonglong`; this preserves the observed core-register ABI.

## Boundary

Static/offline reconstruction only. No device interaction, firmware build, flash, reset, commit, or push was performed.