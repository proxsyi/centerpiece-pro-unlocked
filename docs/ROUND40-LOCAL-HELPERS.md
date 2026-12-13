# Round 40: local byte-framing, bitmap, and callback helpers

**Date:** 2026-12-06  
**Scope:** Static analysis of the pinned firmware image only. No device access,
firmware build, flash, reset, commit, or push.

## Result

Fourteen previously unnamed functions received local behavior names. Coverage
increased from 459/917 to **473/917 (51.58%)**. Names below describe observed
Thumb behavior; they do not claim exact upstream or vendor symbol identity.

Firmware image SHA-256:
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Names and raw-code evidence

- `0x00016392` — `append_escaped_byte`: emits `0xC0` as `0xDB 0xDC`, emits
  `0xDB` as `0xDB 0xDD`, otherwise copies one byte; advances the output index.
- `0x000163c8` — `initialize_delimited_buffer`: writes initial delimiter `0xC0`,
  sets the output index to 1, and returns zero.
- `0x000163d4` — `append_escaped_byte_and_return_zero`: adapts arguments to
  `append_escaped_byte` and returns zero.
- `0x000163e6` — `append_escaped_byte_sequence`: loops over the supplied input
  bytes and passes each through the byte-escape helper.
- `0x00016406` — `append_frame_delimiter`: appends `0xC0` and increments the
  output index.
- `0x00016c3e` — `copy_32_bytes_from_source_minus_8`: copies eight 32-bit words
  beginning eight bytes before the supplied source pointer.
- `0x00017350` — `test_mask_bit_or_zero_index`: returns true when the indexed
  bit is set in the mask, or when the index is zero.
- `0x00017c2e` — `encoded_value_to_single_bit_mask`: returns zero when bits
  `0x10..0x40` are present; otherwise returns a single shifted bit, adding 16
  to the shift count when input bit `0x80` is set.
- `0x000187d8` — `copy_nested_u16_to_bytes_at_16`: takes the low 16 bits of a
  nested word and stores its low/high bytes at output offsets 16 and 17.
- `0x00018ca8` — `set_bit_in_context_bitmap`: performs an indexed 32-bit-word
  OR/store at base offset `0x28`; the caller determines what that region is.
- `0x00018d0e` — `abort_and_clear_active_transfer_for_index`: when the indexed
  record's active byte is nonzero, calls the already-identified abort routine,
  marks the index in the context bitmap, and clears that byte.
- `0x000192f2` — `validate_nonempty_list_of_storage_entries`: returns `-19` for
  an empty list or any entry rejected by the existing pointer validator; returns
  zero when every entry passes.
- `0x00019398` — `call_callback_and_write_quotient`: requires and invokes an
  indirect callback; on success divides its output by a context field and writes
  the quotient plus a zero word to the output pair.
- `0x00019c50` — `advance_offset_after_optional_callback`: advances the stored
  offset and returns one for zero length, a missing callback, or a successful
  nonzero callback after the overflow/limit checks; otherwise returns zero.

The byte-framing names are local descriptions of the observed delimiter and
escape bytes. No exact protocol identity is asserted. Raw Thumb bodies were
checked against `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` with `arm-none-eabi-objdump`.

### Round 273 caller-specific clarification

Candidate calls at `0xdc38` and `0xdcf0` pass a value loaded through the
configure object's `+4` pointer field to this helper. If that value is DMA0
base `0x40082000`, then valid LPC5526 channel indices 0–22 make the helper's
base-`+0x28` word `DMA0.COMMON[0].ENABLECLR`, not a generic RAM context bitmap.
The helper's caller passes signed channel indexes and the helper has no visible
range check; the conditional `-1` path can calculate DMA reserved offsets. See
the Round 273 capture for exact branch conditions and the limits on object
provenance, invocation, and runtime effects.

## Boundaries

No device interaction, firmware build, flash, reset, commit, or push occurred.
Caller expressions with stale decompiler argument lists were not corrected in
this round; a name change is not evidence of caller ABI. Existing source/raw
caller discrepancies and unrelated worktree modifications were left intact.
