# Round 100 — no-op return stub

- Address: `0x1d21e`
- Extent: 2 bytes, `[0x1d21e, 0x1d220)`.
- Name: `no_op_return`.

The entire entry is `bx lr`: it makes no memory or register writes and returns with incoming `r0` unchanged. The direct call at `0x13b30` is followed immediately by `movs r0,#1` at `0x13b34`, so the caller discards the preserved return register. The next cataloged function begins at `0x1d220`.

Static/offline only. No device interaction, firmware build, flash/reset, commit, or push.
