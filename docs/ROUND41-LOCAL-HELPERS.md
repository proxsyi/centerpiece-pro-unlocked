# Round 41: local table, clock, and indexed-state helpers

**Date:** 2026-12-06  
**Scope:** Static analysis of the pinned firmware image only. No device access,
firmware build, flash, reset, commit, or push.

## Result

Eleven additional functions received local behavior names. Coverage is now
**484/917 (52.78%)**, up from 473/917. These names describe the observed
Thumb instructions and data movement, not exact upstream/vendor symbol
identity.

Firmware image SHA-256:
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Names and raw-code evidence

- `0x00003458` — `clear_bit0_field_and_store_0x80000`: calls the existing
  helper, clears bit 0 at a fixed structure field, and stores `0x80000` at
  another fixed field.
- `0x000034d8` — `initialize_72_records_from_stride_41_u16_table`: loops over
  72 destination records with 16-byte stride, copies/zeros the observed fields,
  and reads a halfword from table indices 0, 41, 82, ... in the source table.
- `0x00003738` — `scale_41_u16_values_and_call_15c12`: for the selected record,
  multiplies 41 halfwords by 3300, arithmetic-shifts each product by 15, stores
  the results, then calls the helper at `0x00015c12`.
- `0x0000377c` — `process_68_indices_via_03738`: reads 68 bytes and calls the
  preceding transform once per byte.
- `0x00004200` — `configure_clock_tree_and_store_frequency`: performs the
  observed FRO-clock setup/attachment sequence, applies the input to clock and
  flash-cycle routines, then stores that input. No board-level role is inferred
  beyond this behavior.
- `0x000055b4` — `clamp_3_to_100_store_byte_and_call_helper_7`: clamps the input
  to 3..100, stores its low byte, calls the helper at `0x0000508c` with 7, and
  returns zero.
- `0x000056bc` — `set_then_clear_bit1_and_set_bit0_at_offset4`: performs three
  separate read-modify-write operations on the word at a fixed base plus 4;
  no peripheral meaning is inferred.
- `0x000063cc` — `set_or_clear_pair_of_8_byte_slots_from_0x60`: addresses two
  slots using separate indices offset by `0x60` and scaled by 8; stores two
  observed words for nonzero input, or zeroes both slots otherwise.
- `0x0000650c` — `clamp_3_to_100_store_byte_and_invoke_callback`: clamps and
  stores the input byte, then invokes the context callback with a zero second
  argument; returns its result or `-88` when the callback pointer is null.
- `0x00007084` — `bucket_value_by_20_50_75_thresholds`: stores 0 for inputs
  below 20, 1 below 50, 2 below 75, and 3 otherwise.
- `0x00009064` — `find_byte_in_four_entry_table_or_ff`: scans four table bytes,
  returning the matching index or `0xff` when absent.

The recorded operations were checked against the raw Thumb listings in the
read-only candidate evidence packet. The table contents and higher-level
meaning of several state fields remain unresolved; no such semantics are
encoded in the names.

## Boundaries

No device interaction, firmware build, flash, reset, commit, or push occurred.
No new caller ABI corrections or external-symbol attributions were made.
Unrelated pre-existing worktree modifications were preserved.
