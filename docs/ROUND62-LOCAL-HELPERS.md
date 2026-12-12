# Round 62: allocator, USB event, queue, and SCTimer helpers

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Seven helpers received local names from source logic and exact manifest-sized Thumb disassembly. Coverage after this round is **591/918 (64.38%)**; **327** current catalog entries remain unnamed.

## Names and evidence

- `0x0000c5d0` — `allocate_aligned_8_under_lock` (42 bytes): acquires the observed lock, requests an 8-byte-aligned allocation, records error code `0x0c` on failed nonzero-size requests, and unlocks.
- `0x0000c620` — `configure_clocks_usbhs0_and_sctimer` (248 bytes): configures clock paths and dividers, enables the observed USBHS0 PHY/device clocks, resets the referenced peripheral, initializes associated state, and calls `0x10318` with exact-part `PINT_BASE_NS` (`0x40004000`). The generated routine name does not identify that passed base as SCTimer.
- `0x0000ce04` — `dispatch_usb_ep_event_type_1` (38 bytes): looks up endpoint data, proceeds only for event type 1 and non-null callback state, then tail-branches to callback slot `+0x14`.
- `0x0000ce30` — `dispatch_usb_ep_event_type_2` (38 bytes): same lookup/guard sequence for event type 2, using callback slot `+0x10`.
- `0x0000d044` — `enqueue_request_record` (38 bytes): fills request fields and appends the record to a global head/tail queue; no higher-level request category is inferred.
- `0x0000d140` — generated label `configure_sctimer_output_channel` (122 bytes; semantic identity unverified): bounds-checks the selector, uses one of eight available records on the traced allocation branch, updates candidate state, writes candidate `INPUTMUX.PINTSEL` through the packed writer on the traced path, and calls `0x10384` with exact-part `PINT_BASE_NS` (`0x40004000`).
- `0x0000d1c8` — generated label `disable_sctimer_output_channel` (42 bytes; semantic identity unverified): follows the candidate mapped-slot path and tail-branches to `0x10384` with `PINT_BASE_NS` in `r0` and zero in `r3`; runtime slot/table state and behavior remain unresolved.

Round 218–219 exact-part follow-up resolves helper `0x10384` as a candidate PINT-register/table path. Routine `0x10318` conditionally passes the candidate table at `0x200079b8`, zero, and length 32 to byte-fill helper `0x1ded6` when `r0=0x40004000`; this clears that 32-byte range if reached. Its other-base branch emits `STRD r2,r2,[r3]` after zero setup, but the instruction's memory effect is not asserted here. The only bounded direct caller of `0x10318` is `0xc70e` in `[0xc620,0xc718)`; another decoded transfer at `0xd0f6` is in manifest gap `[0xd06a,0xd10c)` and is not counted as a confirmed caller. These are candidate-static facts only, not proof of execution, callback registration/dispatch, complete table extent, hardware pin mapping, or ADC DMA request routing. See `research/source-captures/keyboard-candidate-pint-callback-slot-round218-2026-12-11.md`, `research/source-captures/keyboard-candidate-pint-callback-init-round219-2026-12-11.md`, and the corresponding Round 218/219 tests.

Hardware-register operations are named only by observed mechanics and explicit addresses/helper calls; this round performed no hardware operations.

## Verification and limits

Final combined validation is recorded in `docs/ROUNDS58-65-VALIDATION.md`. The 918-entry denominator remains unproven as a complete raw function census. Hardware metrics remain 15/38 normal-mode commands confirmed live, 259,584/262,144 flash bytes backed up and hash-verified, and 0/10 write-class operations tested.
