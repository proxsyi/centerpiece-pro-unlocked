# Round 42: local CRC, bounded-copy, mask, and callback helpers

**Date:** 2026-12-06  
**Scope:** Static analysis of the pinned firmware image only. No device access,
firmware build, flash, reset, commit, or push.

## Result

Six more functions received local behavior names. Coverage is now
**490/917 (53.44%)**. These names reflect their observed Thumb behavior and
caller context; they do not identify a CRC variant or claim exact upstream
symbols.

Firmware image SHA-256:
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Names and evidence

- `0x00016196` — `update_crc16_state_with_byte`: raw Thumb mixes a 16-bit state
  with one byte and returns the updated state. Its observed caller initializes
  the state to `0xffff`, processes a header and payload byte-by-byte, then emits
  the state as two bytes. No specific CRC-16 variant is asserted.
- `0x000169f0` — `copy_prefix_zero_capacity_tail_return_length`: obtains the
  source length; for nonzero capacity, copies at most capacity-minus-one bytes,
  writes zero at the final capacity slot, and returns the full source length.
- `0x00016ca6` — `sum_827c_results_for_set_low8_bits`: for each set bit among
  input bits 0..7, calls `0x0000827c` with that bit index and sums the results.
- `0x00016cc8` — `sum_82c8_results_for_set_low8_bits`: same iteration and sum,
  using helper `0x000082c8`.
- `0x000170b0` — `call_17008_or_set_result_minus1_if_flag`: if the byte at
  context field `param[2] + 5` is nonzero, stores `0xffffffff` at the first
  context word; otherwise tail-calls `0x00017008` with the observed fields.
- `0x000170e4` — `cancel_and_mark_byte_0d_on_minus_0x77`: calls the already
  identified delayable-work cancellation helper on the object at offset `0x18`
  and sets byte offset `0x0d` to one only when the return equals `-0x77`.

The pseudocode for `0x000161b2` remains an unresolved candidate: its displayed
return type is `void`, while its raw byte loop leaves the final state in `r0`
and a decompiler caller expression consumes a result with an inconsistent
argument list. It was not renamed or signature-corrected without raw caller
mapping.

## Boundaries

No device interaction, firmware build, flash, reset, commit, or push occurred.
No exact CRC variant, RTOS/library attribution, or unresolved caller ABI was
inferred. Pre-existing worktree changes were preserved.
