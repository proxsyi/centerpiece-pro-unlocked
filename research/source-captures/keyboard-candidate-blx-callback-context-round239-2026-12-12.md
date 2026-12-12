# Candidate LittleFS callback context follow-up — Round 239 (2026-12-12)

## Scope and image identity

This candidate-static pass follows the context pointer (`r0`) observed at the
Round 238 increment callback. It is limited to the `lfs_fs_size_` caller and
its bounded `lfs_fs_traverse_` / `lfs_ctz_traverse` path. It does not establish
runtime execution. Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`,
153,296 bytes, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Caller initializes and supplies a local counter

The manifest owns `[0x11a0c,0x11a24)` as `lfs_fs_size_` (24 bytes). Forced-
Thumb disassembly shows:

```text
0x11a0c  movs r3, #0
0x11a0e  push {r0, r1, r2, lr}
0x11a10  ldr  r1, [pc, #16]  ; literal 0x11a24 = 0x0001bdd7
0x11a12  add  r2, sp, #4
0x11a14  str  r3, [sp, #4]   ; initialize local counter to zero
0x11a16  bl   0x117f8       ; lfs_fs_traverse_
0x11a1a  cbnz r0, 0x11a1e
0x11a1c  ldr  r0, [sp, #4]   ; return count on success
```

Thus the call supplies the callback in `r1`, a pointer to the zero-initialized
local counter in `r2`, and the filesystem pointer in preserved `r0`.

## Context propagation to the callback

At entry to `lfs_fs_traverse_` (`0x117f8`), instructions `0x11800` and `0x11802`
copy incoming `r1` to `r5` (callback) and incoming `r2` to `r6` (callback
context). The bounded callback invocations at `0x118c8` and `0x118d2` first
copy `r6` to `r0`, then `BLX r5`. Therefore these invocations pass the local
counter pointer as callback argument `r0`.

For the bounded `lfs_ctz_traverse` path, `0x118a4` stores `r5` and `r6` in the
outer call's stacked sixth and seventh argument slots. Inside the callee,
`0x1c1ba` loads the fifth/sixth arguments, including callback register `sl`;
`0x1c1da` and `0x1c20a` load the seventh argument from `[sp,#80]` into `r0`
before the conditional `BLX sl` calls at `0x1c1dc` and `0x1c20c`. This is the
same callback context pointer used by the callback. Combined with the exact
Round 238 leaf bytes, this statically connects this `lfs_fs_size_` path to
incrementing its local counter once per reached callback invocation and
returning that count when traversal returns zero.

## Limits and evidence

This is a bounded static data-flow trace, not a runtime observation. It does
not prove which traversal branches execute, how many callbacks occur on a live
filesystem, the full set of callers or alternate callback contexts, or any
hardware/USB behavior. The callback name remains descriptive rather than an
original symbol recovery. No device/HID access, reset, write, erase, flash, or
parity operation occurred.

Regression: `tests/test_blx_callback_context_round239.py`, pinned to the
candidate image hash. The first focused run had a test-range error: its
objdump stop address cut off the second halfword of the 32-bit BL at `0x118aa`.
The range was extended through `0x118b0`; the focused test passed 1/1, and the
serial Python suite passed 370/370.
