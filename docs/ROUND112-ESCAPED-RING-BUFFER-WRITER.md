# Round 112 — escaped ring-buffer writer at `0x9704`

## Scope

Offline/static analysis only. Firmware image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`). No device interaction, firmware build, flash, reset, commit, or push.

## Entry boundary and literal data

Raw Thumb disassembly supports executable extent `[0x9704, 0x97a4)`, 160 bytes. It starts with `stmdb sp!, {r4-r9, sl, fp, lr}` and returns at `0x9798`; the conditional loop returns through the common epilogue. The next entry at `0x97ac` begins after the two 32-bit literal words at `0x97a4` and `0x97a8`, so those words are outside this function.

The PC-relative loads at `0x9714` and `0x9718` resolve independently to:

| Load | Pool word | Use established by instructions |
|---|---:|---|
| `0x9714` | `0x20000c10` | Ring-buffer object passed to claim/finish and the indirect handler |
| `0x9718` | `0x20007360` | Address containing the handler-owner pointer |

The word at `0x98d0` decodes to Thumb pointer `0x9705`. This is a reference lead; the static work here does not establish runtime dispatch or invocation.

## Behavior reconstructed from raw instructions

At entry, `r0` points to a record whose word at `+4` is saved for the later callback; `r1` is the input-byte pointer and `r2` is its length. The function tracks the number of source bytes fully consumed and retains a one-bit pending-prefix state between ring-buffer claims.

For each remaining span it calls `ring_buf_put_claim` with the ring-buffer object in `r0`, an output-pointer slot in `r1`, and remaining length in `r2`. A zero claim retries. For each claimed chunk, bytes in the inclusive range `0xab`–`0xad` receive prefix byte `0xac` unless a prefix was already emitted at the end of the prior chunk. If the prefix consumes the final output slot, the source byte remains unconsumed and the pending state carries to the next claim. The function finalizes exactly the number of output bytes written, advances source progress by output count minus inserted-prefix count, then calls the function pointer loaded from `*(uint32_t *)0x20007360 + 8` with:

- `r0`: ring-buffer object (`0x20000c10`)
- `r1`: output-byte count for this chunk
- `r2`: zero
- `r3`: the saved input-record word from `[entry_r0 + 4]`

The helper returns `1` after all requested source bytes have been accounted for. A full ring buffer can cause repeated claim attempts; that is what the raw loop does, not a proven blocking/wakeup guarantee.

## ABI and source corrections

At `0x17926`, raw instructions store the claimed buffer address through `[r1]` and return the claimed byte count in `r0`. The source body previously declared `uint32_t` but ended with a bare `return;`; it now returns the computed count.

Raw `ring_buf_put` at `0x1798a` forwards ring-buffer pointer, output-pointer slot, and remaining length in `r0`–`r2` to `ring_buf_put_claim`; it does not establish additional helper arguments. Its source definition and the `ring_buf_put_claim` call now use three arguments. The reconstructed `cdc_acm_read_cb` entry at `0xb2f4` consumes its inputs from `r0`–`r2`; its raw call at `0xb308` sets ring buffer, source pointer, and length in those registers. The decompiled source call and callback signature were corrected accordingly. All reconstructed source call expressions for `ring_buf_put` now have three arguments; this is not a claim that every raw caller has been source-mapped.

## Limits and follow-up

The raw literal pointer and observed indirect call establish a possible reference/dispatch mechanism, but not the runtime call chain or the identity/contract of the dynamic callback. No vendor, protocol, or RTOS attribution is added. A separate bounded raw scan found additional executable-looking, unmanifested entries in `[0xb06a, 0xb1c8)`; they remain uncataloged pending their own boundary, caller, and behavior checks.
