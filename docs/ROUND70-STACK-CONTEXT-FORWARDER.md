# Round 70: stack-context helper argument forwarding

Date: 2026-12-06

Static/offline only. No device interaction, firmware build, flash, reset, commit, or push.

## Change

Named the 8-byte function at `0x0001800c` as `tailcall_helper_with_stack_word0_and_stack_pointer`. Updated its source definition/reference, matching manifest row, and the source call in `z_arm_svc` to pass the selected stack pointer explicitly, correcting a decompiler call-site omission.

## Raw behavior and ABI

The exact function extent is `[0x1800c, 0x18014)`, between the 4-byte tail thunk at `0x18008` and the next function at `0x18014`. Thumb instructions are `mov r1,r0; ldr r0,[r0,#0]; b.w 0x13974`. Thus the function accepts one pointer in `r0`, puts its first 32-bit word in `r0`, places the original pointer in `r1`, and tail-branches to `0x13974`; it does not alter the forwarded return path.

The only direct call found in source/raw disassembly is at `0xbff6` in the 32-byte function `z_arm_svc` (`[0xbfdc,0xbffc)`). Its raw instructions select MSP or PSP into `r0` according to `lr & 4`, preserve `r0`, then call `0x1800c`. This establishes the argument as a stack pointer in that caller context. The source call was updated to pass `uVar1`, the value from the matching MSP/PSP helper branch. The forwarded word is left unnamed as `stack_word0` rather than assigned an exception-frame field interpretation.

## Limits

At this historical checkpoint the target helper's broader semantics remained outside the local forwarding label. Round 249 later reconstructed candidate entry `0x13974` as `handle_fatal_error_halt_and_abort_thread` and corrected the SVC source model to return the saved incoming stack pointer, matching `pop {r0,pc}`. Those changes are candidate-static and do not establish runtime execution, installed-image identity, or complete ownership. Catalog completeness remains provisional.
