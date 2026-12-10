# Round 49: cursor and compact-encoder helpers

**Date:** 2026-12-05  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Ten additional local behavior names were applied after checking raw Thumb instructions, exact boundaries, and available direct callers. Coverage is **531/917 (57.91%)**; **386** functions remain unnamed. This is continued progress toward 100%, not completion.

Firmware SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Names and evidence

- `0x000187ce` — `store_byte_at_nested_pointer_offset_7`: the 10-byte body loads a pointer from `[r0+4]`, then another from that pointer plus 4, stores `r1` at the resulting address plus 7, and returns zero. Raw caller `0x7e98` sets `r0` from `[r4]` and `r1=1`; source caller maps to `module_00006000_00007fff.c`. No higher-level field identity is inferred.
- `0x00019ac4` — `advance_packed_entry_cursor`: the 80-byte body increments the 16-bit field at `+8`; compares it with the count at `base+16`; on exhaustion, zeroes the two 16-bit fields at `+8` and `+12`; otherwise, reads a word from the table indexed by the 16-bit field at `+10`, advances that index by `1 << (entry & 3)`, and conditionally increments the fields at `+12` and `+14` from entry bits. Raw callers include `0x19b5e`, `0x19b9a`, and `0x19be4`. The source call at `0x19b5a` omitted the live `r0` input; it was corrected to pass the cursor pointer.
- `0x00019c80` — `write_u32_varint_to_output_context`: the 80-byte body consumes the context in `r0` and unsigned value in `r1`, emits one to five base-128 bytes with continuation bits, and passes the local byte range to `0x19c50`. It returns the status from that helper. The stale four-argument/void pseudocode was corrected to a two-input status-returning function; the source call in `FUN_0000ef60` was reduced to the two inputs set by raw code.
- `0x00019d98` — `write_four_bytes_from_pointer`: the 6-byte body sets `r2=4` and tail-branches to `0x19c50`, preserving `r0` as context and `r1` as source pointer. Its status is returned. The corresponding source call's stale extra arguments were removed.
- `0x00019d9e` — `write_tagged_value_as_varint`: the 8-byte body computes `r1 = r1 | (r2 << 3)` and tail-branches to `0x19c80`; the resulting status is returned. Raw callers include the mapped-field helper at `0x19dc6` and `0x19f06`.
- `0x00019da6` — `write_mapped_u16_field_as_varint`: the 52-byte body masks the low nibble of the byte at structure offset `+22`, uses a `TBB` table to select a small tag, loads the 16-bit value at `+16`, then tail-branches to `0x19d9e`; unsupported selector values return zero. The raw table bytes at `0x19db6` are `06 06 06 06 0e 0a 0c 0c 0c 0c 10 0c`, giving selector-to-tag mapping `0–3→0`, `4→5`, `5→1`, `6–9→2`, and `11→2`; selector 10 and values above 11 branch to a zero-status return without writing. This corrects no guessed protocol identity. A raw call at `0x9ed4` has unresolved `r0` provenance; the label describes the callee's verified mechanics only.
- `0x00019dda` — `write_length_prefixed_buffer`: the 32-byte body first calls `0x19c80` with the supplied length; on nonzero status it tail-branches to `0x19c50` with the original context, buffer, and length, returning that status. Raw call sites include `0x9ee4`, `0x16926`, `0x1694c`, `0x174b6`, `0x174dc`, `0x1755a`, and `0xf008`. Source call expressions were reduced to the three raw inputs; tail-call status propagation was restored at `0x1692e` and `0x174be`.
- `0x00019b5a` — `advance_packed_cursor_and_test_index_nonzero`: the 22-byte routine calls the cursor-advance helper and `0x199d0`, then returns whether the 16-bit field at cursor offset `+8` is nonzero. The raw input cursor is preserved in `r4`; stale source argument details were corrected.
- `0x00019b70` — `seek_cursor_to_matching_6bit_value`: the routine bounds-checks the requested value against the table count, advances the packed cursor, and compares the requested value against the six-bit value extracted from each table word. It returns success/failure; no higher-level entry identity is inferred.
- `0x00019bd2` — `seek_cursor_to_entry_kind_10`: the routine checks the low nibble of the byte at cursor offset `+22`, then advances through packed entries until the extracted kind equals 10 or the cursor returns to its starting index. No protocol or record identity is inferred.

## Boundary and source corrections

- `0x19cda` is 190 bytes, ending immediately before the separate six-byte helper at `0x19d98`; the previous 200-byte extent overlapped following entry points.
- `0x19da6` is 52 bytes, ending at the separate function entry `0x19dda`; the previous 40-byte extent was short.
- Updated `MANIFEST.csv` and matching source headers for both boundary corrections. Remaining caller/source gaps are not papered over with inferred semantics.

## Verification and limits

Progress reconciled to **531/917 (57.91%)** after including the three packed-cursor helper names. Unit tests and `git diff --check` were rerun after Round 50 edits; see `docs/ROUND50-LOCAL-HELPERS.md` for the combined validation. Normal-mode live-confirmed commands remain 15/38; backed-up/hash-verified flash remains 259,584/262,144 bytes; write-class hardware tests remain 0/10. No device interaction, firmware build, flash, reset, commit, or push occurred.
