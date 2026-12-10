# Round 74: recovered indexed status/divider helper at 0x10004

Date: 2026-12-06

Static/offline only. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Change

Added the previously omitted 92-byte entry at `0x00010004` as `wait_for_control_bits_then_write_two_division_results`. The manifest had no entry and the module source had no function header at this address.

## Raw boundaries and behavior

The exact span is `[0x10004,0x10060)`: instructions run through the `pop {r4,r5,pc}` at `0x1005a`, the literal word `0x0001ffff` is at `0x1005c`, and the next cataloged function begins at `0x10060`.

The function takes its base pointer in `r0`. It loops until bit 24 is set in words at offsets `0xf0` and `0xf4`. For each word `x`, it computes `(x << 16) / (0x1ffff - (x & 0xffff))`, writes the two results to offsets `0xf8` and `0xfc`, and sets bit 24 in each written value. It then waits until bit 10 is set in the word at offset `0x14`. No peripheral, clock, or domain identity is assigned.

The raw image contains nine aligned words with the Thumb pointer value `0x00010005`, at `0x78d0`, `0x7a38`, `0x7a9c`, `0x7b34`, `0x7ba0`, `0x7c1c`, `0x7c9c`, `0x7d28`, and `0x7e10`. These provide reference evidence; no direct `bl` callsite or indirect invocation setup was identified.

## Limits

The source label describes only the observed register polling, arithmetic, and stores. The raw-function census remains provisional; counts are regenerated separately.
