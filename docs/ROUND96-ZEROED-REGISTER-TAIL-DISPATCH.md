# Round 96 — zeroed-register tail dispatcher

- Address: `0x1a6bc`
- Extent: 6 bytes, `[0x1a6bc, 0x1a6c2)`.
- Name: `tailcall_1a4ac_with_r3_zero`.

Raw body sets `r3` to zero and tail-branches to `0x1a4ac`; `r0`–`r2` remain unchanged, so the callee's return in `r0` is returned directly. The preceding function at `0x1a4ac` has a bounded extent ending exactly at this entry; the following cataloged function begins at `0x1a6c2`.

Direct caller at `0x990a` sets `r0 = sp`, `r1 = r8`, and `r2 = sp + 12` before `BL 0x1a6bc`; raw return `r0` is tested at `0x9912`. The wrapper supplies the fourth argument as zero, consistent with the reconstructed `FUN_0001a4ac` signature. No vendor or protocol meaning is assigned.

Static/offline only. No device interaction, firmware build, flash/reset, commit, or push.
