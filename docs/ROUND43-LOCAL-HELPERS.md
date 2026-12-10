# Round 43: local work, record, and state helpers

**Date:** 2026-12-06  
**Scope:** Static analysis of the pinned firmware image only. No device access,
firmware build, flash, reset, commit, or push.

## Result

Seven more functions received local behavior names. Coverage is now
**497/917 (54.20%)**. Names describe observed Thumb behavior; they do not
assert higher-level semantics beyond the recorded conditions and data movement.

Firmware image SHA-256:
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Names and evidence

- `0x00003670` — `submit_work_if_precheck_nonzero`: calls the existing check;
  if nonzero, submits the fixed work object and returns zero, otherwise returns
  `-22`.
- `0x00003884` — `set_state2_zero_region_0x88_clear_status_byte`: stores byte 2
  at one fixed address, zeroes `0x88` bytes at another, then stores zero at a
  third fixed byte address.
- `0x000038ac` — `initialize_work_items_and_zero_three_regions`: initializes
  one delayable and one regular work item, zeroes two `0x88`-byte regions, and
  zeroes one `0x558`-byte region.
- `0x00006930` — `store_first_u16_when_length_is_3n_plus_1`: accepts only a
  nonzero count `n` with total length `3n+1`; stores bytes 2 and 3 as one
  halfword, then advances through the remaining three-byte records.
- `0x000070b4` — `set_state4_when_state3_and_field_bit3_clear`: writes state 4
  only when the current state byte is 3 and bit 3 of the fixed-offset word is
  clear.
- `0x000073b4` — `register_settings_source_if_context_ready`: returns `-22`
  when the context word at offset 8 is zero; otherwise stores the fixed pointer
  at offset 4, invokes the existing settings-source registration routine, and
  returns zero.
- `0x00008074` — `lookup_valid_entry_word_by_u16_key`: scans 8-byte records,
  accepts only entries whose first word passes the existing pointer validator
  and whose halfword at offset 4 matches the input, then returns the word at
  the address stored in the entry; returns zero if no entry matches.

The raw Thumb snippets and pseudocode were compared in the read-only packet;
where source calls appear, no caller ABI corrections were made.

## Boundaries

No device interaction, firmware build, flash, reset, commit, or push occurred.
No exact RTOS/vendor attribution or unobserved record meaning was inferred.
Unrelated worktree modifications were preserved.
