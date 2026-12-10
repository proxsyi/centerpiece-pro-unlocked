# Round 79: bounded flag-selected tail dispatcher

Date: 2026-12-06

Static/offline only. Firmware image and SHA-256 remain the pinned values recorded in Round 78. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Added entry: `0x1cf6e`

Added `tailcall_handler_selected_by_flag`, span `[0x1cf6e,0x1cf8e)` (32 bytes). Four raw references were inspected: tail branches from `0x1cfa8` and `0x1cfee`, and calls from `0x1cfbe` and `0x1d1d8`. Each caller supplies `r0` as the descriptor, `r1` from a byte field, and `r2` as either 0 or 1. The next independently supported entry at `0x1cf8e` begins with `push {r4,lr}`.

Raw behavior: computes `1 << r1` (zero when the byte shift count is 32 or greater), loads a word through descriptor offset `+0x10`, and tests the mask. If the bit is set it toggles `r2`. It then tail-branches through descriptor offset `+8`, selecting the function pointer at table offset `+0x0c` when the resulting `r2` is nonzero or `+0x10` when it is zero. The selected target receives `r0` unchanged, the computed mask in `r1`, and the resulting selector in `r2`; its return value propagates through the tail branch. The name describes only this local dispatch behavior.

The helper is referenced by the Round 78 payload/CRC routine and by three other local call paths. Its target callbacks' semantics are not assigned. `0x1cfd2`, which also reaches this dispatcher, remains for a separate boundary and behavior pass.
