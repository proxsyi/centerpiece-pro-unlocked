# Round 127 — Five-Step Ramp Controlled by Register Bit

## Result

Named the 98-byte entry at `0x6604`:

```text
ramp_value_by_5_until_0x400380d0_bit3_clear_or_100
```

This is a local behavior label. The meaning of the register, bit, and output values is not established.

## Raw boundary and literals

Disassembly of the exact code interval `[0x6604,0x6666)` ends at the `pop {r4,r5,r6,pc}` at `0x665a` and its reachable tail blocks at `0x665c`–`0x6664`. The next raw bytes are a NOP at `0x6666`, then two literal words:

- `0x6668`: bytes `00 80 03 40`, value `0x40038000`; the routine loads this base and reads its word at offset `0xd0`, address `0x400380d0`.
- `0x666c`: bytes `15 12 00 20`, value `0x20001215`; used as a byte-output pointer.

The pool ends at `0x6670`, where the next cataloged entry begins. No extent change was needed.

## Observed behavior

Raw register flow shows the entry:

1. Calls `0x7068` with `r0=7`, initializes the step value to 5, then repeatedly adds 5, zero-extends the byte, and passes the incremented value in `r0` to `0x650c`.
2. Calls `z_impl_k_sleep` at `0x148b0` with `r0=200`, `r1=0` after each attempted step.
3. Loads the word at `0x400380d0`, shifts it left by 28, and branches on the sign flag. This tests original bit 3. If bit 3 is set, it repeats unless the attempted value is 100. If bit 3 is clear, it stores and reapplies the prior step, then exits the ramp loop.
4. Passes the selected step to `0x7084`. That helper compares against 19, 49, and 75 and writes category 0, 1, 2, or 3 at `0x20001217` (ranges `<=19`, `20–49`, `50–74`, and `>=75`). The routine reads that category, maps 0/1 to 0, 2 to 85, and 3 to 100, then stores the mapped byte through `0x20001215`.
5. Calls `0x7068` with `r0=1`, returns the selected ramp step in `r0`.

The source bit test now uses `(*(uint *)(iVar1 + 0xd0) & 8U) == 0U`, matching the raw bit-3 condition without relying on a signed left shift.

## Caller and ABI

A full-image direct-branch scan found one direct call: `BL 0x6604` at `0x6694`, inside `sequence_gpio_13_23_ramp_and_start_timer_if_storage_valid_return_ramp_value`. The callee consumes no incoming argument; it sets `r0=7` before its first call. The caller uses the returned `r0` as a byte and stores it at `0x20001214` (the literal at `0x66e4`). No indirect dispatch or broader semantic meaning is claimed.

## Validation and limits

- Firmware image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`.
- Raw instructions, extent, literal words, and caller register flow were checked offline.
- No device access, firmware build, flash, reset, commit, or push was performed.
- This catalog addition does not establish that the overall raw function census is complete; the extent sweep still has uncovered intervals and overlaps.
