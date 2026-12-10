# Round 72: recovered function-pointer targets near 0xe000

Date: 2026-12-06

Static/offline only. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Change

Added three verified code entries omitted from both the manifest and source headers:

- `0x0000e06c` (16 bytes): `store_r1_through_context_offset_0x10_or_minus22_on_zero`.
- `0x0000e07c` (12 bytes): `return_zero_or_minus134_if_unsigned_r1_gt_1`.
- `0x0000e088` (40-byte catalog span): `zero_two_fixed_ranges_0x480_bytes_each`.

## Evidence

The raw binary stores Thumb pointers to these entries as `0x0000e06d` at `0x22488`, `0x0000e07d` at `0x24258`, and `0x0000e089` at `0x1e190`. No direct `bl` callsites or indirect dispatch setup were identified; names remain limited to raw instruction behavior.

`0x0000e06c` loads a pointer from `[r0+0x10]`, returns `-22` when `r1` is zero, and otherwise stores `r1` at `[pointer+4]` and returns zero. `0x0000e07c` uses an unsigned comparison and returns `-134` if `r1 > 1`, otherwise zero. `0x0000e088` passes `r0=0x2000f459`, `r1=0`, `r2=0x480` and then `r0=0x20007455`, `r1=0`, `r2=0x480` to `0x1ded6`. The exact raw helper at `0x1ded6` performs a byte-fill loop using `r1` through the end address `r0+r2`, so these calls zero the two fixed 0x480-byte ranges. The 40-byte span includes the return/padding and two literal words at `0xe0a8` and `0xe0ac`; the next cataloged function begins at `0xe0b0`.

## Limits

These pointer values provide reference evidence, but no dynamic dispatch/caller register setup was recovered. No target behavior beyond the stated mechanics is claimed. The broader raw-function census remains provisional; verified counts are regenerated separately.
