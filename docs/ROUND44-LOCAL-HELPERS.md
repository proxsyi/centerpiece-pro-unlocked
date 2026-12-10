# Round 44: local callback and record helpers

**Date:** 2026-12-06  
**Scope:** Static analysis of the pinned firmware image only. No device access,
firmware build, flash, reset, commit, or push.

## Result

Seven more functions received local behavior names. Coverage is now
**504/917 (54.96%)**. The names intentionally preserve opaque helper addresses
and avoid interpreting callback or record semantics that are not established.

Firmware image SHA-256:
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Names and evidence

- `0x0001605a` — `normalize_byte_and_tailcall_0x6c3c_if_length_one`: only when
  the second argument is 1, normalizes the first input byte through a helper,
  then tail-calls `0x6c3c` with the one-byte buffer and length.
- `0x000160a6` — `tailcall_0x6c3c_with_opcode_0x10_one_byte`: stores the low byte
  of the first input on the stack and tail-calls `0x6c3c` with first argument
  `0x10`, pointer to that byte, and length 1.
- `0x0001628a` — `invoke_nested_0x20_callback_if_nonnull`: loads a callback from
  the object pointer at offset 8 and nested offset `0x20`; branches to it with
  the original R0 value only if nonzero.
- `0x00016480` — `initialize_record_if_two_inputs_nonzero`: requires a nonzero
  record pointer and second argument; writes byte 1 at offset 12, the second
  argument at offset 0, the third argument at offset 8, clears offset 4, and
  returns zero; otherwise returns `-1`.
- `0x000187ec` — `call_0x17c4c_with_byte_if_flags_allow`: checks nested bytes at
  offsets `0x13` and `0x14` for set/clear, then loads a byte through the nested
  object and tail-calls `0x17c4c`; otherwise returns `-11`.
- `0x000191f2` — `invoke_masked_linked_list_callbacks`: traverses nodes using
  the first word as next pointer, tests each node's mask, and calls the node's
  callback with the containing object when the selected bit is set. The mask's
  index scheme and callback contract remain unknown.
- `0x00019b14` — `zero_32_bytes_store_two_words_tailcall_0x199d0`: zeroes 32 bytes
  at record+8, stores the two incoming words at offsets 0 and 4, and tail-calls
  `0x199d0` with the record pointer.

Raw Thumb was independently checked against the read-only packet pseudocode.
Opaque helper targets remain opaque; no exact SDK/RTOS identity or data-domain
semantics are inferred.

## Boundaries

No device interaction, firmware build, flash, reset, commit, or push occurred.
Unrelated worktree changes were preserved.
