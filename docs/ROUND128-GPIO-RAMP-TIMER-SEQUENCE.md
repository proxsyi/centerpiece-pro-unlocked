# Round 128 — GPIO, Ramp, and Conditional Timer Sequence

## Result

Named the 114-byte entry at `0x6670`:

```text
sequence_gpio_13_23_ramp_and_start_timer_if_storage_valid_return_ramp_value
```

This is a local behavior label based on raw instructions and the direct caller. No broader hardware meaning is inferred.

## Raw extent and literal pool

The exact code interval is `[0x6670,0x66e2)`. The successful timer path reaches the common `mov r0,r4` at `0x66d6`, stack adjustment at `0x66d8`, and `pop {r4,pc}` at `0x66da`. The invalid-pointer path at `0x66dc` temporarily sets `r0=-19` and branches from `0x66e0` back to the common epilogue at `0x66d8`; the last branch ends exactly at `0x66e2`. A NOP at `0x66e2` and five little-endian literal words occupy `[0x66e2,0x66f8)`; the next cataloged entry begins at `0x66f8`.

| Load | Aligned PC | Displacement | Pool word | Bytes | Resolved value/use |
|---|---:|---:|---:|---|---|
| `0x6698` | `0x669c` | `+0x48` | `0x66e4` | `14 12 00 20` | `0x20001214`, byte destination for the ramp result |
| `0x66b2` | `0x66b4` | `+0x34` | `0x66e8` | `08 e6 01 00` | `0x0001e608`, argument to `storage_device_pointer_valid` |
| `0x66bc` | `0x66c0` | `+0x2c` | `0x66ec` | `39 65 00 00` | `0x00006539`, passed in `r1` to `k_timer_init` |
| `0x66be` / `0x66c8` | `0x66c0` / `0x66cc` | `+0x30` / `+0x24` | `0x66f0` | `a0 3a 00 20` | `0x20003aa0`, timer-object argument |
| `0x66d0` | `0x66d4` | `+0x20` | `0x66f4` | `e0 93 04 00` | `0x000493e0`, passed in `r2` to `z_impl_k_timer_start` |

## Observed behavior and return

The entry sets GPIO 23 and GPIO 13 low, calls the fixed-record state-bit routine at `0x65e8`, invokes the clamp/store helper at `0x650c` with 3, then sets both GPIOs high. It calls `0x6604` and saves the returned ramp value in `r4`; that value is stored as a byte at `0x20001214`. It reads the category byte at `0x20001217`; if the category is below 2, both GPIOs are set low again.

Next it checks the literal-derived pointer `0x1e608` with `storage_device_pointer_valid`. If the helper returns nonzero, it calls `k_timer_init` at `0x1d93a` with timer object `0x20003aa0`, literal `0x6539`, and `r2=0`, then calls `z_impl_k_timer_start` at `0x14d70`. At that call, raw setup is `r0=0x20003aa0`, `r1` unchanged from the preceding initializer, `r2=0x493e0`, `r3=0`, and two zero stack words. The raw timer-start body does not read `r1`; no semantic meaning is assigned to that residual register value.

The entry returns the ramp result in `r0` on both storage-check paths. It stores the ramp result in callee-saved `r4` at `0x669a`, and the shared exit moves `r4` back to `r0`. On the invalid-pointer path, `0x66dc` temporarily sets `r0=-19`, but the branch to `0x66d8` executes the same `mov r0,r4`, overwriting it. The source model was corrected to return the ramp value rather than the decompiler's apparent `-19` error. The timer-start callee saves/restores `r4`; the timeout-list routine `z_add_timeout` also saves/restores it on its common return path.

## Caller and ABI

A full-image direct branch/call scan found one raw direct caller, `BL 0x6670` at `0x1625e`, inside `FUN_00016242`. The caller provides no meaningful input arguments; the entry overwrites incoming `r0` before using it. The caller consumes the returned `r0`: it checks signed `<0`, caps values greater than 59 to 60, and passes the resulting value to `0x650c`.

## Validation and limits

- The 114-byte extent, separate NOP/literal lookahead, literal words, branch targets, and direct caller were checked against `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`.
- The return model follows raw `r4` preservation through the conditional timer path; the apparent `-19` value is not returned.
- The census remains provisional; this entry does not establish completeness of the raw firmware function set.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, or push.
