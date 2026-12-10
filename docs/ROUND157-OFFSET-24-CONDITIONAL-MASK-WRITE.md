# Round 157 — offset `0x24` conditional mask write

## Reconstructed entry

- Address: `0x1abe2`
- Extent: `[0x1abe2, 0x1abf8)` — 22 bytes
- Name: `write_1u_shifted_by_r1_to_offset_0x24_when_base_bit_clear_and_offset_bit_set_return_base`
- Raw bytes: `01 23 02 68 03 fa 01 f1 0a 42 43 6a 02 d1 19 42 18 bf 41 62 70 47`

The helper computes a one-bit mask from the low eight bits of `r1`. It reads the word at `[r0]`; if the selected bit is clear there, it reads `[r0+0x24]`. When the selected bit is set in that second word, it writes the mask itself to `[r0+0x24]` (replacing that word, not OR-ing into it). Otherwise it performs no store. The raw body does not change `r0`, so the source model returns the original base pointer.

The register-shift instruction uses the low eight bits of its shift-count register: counts 0–31 produce `1U << count`; counts 32–255 produce zero. The prior source expression could invoke C undefined behavior for counts above the type width. The corrected model explicitly checks the low-byte count before shifting; a regression test checks all 256 possible low-byte counts.

## Caller evidence

A full-image Thumb-2 `BL` scan found one direct call, at `0xd116`, inside the cataloged 48-byte caller `[0xd10c,0xd13c)`. Raw setup loads a byte from the caller's input into `r1` and sets `r0=0x40004000`; after the call, the caller overwrites `r0` before any use, so the helper's returned base is discarded. The source call now expresses the pointer argument and byte index explicitly. This call-site constant is recorded as evidence only; no peripheral identity or higher-level hardware meaning is inferred. The raw direct call establishes static caller context, not runtime reachability of the caller.

The neighboring cataloged entry at `0x1aba6` ends at `0x1abe2`; the next entry begins at `0x1abf8`. No extent change was needed.

## Verification and limits

- Added `tests/test_mask_register_write_round157.py` before production edits. Its RED run failed on the old manifest/source label, missing caller forwarding, and unsafe shift expression; the exact raw-body check passed.
- Focused regression tests after the edit: 4/4 passed. They cover the raw extent and conditional store, source name/prototype/body/return, register-shift edge counts, and the sole direct caller's register setup and discarded return.
- Coverage: 727/980 (74.18%), with 253 unnamed. The provisional 75% threshold is 735, eight more names away. The strict non-placeholder count is 713/980, excluding 14 `thunk_FUN_########` labels.
- All 980 manifest rows reconcile with 980 source headers; no duplicates, mismatches, extra addresses, order errors, or stale `FUN_0001abe2` source references. The adjacent-extent census remains provisional at 544 gaps, 29 overlaps, and 33,542 gap bytes.
- Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Static/offline analysis only; no device interaction, firmware build, flash, reset, commit, push, deployment, or Photon message.
