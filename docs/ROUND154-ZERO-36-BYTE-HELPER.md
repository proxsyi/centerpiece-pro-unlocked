# Round 154 — 36-byte zeroing helper

## Scope and exact evidence

Static analysis only of firmware `cp-pro-mcu-0.6.2-362dfdd`, whose image SHA-256 is `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. No device access or firmware execution occurred.

The entry at `0x1a94a` is exactly 20 bytes, interval `[0x1a94a,0x1a95e)`, SHA-256 `0610a315be14b1847819f96a04c0e6781e2e88798e4563b60c0e450d7ca17f68`. Its raw instruction bytes are `10b5232204460021013003f0bffa0023237010bd`.

## Reconstructed operation and return

At entry, the helper saves the input address from `r0` in `r4`, sets `r2=0x23` and `r1=0`, advances `r0` by one, then calls `0x1ded6`. The raw 16-byte target at `[0x1ded6,0x1dee6)` has SHA-256 `9b992ee6e518ade6aeccbcc2f9595e3383491ddd472d229742a9aba1ea9f673f`; its loop writes the `r1` byte for `r2` bytes and leaves `r0` unchanged. After the call, the wrapper writes zero at the saved original address and returns with `r0` still equal to the advanced address.

Together, these instructions zero 36 consecutive bytes starting at the input pointer and return input-pointer-plus-one. The source model uses a 32-bit unsigned address to preserve Cortex-M register arithmetic, calls the existing byte-fill model for 35 bytes at offset one, clears the first byte, and returns the advanced address. The shared `0x1ded6` entry was not renamed or otherwise changed in this round.

## Caller and boundary

A full-image Thumb `BL` scan found exactly one direct call to `0x1a94a`, at `0x188cc`, inside cataloged caller `[0x1889e,0x18918)`. Raw setup supplies the address `r6 + 36*r7 + 0xb4` in `r0`; the wrapper overwrites `r1` and `r2`, and the fill target does not consume `r3`. The source caller now uses the renamed helper with that single address expression and discards the returned pointer, consistent with its raw post-call use.

The wrapper ends at its `pop {r4,pc}` at `0x1a95c`; the next cataloged entry begins at `0x1a95e`. No literal pool or extension of the 20-byte interval is included.

## Verification and limits

`tests/test_zero_36_byte_reset_round154.py` checks the exact wrapper and fill-helper extents/hashes, full-image direct-call count, raw callsite bytes, source/manifest name and size, returned-address model, and caller expression. Focused result: 3/3 passed. The full firmware function census remains provisional; no runtime reachability beyond the observed direct call or device behavior is claimed.
