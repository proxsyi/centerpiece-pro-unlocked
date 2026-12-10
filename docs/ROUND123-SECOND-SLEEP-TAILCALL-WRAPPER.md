# Round 123 — Second sleep tail-call wrapper at `0x15f52`

## Finding

Cataloged the four-byte raw entry at `0x15f52` as `tailcall_z_impl_k_sleep_preserving_r0_r1`. Its exact body is one 32-bit Thumb unconditional branch, `b.w 0x148b0`, to the existing `z_impl_k_sleep`. The instruction does not alter the incoming argument registers and returns through the target, preserving its `r0` result. The source model therefore forwards both target arguments and its return:

```c
undefined4 tailcall_z_impl_k_sleep_preserving_r0_r1(int param_1, int param_2)
{
    return z_impl_k_sleep(param_1, param_2);
}
```

The target at `0x148b0` compares both `r0` and `r1` against `-1`, and its return path delivers a value in `r0`. The wrapper's two-register argument model is consequently bounded by the target's raw behavior rather than inferred solely from callers.

## Adjacent dispatcher extent correction

The previously cataloged `FUN_00015ea8` extent ended at `0x15f3c` (148 bytes), but raw control flow continues beyond that point. Its `tbb [pc,r3]` at `0x15eb6` indexes a 21-byte table at `0x15eba`–`0x15ece`; decoded entries for selectors 19 and 20 target `0x15f34` and `0x15f40`. Both blocks call helpers and branch to the shared epilogue at `0x15ee4`. The raw conditional branch at `0x15ed2` also targets `0x15f46`, whose helper call returns through that epilogue; the final branch in this dispatcher tail is at `0x15f50`. Corrected `FUN_00015ea8` from 148 to 170 bytes so its extent ends at `0x15f52`. The code before `0x15f52` belongs to that dispatcher, not an independent entry; the sleep wrapper then starts at the exact next byte.

## Callers

Six raw direct `bl` instructions target `0x15f52`. Caller setup and subsequent result handling:

| Call site | `r0` | `r1` | Return use |
|---|---:|---:|---|
| `0x5c98` | 500 | 0 | discarded; `r0` replaced with stack pointer for next call |
| `0x5cfc` | 500 | 0 | discarded; `r0` replaced with stack pointer for next call |
| `0x5d52` | 100 | 0 | discarded; `r0` overwritten with 2 |
| `0x5dde` | 500 | 0 | discarded; `r0` replaced with stack pointer for next call |
| `0x5e4a` | 500 | 0 | discarded; `r0` replaced with stack pointer for next call |
| `0x5ea2` | 100 | 0 | discarded; `r0` overwritten with 2 |

The caller values corroborate the argument flow but are not encoded by the wrapper itself.

## Boundary and remaining gap

- Candidate extent: `[0x15f52,0x15f56)` (4 bytes).
- The raw word at `0x15f52` is a `b.w` to `0x148b0`.
- The corrected dispatcher extent is `[0x15ea8,0x15f52)` (170 bytes); the wrapper extent is `[0x15f52,0x15f56)` (4 bytes).
- The next cataloged entry begins at `0x15f56` with a distinct multi-register stack prologue, establishing the wrapper's end.
- No function-pointer registration or runtime-dispatch claim is made.
- Static/offline analysis only. No device interaction, firmware build, flash, reset, commit, or push.
- The raw function census remains provisional.
