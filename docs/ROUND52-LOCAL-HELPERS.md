# Round 52: state, atomic-load, and tail-wrapper helpers

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Four previously unnamed catalog entries received local behavior names, and two stale source extents/bodies were corrected from raw Thumb. Coverage is **541/918 (58.93%)**; **377** cataloged entries remain unnamed. This is continued progress, not 100% completion.

Firmware SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Names and evidence

- `0x00016024` — `set_or_clear_indexed_bit_and_tailcall_handler` (44 bytes): raw Thumb reads the index byte at input offset `+4` and a halfword at `+6`, obtains the object pointer from the input's first word, then sets or clears the indexed bit in the word reached through object offset `+0x10`. It tail-calls the handler reached through object offset `+8`, passing the object, index, and flags ORed with `0x20000`. Raw callers at `0x65ec` and `0x65f6` map to `FUN_000065e8`; the second source call's stale extra arguments were removed.
- `0x00017ae8` — `atomic_load_word_and_test_bit` (12 bytes): raw Thumb performs an acquire load (`LDA`), arithmetic-shifts by the low-byte index, masks bit 0, and returns that bit. Raw call sites include `0x9fd2`, `0xa076`, `0xa0ba`, `0xa18a`, and `0x17b94`; mapped source calls were reduced to the two live ABI inputs. The source-level mapping for raw caller `0xa18a` remains unresolved.
- `0x00017cd8` — `lookup_result_field_4_equals_minus_16` (22 bytes): calls `0xad4c`; returns false for a null result, otherwise tests whether the returned object's 32-bit field at offset `+4` equals `-16`. Raw callers are `0xaee4` and `0xb17a`; one source call is mapped in the transfer path.
- `0x00016c38` — `scan_keyed_callback_entries_from_zero_index` (6 bytes): raw bytes set `r1` to zero and wide-branch to `0x80a4`, preserving the supplied object pointer. Its prior source body duplicated the scan now represented at `0x80a4`, and the manifest incorrectly assigned it 68 bytes despite adjacent entry `0x16c3e`. The source body and manifest extent were corrected to the six-byte wrapper. Raw caller `0x9602` is within `0x95e4`; the caller's source-level representation remains unresolved.

## Remaining raw/source boundary discrepancies

This round found more evidence that 918 is only the current catalog count, not yet a proven complete raw function census. Raw Thumb shows a shared tail-branch target at `0x8e74` reached by wrappers at `0x17364` and `0x1736a`; `0x8e74` has no source or manifest entry. It in turn tail-branches to raw code at `0x95e4`, also absent from the current inventory. The source pseudocode at `0x17364`/`0x1736a` appears to absorb behavior from those targets, but caller-register and stack-payload correspondence has not been fully reconciled. These entries were not guessed into the catalog in this round. Follow-up must resolve them and continue checking the raw census before treating 100% as attainable against the current denominator.

## Verification and limits

`python3 tools/progress.py` reported **541/918 (58.93%)**. Manifest/source reconciliation found **918 rows and 918 headers**, with zero missing addresses, extra headers, or name mismatches; manifest addresses are sorted and unique. The unit test passed (1/1), `git diff --check` passed, and treemap generation covered 21 modules. Hardware metrics remain 15/38 normal-mode commands confirmed live, 259,584/262,144 flash bytes backed up and hash-verified, and 0/10 write-class operations tested. No device interaction, firmware build, flash, reset, commit, or push occurred.
