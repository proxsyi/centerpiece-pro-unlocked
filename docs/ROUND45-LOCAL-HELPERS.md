# Round 45: local bounded-state and table helpers

**Date:** 2026-12-06  
**Scope:** Static analysis of the pinned firmware image only. No device access,
firmware build, flash, reset, commit, or push.

## Result

Five additional local behavior names were applied after comparing the candidate
pseudocode to raw Thumb. Progress artifacts and the exact coverage count are
regenerated separately after this round.

Firmware image SHA-256:
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Names and evidence

- `0x00006ae4` — `store_input_if_less_than_7_then_call_0x162d4`: accepts unsigned
  values 0–6, stores the input word, calls `0x162d4`, and returns zero; values
  above 6 return `-22` without the store/call.
- `0x00006cd4` — `store_two_return_words_from_0x1629e`: calls `0x1629e` and stores
  the returned R0/R1 pair as a doubleword at a fixed address.
- `0x00007068` — `store_value_low3_and_marker7`: writes 7 at a fixed base+`0xc8`,
  writes input masked with 7 at base+`0xc4`, and stores the full input word at a
  separate fixed address.
- `0x000078d4` — `submit_work_then_initialize_fixed_record_fields`: submits the
  fixed work object, zeroes `0x2e` bytes beginning at record+2, then stores the
  observed halfword and byte constants at offsets 0, 8, 12, 16, and 18.
- `0x00007fa8` — `compute_crc16_for_each_table_entry`: walks 8-byte entries,
  reads a word through each entry's first pointer, obtains a length via the
  existing helper, calls the verified reflected CRC-16 routine with polynomial
  `0xa001` and initial value `0xffff`, and stores the halfword at entry+4.

No meanings are assigned to fixed addresses or table records beyond these
observed operations. Opaque helper targets remain unresolved unless separately
verified.

## Boundaries

No device interaction, firmware build, flash, reset, commit, or push occurred.
Unrelated worktree changes were preserved.
