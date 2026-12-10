# Round 84: nested table call and optional flag-dispatch entry

Date: 2026-12-06

Static/offline only. Pinned firmware provenance and SHA-256 are recorded in Round 78. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Added entry: `0x1cf8e`

Added `call_nested_table_offset20_then_optional_flag_dispatch`, span `[0x1cf8e,0x1cfb0)` (32 bytes). Its entry saves `r4,lr`; its final paths return or tail-branch to the already bounded `0x1cf6e` dispatcher. The next independent entry at `0x1cfb0` begins with its own stack-save prologue.

Raw behavior: dereferences the pointer at input `+0`, loads an optional target through that object's `+8` pointer and table offset `+0x20`, and calls it with `r0` set to the dereferenced object and incoming `r1/r2` preserved. It then checks input `+0x10`. If nonzero, it sets `r0` to that descriptor's pointer, `r1` to its byte at `+4`, `r2=0`, restores saved registers, and tail-branches to `0x1cf6e`, propagating that target's return. If the optional descriptor is null, it returns the prior `r0` value (the dereferenced object or the first callback's result).

The only direct callsite found is `0x1d0ae`, which sets `r0=[r5+4]` and then ignores this function's `r0` by reloading it at `0x1d0b2`. Its incoming `r1/r2` values are not assigned higher-level meaning. No callback or subsystem identity is inferred.
