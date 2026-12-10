# Round 93 — fixed `-88` return helper

- Address: `0x1d3c2`
- Extent: 6 bytes, `[0x1d3c2, 0x1d3c8)`.
- Name: `return_minus88`.

Raw Thumb instructions materialize `0xffffffa8` (`-88`) in `r0` and return via `bx lr`. The reconstructed source body returns the same 32-bit value. Two direct source callsites pass setup values but do not consume the helper's return; the leaf body does not inspect arguments. The label describes only the observable return value.

Static/offline only. No device interaction, firmware build, flash/reset, commit, or push.
