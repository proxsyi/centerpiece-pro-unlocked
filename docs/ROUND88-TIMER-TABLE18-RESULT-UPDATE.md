# Round 88: timer start and table-offset-0x18 result update

Date: 2026-12-06

Static/offline only. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Added `0x1cf0a`: `start_timer_then_update_fields_from_table18_result`

Span `[0x1cf0a,0x1cf62)` (88 bytes). The routine derives a 64-bit value through `FUN_00000a6c` from the input field at `+8` plus `99` with the raw carry forwarded, then calls `z_impl_k_timer_start` on the object at input `+0x18`, passing the returned low/high words and zero for the remaining timer arguments.

It then loads the object at input `+4` and checks its nested table slot at `+0x18`. If present, it calls that target with `(object, input[+0x0c], 256 - input_u16[+0x50])`; if absent, it uses `-88` as the result. The result is added, with 32-bit wrap, to the word at input `+0x0c` and to the halfword at input `+0x50`. The function returns the 32-bit sum of the old halfword and the result, while storing its low 16 bits back to `+0x50`.

Verified inbound sites: tail branch at `0x1d01a` and direct call at `0x1d052`; both load the same containing-object pointer into `r0`. The tail-branch path propagates the return; the direct-call path reloads `r0` at `0x1d056`, so its return is ignored there. The extent ends at the explicit return at `0x1cf5a` and the unconditional backward branch at `0x1cf60`; the adjacent helper starts at `0x1cf62`. The table target remains unnamed; no higher-level interpretation of the result is claimed.
