# Round 81: field-load tail wrapper into callback helper

Date: 2026-12-06

Static/offline only. Firmware provenance and pinned SHA-256 are recorded in Round 78. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Added entry: `0x1d0c4`

Added `load_field4_then_tailcall_1cfd2`, span `[0x1d0c4,0x1d0ca)` (6 bytes). The exact body is `ldr r0,[r0,#4]` followed by a wide unconditional branch to `0x1cfd2`; `r1` and `r2` pass through unchanged. The raw caller at `0x1ce44` sets `r0` to its `r5` context pointer before calling this wrapper. The adjacent `0x1d0ca` entry is a separate 6-byte load-and-tail-branch wrapper, independently reached from `0x1ce84`, and is not named in this round.

The source wrapper forwards `r1/r2` explicitly to the already cataloged `0x1cfd2` helper. The `route_context_state_callback` source uses `extraout_r1/extraout_r2` to retain those incoming machine registers at the wrapper call; these are register-forwarding placeholders, not claims that the callback has three meaningful application parameters. No runtime invocation or higher-level callback semantics are inferred.
