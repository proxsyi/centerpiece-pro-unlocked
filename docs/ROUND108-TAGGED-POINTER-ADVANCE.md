# Round 108 — tagged-pointer validation and advance

## Identification

- Address: `0x8e28`
- Extent: `[0x8e28, 0x8e36)` — 14 bytes
- Local name: `pointer_plus_8_if_word0_eq_0x20c68`
- Firmware: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`

## Raw behavior and boundary

The helper reads the input pointer's first 32-bit word into `r2`, loads the literal at `0x8e38` (`0x00020c68`) into `r3`, and compares them. On equality it returns the original pointer plus eight bytes in `r0`; otherwise it returns null. Both paths end at `bx lr` (`0x8e34`). The NOP at `0x8e36` is outside the 14-byte extent; the literal follows at `0x8e38`, and the next independent entry begins at `0x8e3c`.

## Caller and ABI correction

The only direct raw caller is `0x9ab2` in the function beginning at `0x9aac`. It copies incoming `r0` to `r4`, then calls the helper without changing `r0`; this establishes the one-pointer argument. After the call it copies returned `r0` to `r1`, tests for null, and on the non-null path calls `0x998c` at `0x9aba` without changing `r2` or `r3`. Since the helper left `r2` equal to the original first word and `r1` is explicitly set to the returned pointer, the source now forwards `r0=pointer`, `r1=pointer`, and `r2=*input` to the existing three-argument source model of `0x998c`.

The indirect target identity and higher-level meaning of the `0x20c68` tag remain unassigned; the name describes only the observed comparison and pointer adjustment.

## Scope

Static/offline analysis only. No device interaction, firmware build, flash, reset, commit, or push was performed.
