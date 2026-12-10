# Round 102 — double comparison flag bridge

- Address: `0x0968`
- Extent: 16 bytes, `[0x0968, 0x0978)`.
- Name: `double_compare_set_flags_preserve_r0`.

Raw instructions call `__cmpdf2` with incoming `r0`–`r3`, compare its result in `r0` against zero, execute `cmnmi.w r0,#0` on the negative path, then `pop {r0,pc}`. The saved incoming `r0` is restored for the return; the condition flags remain available to the caller. The label is bounded to the observed comparison/flag bridge and preservation of `r0`.

Raw caller evidence:

- `0x0958` rearranges `r0`–`r3` as `(r2,r3,r0,r1)` and tail-branches to `0x0968`; the source wrapper now returns the helper's preserved `r0` instead of discarding it.
- `0x0978`, `0x098c`, and `0x09a0` call `0x0968` with incoming register words unchanged, then use `EQ`, `CC`, and `LS` conditions respectively to produce booleans.
- `0x09b4` and `0x09c8` call the reversed-order wrapper at `0x0958`, then use `LS` and `CC` to produce booleans. The source declarations and calls for the five boolean wrappers, plus the reversed-order wrapper at `0x0958`, now carry the four raw input words explicitly.
- In the raw caller at `0x0fd0`, calls at `0x0ff6`, `0x1014`, and `0x1038` pass the computed double words and the literal-pool constants `0x407f4000`, `0x4082c000`, and `0x409db000` in the registers consumed by the compare wrappers. The decompiler omitted its incoming VFP `d0`/`d1` inputs; the source now marks these as `in_d0`/`in_d1` and forwards them rather than leaving no-argument helper calls.

The source marks the helper as an evidence/ABI abstraction: portable C cannot express APSR condition flags as a normal function result. It does not claim additional floating-point policy beyond the observed `__cmpdf2` call and flags consumed by these wrappers.

Static/offline only. No device interaction, firmware build, flash/reset, commit, or push.
