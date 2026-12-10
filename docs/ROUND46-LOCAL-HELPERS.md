# Round 46: local counter and masked-byte helpers

**Date:** 2026-12-06  
**Scope:** Static analysis of the pinned firmware image only. No device access,
firmware build, flash, reset, commit, or push.

## Result

Four additional functions received local behavior names after comparing
pseudocode with raw Thumb and checking direct call targets. The 75% goal remains
in progress; generated progress output is the source of the current count.

Firmware image SHA-256:
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Names and evidence

- `0x00003c0c` — `return_global_word_after_call_0x14f54_if_zero`: loads and
  preserves a word through a fixed pointer; only when that word is zero calls
  `0x14f54` with a fixed pointer; returns the originally loaded word. Raw direct
  callers include `0x3672`, `0x43f4`, `0x5b8c`, `0x5bac`, and `0x15bba`.
- `0x0000827c` — `update_indexed_counter_and_bitfields`: increments a word at
  `base + 4*index`, ORs the selected index bit into a byte, then applies a
  loaded clear-mask/set-value to a second byte and returns whether the second
  byte changed. Raw callers include tail-branch `0x8488` and call `0x16cb8`.
- `0x000083b8` — `store_input_and_merge_masked_byte`: stores the input byte
  through one fixed pointer, merges it with a second byte after clearing a
  loaded mask, stores the result, and returns whether it changed.
- `0x000083ec` — `clear_fixed_byte_and_remove_mask_bits`: clears one fixed byte,
  removes a loaded mask from another byte, stores the result, and returns
  whether it changed.

Raw Thumb contains direct BLs to `0x83b8` and `0x83ec` at `0x17306` and
`0x17338`, respectively. The nearby decompiler source does not map these raw
call sites to these symbols; that source/raw discrepancy is preserved rather
than inventing call-site labels or ABI corrections.

## Rejected lead

Codex suggested naming `0x3184` as canceling work items and clearing flags.
I rejected it after independent raw disassembly: the function's 36-byte extent
contains five direct calls to `0x1d564` and then only loads another pointer at
`0x31a6`; it does not contain the additional cancellation calls or flag stores
claimed by the pseudocode. The raw/source discrepancy remains unresolved, so no
name was applied.

## Boundaries

No device interaction, firmware build, flash, reset, commit, or push occurred.
No exact meaning was assigned to the fixed bytes, arrays, or masks. Unrelated
worktree changes were preserved.
