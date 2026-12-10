# Round 158 — fixed-block word initializer

## Reconstructed entry

- Address: `0x0a978`
- Extent: `[0x0a978, 0x0a990)` — 24 bytes
- Name: `write_5_words_at_0x20007370_from_r0_and_literals_return_zero`
- Raw bytes: `05 4b 06 4a 58 62 9a 62 05 4a 00 20 da 62 05 4a 1a 63 05 4a 9a 61 70 47`

The raw literal loads resolve independently to `0x20007370`, `0x0000a541`, `0x0000a245`, `0x0000a2e5`, and `0x0000a285`. The helper stores incoming `r0` at `[0x20007370+0x24]`, then stores those four literal words at offsets `+0x28`, `+0x2c`, `+0x30`, and `+0x18`, respectively. It sets `r0` to zero and returns zero. The label describes the five word stores only; no callback or peripheral role is inferred from the literal values.

## Caller and ABI evidence

A full-image Thumb `BL` scan found one direct call, at `0x0a9b4`, in the 36-byte caller `[0x0a9a4,0x0a9c8)`. The caller first invokes `0x0ab78`; if its returned `r0` is zero, it branches to the error return. Otherwise the unchanged returned `r0` is passed to this helper. The caller then overwrites `r0` with its saved `r4` value, so the helper's zero return is ignored. The source call now forwards the live `iVar1` value instead of omitting the argument.

The exact literal-pool words were read as little-endian values at their computed addresses. The helper's code extent ends at its `bx lr`; the next cataloged function begins at `0x0a9a4`. No extent change was made.

## Verification and limits

- Added `tests/test_fixed_block_word_initializer_round158.py` before production edits. The RED run failed on the unnamed manifest/source entry and on the source caller's omitted argument; the raw-body/literal test passed.
- Focused tests after the edits: 3/3 passed. Full suite: 74/74 passed. `python3 tools/progress.py`, `python3 tools/treemap.py`, and `git diff --check` completed successfully.
- Coverage: 728/980 (74.29%), with 252 unnamed. The provisional 75% threshold is 735, seven more names away. Strict non-placeholder tally: 714/980, excluding 14 `thunk_FUN_########` labels.
- Manifest/source reconciliation remains 980/980 with no duplicates or mismatches; adjacent-extent sweep remains provisional at 544 gaps, 29 overlaps, and 33,542 gap bytes.
- Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Hardware metrics unchanged. Static/offline only; no device interaction, firmware build, flash, reset, commit, push, deployment, or Photon message; 75% not reached.
