# Round 55: timeout, text parsing, and indexed-trigger helpers

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Four previously unnamed functions received local behavior names. Raw Thumb also resolved two decompiler pseudocode discrepancies in this area. Coverage before final regeneration is **553/918 (60.24%)**; **365** current catalog entries remain unnamed.

## Names and evidence

- `0x00014388` — `abort_indexed_timeout_and_reschedule_if_accepted` (60 bytes): obtains an index byte from a global record at `+0x10`, addresses a timeout record with 24-byte stride, aborts that timeout, and clears the corresponding byte in a separate array. If `0x1432c` accepts the input, it tail-branches to `0x14a98` with the indexed record, a literal argument, and the signed 64-bit form of `counter - 1`. Raw callers are at `0x14404` and `0x1456e`. Time units and higher-level role are not inferred.
- `0x00014f54` — `write_c_string_and_lf_via_callback` (58 bytes): when context byte `+2` bit 1 is set, sends each non-NUL byte to the callback at context `+4`, passing the context in `r1`; then sends LF (`10`) with the same context. Negative byte-callback results latch `-1` but do not stop later output; disabled output or a negative LF result returns `-1`. Raw callers include `0x1ba6` and `0x3c16`. Corrected the decompiler's LF call to include the context argument that raw Thumb preserves in `r1`.
- `0x0001507c` — `parse_radix_integer_with_end_pointer` (194 bytes): accepts radix `0` or `2…36` (rejecting `1` and values above `36`), skips ASCII space and bytes `9…13`, accepts a sign, autodetects octal/decimal, and accepts a `0x`/`0X` prefix for radix `0` or `16`. It accumulates with unsigned multiply/add and detects overflow, returns the low 32-bit result (negating modulo `2^32` for a minus sign), and optionally stores an end pointer. Invalid radix stores error `22` and returns `0`; overflow stores `34` and returns `0xffffffff`. Raw callers include `0x8ef6`, `0x8f0a`, `0x8f5c`, `0x8fa6`, and `0x8fba`.
- `0x00015e2c` — `configure_indexed_trigger_from_mask` (88 bytes): computes a 1-based trailing-zero index from the 32-bit mask using `RBIT`/`CLZ`, or uses `256` for a zero mask; builds a 16-byte descriptor with the index and a byte derived from `param_3 ^ 1`. Calls `0x1a87c` with selector `6` when both `param_3` and `param_4` are zero, selector `0` when only `param_3` is nonzero, or selector `4` when `param_4` is nonzero. When `param_3` is nonzero, writes `1 << index` at object offset `+0x34`. Raw callers include `0x200e`, `0x23d0`, `0x24be`, `0x2f42`, and `0x3314`. No peripheral identity is inferred.

Raw Thumb at `0x15e6e–0x15e72` shifts by the previously computed mask index (`r4`); the prior pseudocode instead shifted by a selector temporary fixed to `0` or `4`. The source reconstruction was corrected to use the descriptor index.

## Verification and limits

`python3 tools/progress.py` reported **553/918 (60.24%)**. Source/manifest reconciliation found **918 manifest rows and 918 source headers**, with no missing or extra addresses, no name mismatches, no duplicate addresses, and sorted manifest entries. The unit test passed (1/1), `git diff --check` passed, and treemap generation covered 21 modules. Hardware metrics remain 15/38 normal-mode commands confirmed live, 259,584/262,144 flash bytes backed up and hash-verified, and 0/10 write-class operations tested. No device interaction, firmware build, flash, reset, commit, or push occurred.
