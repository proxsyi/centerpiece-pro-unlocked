# Round 126 — Fixed-record state-bit initializer at `0x65e8`

## Finding

Named the 18-byte code entry at `0x65e8` `clear_indexed_state_bits_13_and_23_then_dispatch`. It invokes the helper at `0x16024` twice using two fixed records in the firmware image. Raw literal resolution:

| Load | Thumb PC base | Displacement | Pool address | Pool bytes | Decoded value |
|---|---:|---:|---:|---|---:|
| `ldr r0,[pc,#16]` at `0x65ea` | `0x65ec` | `+16` | `0x65fc` | `ec 04 02 00` | `0x000204ec` |
| `ldr r0,[pc,#8]` at `0x65f4` | `0x65f8` | `+8` | `0x6600` | `e4 04 02 00` | `0x000204e4` |

The record bytes are:

| Record | Bytes | Word at `+0` | Byte at `+4` | Halfword at `+6` |
|---|---|---:|---:|---:|
| `0x204ec` (first) | `30 e2 01 00 0d 00 00 00` | `0x1e230` | 13 | 0 |
| `0x204e4` (second) | `30 e2 01 00 17 00 00 00` | `0x1e230` | 23 | 0 |

## Helper and return flow

The raw helper at `0x16024` reads the index byte and mode halfword from the record, obtains the descriptor pointer from its first word, loads the state-word pointer from descriptor offset `+16` (`0x200077f0`), and applies the register-shift mask. Mode zero selects the `BIC` path, so the helper clears the indexed bit. The source model uses `1U << index` only for indices below 32 and zero otherwise, matching ARM register-`LSL` behavior without C's undefined out-of-range shift. It then loads the handler pointer through descriptor offset `+8` and exits with `bx r3`; `r0` remains the descriptor argument and the handler's `r0` result returns to the helper's caller.

At `0x65e8`, the first `BL 0x16024` processes record `0x204ec` (index 13); the function restores its saved registers, loads record `0x204e4` (index 23), and ends with `b.w 0x16024`. That tail branch propagates the second handler's return. Accordingly, the source entry now returns an unsigned 32-bit value; the helper declaration/definition was also corrected from `void` to an unsigned 32-bit return and models the indirect handler result. The first helper result is discarded, matching the raw flow.

The code extent is `[0x65e8,0x65fa)` (18 bytes), ending immediately after the tail branch. The NOP at `0x65fa` and literal words at `0x65fc`/`0x6600` lie in `[0x65fa,0x6604)`; the next entry starts at `0x6604`. The literal pool is not a separate function and no extent change was made.

## Direct callers

| Call site | Register setup and return use |
|---|---|
| `0x667e` | No arguments; immediately sets `r0=3` for the next call, discarding the result. |
| `0x6dcc` | No arguments; immediately calls `0x6a1c`, overwriting `r0`; result discarded. |

Both direct calls are within already cataloged callers. No runtime-dispatch claim is inferred for the caller functions.

## Census and safety

- Coverage after this entry: 690/974 named (70.84%), 284 unnamed; 75% requires 731 names, 41 more at the provisional denominator.
- The adjacent-extent sweep remains 543 gaps and 29 overlaps; raw census completeness is unverified.
- Static/offline analysis only. No device interaction, firmware build, flash, reset, commit, or push.
