# Round 50: nested-state record helpers

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Two local behavior names were added after checking raw Thumb instructions, exact boundaries, source callers, and the thunk target. Source ABI/return behavior was corrected for the underlying initializer and both related tail-branch wrappers. Current coverage is **533/917 (58.12%)**, with **384** functions remaining unnamed. This is continued progress toward 100%, not completion.

Firmware SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Names and evidence

- `0x00019b34` — `initialize_40_byte_record_from_flag_selected_pointers`: the 38-byte raw body reads a nested pointer and derives a selector from bits `8–9` masked by `0xc0`. When the selected value is `0x80`, it passes the address of the second input word; otherwise it passes the pointer stored there. It calls `0x19b14` with the destination and two selected inputs, stores the input-state pointer plus 12 bytes at destination offset `+32`, and returns the helper's status. `0x19b14` clears 32 bytes beginning at destination `+8`, stores its two inputs at offsets `0` and `4`, then tail-branches to `0x199d0`; this establishes the 40-byte record footprint without assigning a higher-level structure identity. Raw direct callers are `0xf332` and `0x1a5ea`.
- `0x00019c18` — `thunk_initialize_40_byte_record_from_flag_selected_pointers`: the four-byte body is a Thumb wide branch to `0x19b34`. Its source definition is now an explicit status-returning thunk with the target's two live inputs; raw caller `0x1a052` checks its returned status.

## Source corrections

- Corrected `0x19b14` to return the status from its raw tail-branch target, `0x199d0`.
- Corrected `0x19b34` to a two-input, status-returning function. Removed two stale pseudocode arguments that raw code neither reads nor forwards and restored the three-input call ABI to `0x19b14`.
- Corrected the `0x19c14` four-byte thunk to `0x19b14` to return its target status rather than duplicate the target body.
- Corrected the source definition and caller name for the `0x19c18` thunk; updated `MANIFEST.csv` accordingly.

## Verification and limits

`python3 tools/progress.py` reported **533/917 (58.12%)**; hardware metrics remain 15/38 normal-mode commands confirmed live, 259,584/262,144 flash bytes backed up and hash-verified, and 0/10 write-class operations tested. `python3 -m unittest discover -s tests -v` passed (1/1), and `git diff --check` passed. No device interaction, firmware build, flash, reset, commit, or push occurred.
