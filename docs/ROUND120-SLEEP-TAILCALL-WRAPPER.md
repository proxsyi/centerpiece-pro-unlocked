# Round 120 — Sleep tail-call wrapper at `0x15c58`

## Finding

Cataloged the four-byte entry at `0x15c58` as `tailcall_z_impl_k_sleep`. The exact raw body is one 32-bit Thumb unconditional branch, `b.w 0x148b0`; the target is the existing 44-byte `z_impl_k_sleep` entry. The wrapper changes no argument registers and returns through the target, preserving its `r0` result.

The preceding entry `0x15c4a` is 14 bytes and ends exactly at `0x15c58`. The next entry begins at `0x15c5c`; its raw body starts with `movs r3,#4` and a separate stack prologue. These adjacent boundaries support the four-byte extent without extending either neighboring entry.

## Caller ABI

The raw target at `0x148b0` reads both `r0` and `r1`: it compares them with `-1`, then on the finite-timeout path calls `z_tick_sleep` without changing either input first. Therefore the wrapper exposes and forwards both incoming words and models the target's `r0` return:

```c
undefined4 tailcall_z_impl_k_sleep(int param_1, int param_2)
{
    return z_impl_k_sleep(param_1, param_2);
}
```

All five direct `bl` callers are inside the `dispatch_command9` region and are represented in `src/usb_hid_dispatch.c`:

| Call site | `r0` setup | `r1` setup | Post-call use |
|---|---:|---:|---|
| `0x443a` | 1,000 | 0 | result discarded |
| `0x4468` | 1,000 | 0 | result discarded |
| `0x4744` | 1,000 | 0 | result discarded |
| `0x4754` | 5,000 | 0 | result discarded |
| `0x4764` | 20,000 | 0 | result discarded |

The source's five former `func_0x00015c58` references were renamed and retain the raw two-word argument setup. Although these callers discard the result, the wrapper model preserves the target's return behavior.

## Boundary and safety

- Candidate interval: `[0x15c58, 0x15c5c)` (4 bytes).
- Raw bytes at `0x15c58`: `fe f7 2a be`; disassembly resolves to `b.w 0x148b0`.
- Direct callers: five verified branch-and-link sites listed above.
- No function-pointer registration or runtime dispatch is claimed.
- Static/offline analysis only. No device interaction, firmware build, flash, reset, commit, or push.
- The raw function census and its denominator remain provisional; this entry adds one named candidate but does not establish overall completeness.
