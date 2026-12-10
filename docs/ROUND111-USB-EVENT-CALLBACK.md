# Round 111 — USB Event Callback and Byte Store

## Scope

Static/offline reconstruction only. Firmware image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (153,296 bytes), SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. No device interaction, firmware build, flash, reset, commit, or push.

## Newly cataloged entries

| Address | Code extent | Bytes | Local name |
|---|---:|---:|---|
| `0x7ec8` | `[0x7ec8, 0x7ece)` | 6 | `store_byte_to_0x20001219` |
| `0x9670` | `[0x9670, 0x9684)` | 20 | `usb_enable_with_96bc_callback_pointer_normalize_nonzero_to_minus22` |
| `0x96bc` | `[0x96bc, 0x96f6)` | 58 | `update_usb_event_state_and_submit_work` |

The sizes count executable instructions only, not adjacent alignment/padding or literal-pool data. The following boundaries are supported by the next independent entries/prologues: `0x7ed4`, `0x9688`, and the `0x9704` prologue. The `0x9704` candidate itself remains uncataloged and unverified.

## Raw evidence

### `0x7ec8`

Raw instructions load the literal at `0x7ed0` (`0x20001219`), store the low byte of incoming `r0` to that address, then `bx lr`. The extent is six instruction bytes; the alignment NOP and literal are outside the code extent. The only direct call found in a full-image disassembly is `bl 0x7ec8` at `0x96c8`, with `r0` set to event value `1` by the preceding compare path.

### `0x9670`

The body pushes `{r3,lr}`, loads the word at `0x9684` (`0x000096bd`), calls `usb_enable` at `0xa9cc`, and tests the returned `r0`. A zero result is returned unchanged; any nonzero result is replaced with `-22` (`mvn r0,#21`). The incoming `r0` is overwritten; incoming `r1` is forwarded unchanged as `usb_enable`'s second argument. The odd literal is the Thumb pointer to `0x96bc`.

The aligned word at `0x1e1d8` is `0x00009671`, a Thumb pointer to this entry. Neighboring eight-byte-spaced words at `0x1e1c0`, `0x1e1c8`, and `0x1e1d0` are `0x7fa9`, `0x17343`, and `0x99f5`; the intervening words are zero. This is reference evidence only: no runtime dispatch through this table was established, and no direct call to `0x9670` was found.

At `0xa9cc`, raw code stores its incoming `r0` at USB-context offset `+0x20`; therefore the `0x96bc` pointer is passed into and retained by `usb_enable`. This establishes a configured callback-pointer reference, not proof that the callback is later invoked.

### `0x96bc`

The function compares the incoming event value in `r0` against `10`, saves it in `r4`, and returns `10` unchanged on the special path. For other values, it calls `0x7ec8` only when the value is `1`, stores the low byte to `0x2000123a`, and calls the existing classifier at `0x9694`.

Literal loads resolve independently to:

- `0x96f8` → `0x2000123a` (event byte)
- `0x96fc` → `0x20009c03` (byte flag)
- `0x9700` → `0x20000c00` (work item passed to `k_work_submit`)

If the classifier returns `2`, the function preserves the current flag byte and sets bit 0 when the event value is `3`; otherwise it stores zero to the flag. It then tail-branches through `0x141e8` after loading the fixed work-item pointer, so its return is the work-submission status.

## Return-ABI correction

Raw code at `0x141e8` moves incoming `r0` to `r1`, loads the fixed queue pointer into `r0`, and tail-branches to `0x1d542`. That function calls `0x1d51a`, preserves the returned status through its priority-adjustment path, and returns it in `r0`. The `0x1d51a` wrapper passes the work pointer and address of its saved queue pointer to `0x14134`; the callee's status remains in `r0` while BASEPRI is restored.

Accordingly, source signatures/bodies were corrected so `k_work_submit` returns the forwarded status, `k_work_submit_to_queue` accepts the raw queue/work pair and returns the status, and `z_work_submit_to_queue` accepts two raw arguments and returns the result from `submit_to_queue_locked`. Its source call now passes only the two registers consumed by `0x14134`. Existing source call sites of `k_work_submit_to_queue` pass two arguments; `k_work_submit` has one argument. The existing source caller at `0x1ced0` already returns `k_work_submit`'s result, consistent with the raw tail branch.

**Decompiler/raw discrepancy retained explicitly:** the existing high-level bodies for `0x1d51a` and `0x1d542` also contain apparent calls/conditions involving `isCurrentModePrivileged`, `getBasePriority`, and `setBasePriority`. Those are not direct-call instructions in the bounded raw bodies. Raw code directly reads/writes BASEPRI, uses `BASEPRI_MAX`, executes ISB, calls `0x14134`/`0x1d77c`, and preserves the status in `r0`. This round corrects the ABI and status path but does not treat those extra decompiler-level helper expressions as verified raw calls.

## Limits

The pointer at `0x1e1d8` and the stored callback pointer do not establish runtime invocation. The broader function census and the candidate at `0x9704` remain provisional. No hardware behavior or write-class operation was tested.
