# Round 103: double-to-signed-integer conversion

## Result

Named the 78-byte entry at `0x000009dc` as `double_to_i32_trunc_saturating` and corrected all three source calls to pass the low/high words in `r0:r1` from the preceding double operation.

## Raw body and extent

Firmware: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`  
SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`  
Extent: `[0x09dc, 0x0a2a)`, 78 bytes. The last instruction is `bx lr` at `0x0a28`; the next catalogued entry begins at `0x0a2c`.

The helper accepts the IEEE-754 double bit pattern in `r0` (low word) and `r1` (high word), returns the converted result in `r0`, and uses integer-only operations. For in-range finite inputs it shifts the 53-bit significand according to the exponent and negates negative values, giving truncation toward zero. Magnitudes below one return zero. Positive overflow and positive infinity return `0x7fffffff`; negative overflow and negative infinity return `0x80000000`. NaN encodings return zero.

The raw control-flow anchors are `0x09dc`–`0x0a0a` for exponent/significand conversion, `0x0a0c`–`0x0a10` for the zero result, `0x0a12`–`0x0a22` for infinity saturation by sign, and `0x0a24`–`0x0a28` for NaN returning zero.

## Caller evidence

- At `0x108e`, `__aeabi_dadd` returns the double in `r0:r1`; the next instruction is the call to this helper at `0x1092`.
- At `0x10a0`, `__aeabi_dsub` returns the double in `r0:r1`; the next instruction calls this helper at `0x10a4`. Before the subtract, `0x109c` reloads the earlier double from `[sp,#8]`, while `r2=0` and `r3` is loaded from the literal at `0x1104`.
- At `0x1366`, `__aeabi_dadd` returns the double in `r0:r1`; the next instruction calls this helper at `0x136a`.

Source now captures the `__aeabi_dadd`/`__aeabi_dsub` results at caller `0x0fd0` and passes their low/high words explicitly. Caller `0x1290` likewise captures the double-add result before conversion. The broader decompiler model of the subsequent `0x0ea8` call in `0x0fd0` still has stack/VFP argument uncertainty; this round does not claim to resolve that separate ABI mapping.

## Boundary

Static/offline reconstruction only. No device interaction, firmware build, flash, reset, commit, or push was performed.