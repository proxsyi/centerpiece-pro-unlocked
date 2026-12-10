# Round 83: optional flag dispatch and offset-0x28 tail handler

Date: 2026-12-06

Static/offline only. Pinned firmware provenance and SHA-256 are recorded in Round 78. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Added entry: `0x1cfb0`

Added `dispatch_optional_flag_then_tailcall_offset40`, span `[0x1cfb0,0x1cfd2)` (34 bytes), ending immediately before the separately bounded entry at `0x1cfd2`. It begins with `push {r4,lr}` and returns or tail-branches within the span.

Raw behavior: if input offset `+0x14` is nonzero, it loads a descriptor's pointer and byte, sets `r2=1`, and calls `tailcall_handler_selected_by_flag`; that call's `r0` is discarded, while its residual `r1/r2` are retained. The function then loads a nested pointer from input `+4`, looks up a target through nested `+8` and table `+0x28`, and, if nonzero, restores saved registers and tail-branches to it with `r0` set to the nested pointer and the current `r1/r2`. If the target is null, it returns the nested pointer in `r0`.

All three raw inbound sites were checked: `0x13254` calls with `r0=[r5+4]`; `0x1d0b8` tail-branches after loading `r0=[r5+4]`; and `0x1d0cc` is the target of the cataloged load-field wrapper at `0x1d0ca`. Incoming or post-dispatch `r1/r2` are carried as explicit parameters/extra outputs in the source model rather than guessed constants. The indirect offset-`0x28` target's behavior remains unnamed.
