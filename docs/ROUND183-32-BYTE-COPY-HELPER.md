# Round 183 — 32-byte forward-copy helper

## Result

Renamed the 26-byte entry at `0x17414` to `copy_32_bytes_from_r1_minus_8_to_r0_return_r0`. The raw Thumb sequence subtracts 8 from incoming `r1`, copies eight 32-bit words to the incoming `r0` destination, then returns the original destination pointer.

## Boundary and caller evidence

The exact extent is `[0x17414, 0x1742e)`. The next independently cataloged entry begins at `0x1742e` with a separate prologue and call. A bounded raw-image scan found two direct `BL` sites: `0x8c30`, inside the cataloged caller at `0x8b40`, and `0x8ae2`, in an uncataloged gap. At `0x8c30`, raw setup passes `sp+24` as destination and the preserved pointer in `r4` as source base; the source call was updated accordingly. The `0x8ae2` callsite remains an unresolved caller lead and is not counted as a verified cataloged caller.

## Verification

- Test-first focused tests: 4/4 passed.
- Full suite: 188/188 passed.
- Official named-function progress: 782/1003 (77.97%).
- Manifest/source headers: 1003/1003 addresses, names, and sizes matched; no duplicate manifest addresses or extra source headers.
- Adjacent-extent sweep: 550 gaps, 22 overlaps, 32,038 uncovered bytes; denominator remains provisional.
- `git diff --check`: clean.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Static/offline only; hardware metrics unchanged. No device interaction, build, flash/reset, commit, push, or deployment.
