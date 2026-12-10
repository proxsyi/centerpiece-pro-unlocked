# Round 47: buffer traversal and table/classifier helpers

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device
interaction, firmware build, flash, reset, commit, or push.

## Result

Four additional local behavioral labels were applied after independently
re-disassembling the candidate bodies and checking source references and raw
call sites. Coverage after progress regeneration: **517/917 (56.38%)**;
**171** additional names are required for 688/917 (at least 75%).

Firmware SHA-256:
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Names and raw evidence

- `0x00006c18` — `invoke_callback_with_each_buffer_byte`: the function computes
  `buffer + length`, loads an indirect callback from a fixed object, calls it
  with the fixed context pointer and each input byte, and returns the length.
  Raw caller `0x6cb6` supplies the buffer pointer and length. The callback's
  wider contract is unknown; no meaning is assigned to the fixed object.
- `0x000090d8` — `get_table_entry_pointer_for_index_0_to_3`: for `r0 <= 3`,
  returns the table base plus `20 * r0`; otherwise returns zero. Raw caller
  `0x16904` supplies a byte index. The table's contents are not identified.
- `0x00009694` — `classify_global_byte_by_bitmask_groups`: reads the byte at
  `DAT_000096b8`; values >= 12 return 1; otherwise a selected bit in mask
  `0x668` returns 2, a selected bit in `0x810` returns 0, and all other values
  return 1. Raw calls occur at `0x96d2` and `0x17430`; source only maps the
  latter. The source return type was corrected from `bool` to `uint` because
  raw code returns 2.
- `0x000161b2` — `fold_u16_state_over_buffer`: loads a 16-bit seed through `r2`
  or starts at `0xffff` when `r2` is null, folds each of `r1` bytes through
  `0x16196`, and returns the final state in `r0`. Raw caller `0x16112` supplies
  the input pointer, length minus two, and a null seed, then compares the
  result with the two trailing bytes. This supports a 16-bit check value, but
  does not claim a standardized CRC variant. The decompiler's `void` return,
  extra callback arguments, and pointer-advance expression conflicted with
  raw ABI/data flow; the source signature, body, and caller were corrected to
  the three-argument/returned-state behavior.

## Audit-batch discrepancy: retained `0x00008074` name

A delegated pool-1 audit recommended withdrawing the existing
`lookup_valid_entry_word_by_u16_key` label because it believed the table bounds
conflicted. Independent disassembly and literal decoding show the raw function
uses start `0x200017f4`, end `0x200018dc`, an 8-byte stride, and the same
start-before-end loop as the source. It tests the first word through `0x1d220`,
compares the halfword at entry offset `+4` with the input key, and returns the
first word through the validated pointer on a match (zero if no entry matches).
The name is retained. Raw direct callers at `0x780e`, `0x8fec`, and `0x9d94`
place a 16-bit key in `r0`; only two matching named source call references are
present, so the remaining caller/source mapping difference stays documented
rather than guessed.

## Delegated-audit batch

The four completed read-only Codex audits were treated as candidate sources,
not verification. Their outputs overlapped extensively with names already in
the manifest and included conflicting judgments on `0x161b2` and `0x8074`;
these were resolved from pinned raw instructions and caller setup above.
Codex startup also logged Cloudflare and Supabase MCP `AuthRequired` errors,
but each requested read-only CLI audit exited 0 and produced output. No audit
packet was edited.

## Verification and boundaries

Progress artifacts regenerated; unit test passed (1/1); `git diff --check`
passed. Normal-mode live-confirmed commands remain 15/38, backup/hash-verified
flash remains 259,584/262,144 bytes, and write-class hardware tests remain
0/10. No device interaction, firmware build, flash, reset, commit, or push.
