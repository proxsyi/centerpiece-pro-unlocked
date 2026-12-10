# Round 85: nested table offset-0x40 tail-call fallback

Date: 2026-12-06

Static/offline only. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Added entry: `0x1cebc`

Added `tailcall_nested_table_offset40_or_minus88`, span `[0x1cebc,0x1ceca)` (14 bytes). Raw instructions load the pointer at input `+8`, then load the target at table offset `+0x40`. If non-null, `bx r3` tail-branches to the target with original `r0` and incoming `r1/r2` preserved. If null, the function sets `r0` to `~0x57` (`0xffffffa8`, signed `-88`) and returns through `lr`. The source signature explicitly forwards `r1/r2` to retain the raw ABI, even though their higher-level meanings are unresolved.

Two direct `bl` callers were verified: `0x1d006` and `0x1d042`. Each passes a pointer loaded from a containing structure into `r0`; no domain-level meaning is assigned to the target or the fallback value. The 14-byte span ends at the explicit `bx lr` at `0x1cec8`.
