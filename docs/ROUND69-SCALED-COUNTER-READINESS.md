# Round 69: scaled-counter readiness gate

Date: 2026-12-06

Static/offline only. No device interaction, firmware build, flash, reset, commit, or push.

## Change

Named the 40-byte function at `0x00004344` as `readiness_bit_if_scaled_counter_below_limit`. Updated its source reference and manifest entry. Corrected the decompiler call to the 64-bit division helper from five apparent arguments to the four register arguments established by Thumb (`r0:r1` dividend, `r2:r3` divisor with `10` in `r2` and zero in `r3`); removed the stale inferred `in_r3` value.

## Raw behavior and ABI

The exact Thumb range is `[0x4344, 0x436c)`. It calls the four-byte wrapper at `0x1d8ac` (which branches to `0x14c58`), loads the 64-bit limit from `0x0000436c`, sets divisor `10` in `r2:r3`, and calls the 64-bit division routine at `0x0a6c`. It compares the returned 64-bit quotient against the loaded limit. If the quotient is at least the limit, it returns zero. Otherwise it calls `0x0000eb88`, masks the result to bit 0, and returns that bit. The entry reads no incoming arguments and returns through `r0`.

The only direct call found in source and raw binary is `0x6ee4` in the no-argument loop at `0x6d88`. Its preceding conditions check `0x0000eb88` and a zero-valued field; a nonzero result from `0x4344` gates a call to `0xe9dc`. This supports describing the returned low bit as a readiness bit in this local caller context, without assigning units or meaning to the scaled counter or limit.

## Limits

The source label is local mechanics only. The semantic meaning and units of the 64-bit value and limit remain unverified. Catalog completeness remains provisional. Validation and project totals are recorded after regeneration.
