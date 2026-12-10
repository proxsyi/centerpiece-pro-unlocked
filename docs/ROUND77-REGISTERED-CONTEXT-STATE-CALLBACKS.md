# Round 77: register and route context-state callback entries

Date: 2026-12-06

Static/offline only. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Added bounded entries

- `0x1ce20`, 12 bytes: `tailcall_1d164_when_byte12_at_most_1`. Raw code reads an unsigned byte at `r0+12`; for values 0–1 it tail-branches to `0x1d164`, otherwise it returns with incoming `r0` unchanged. The branch from `0x1ce72` reaches this entry after restoring the caller's saved registers. The target at `0x1d164` remains outside this round's catalog work.
- `0x1ce2c`, 92 bytes: `route_context_state_callback`. It reads bytes at input offsets `-0x3c` and `-0x3b`, calls `0x1d0c4` and `0x1d0d0` for first-byte values 0–1, and stores the latter result at input offset `+0x21c`. Values above 2 return the incoming pointer value; value 2 skips those setup calls. Later it tail-routes to `0x14098`, invokes `0x132cc`, and conditionally routes through `0x1ce20` or `0x1d0ca`, preserving the observed return values.

## Reference evidence and limits

The raw word at `0x13168` is `0x0001ce2d`. `0x13080` passes it as the second argument to `0x1d508`; the bounded `k_work_init` body at `0x1d508` clears 16 bytes at its first argument and stores its second argument at offset `+4`. This supports classifying `0x1ce2c` as a registered callback target, but does not prove a runtime invocation path. No RTOS/vendor attribution is added to either function name.

The exact spans are contiguous and nonoverlapping: `[0x1ce20,0x1ce2c)` and `[0x1ce2c,0x1ce88)`, followed by the existing entry at `0x1ce88`. The large direct callee at `0x132cc` and the tail target at `0x1d164` remain unresolved; the raw census is still provisional.
