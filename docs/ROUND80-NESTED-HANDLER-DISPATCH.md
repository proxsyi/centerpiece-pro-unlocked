# Round 80: bounded nested-handler/optional-dispatch helper

Date: 2026-12-06

Static/offline only. Pinned firmware provenance and SHA-256 are recorded in Round 78. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Added entry: `0x1cfd2`

Added `call_offset44_handler_then_optional_flag_dispatch`, span `[0x1cfd2,0x1cff4)` (34 bytes). The raw entry saves `r4,lr`; the next independently supported entry at `0x1cff4` begins with a stack-save prologue. The function has two raw inbound routes: a direct call at `0x1d1c8`, and a tail route through the six-byte wrapper at `0x1d0c4` (which loads `[r0+4]` and branches here while leaving `r1/r2` untouched).

Raw behavior: it saves its input descriptor, loads a nested pointer from descriptor `+4`, then loads an optional indirect target through nested `+8` and table `+0x2c`. If present, it calls that target with `r0` set to the nested pointer and preserves incoming `r1/r2`; the target's `r0` result is retained. It then checks descriptor `+0x14`. If nonzero, it sets `r0` to the descriptor pointer stored there, `r1` to its byte at `+4`, `r2` to zero, and tail-branches to `tailcall_handler_selected_by_flag`. If no such descriptor exists, it returns the previous `r0` value (the nested pointer when the first target was absent, otherwise the first target's result).

The source entry uses explicit `r1/r2` parameters, and the `0x1d164` source call represents residual caller-clobbered values after the CRC helper as `extraout_r1/extraout_r2`; their exact values are not needed to establish this function's register forwarding. The wrapper at `0x1d0c4` remains uncataloged, and the indirect target at nested `+8`/table `+0x2c` is not semantically named. No higher-level callback or subsystem identity is claimed.
