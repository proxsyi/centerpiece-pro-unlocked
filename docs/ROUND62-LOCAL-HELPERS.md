# Round 62: allocator, USB event, queue, and SCTimer helpers

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Seven helpers received local names from source logic and exact manifest-sized Thumb disassembly. Coverage after this round is **591/918 (64.38%)**; **327** current catalog entries remain unnamed.

## Names and evidence

- `0x0000c5d0` — `allocate_aligned_8_under_lock` (42 bytes): acquires the observed lock, requests an 8-byte-aligned allocation, records error code `0x0c` on failed nonzero-size requests, and unlocks.
- `0x0000c620` — `configure_clocks_usbhs0_and_sctimer` (248 bytes): configures clock paths and dividers, enables the observed USBHS0 PHY/device clocks, resets the referenced peripheral, initializes associated state, and calls `0x10318` with base `0x40004000`.
- `0x0000ce04` — `dispatch_usb_ep_event_type_1` (38 bytes): looks up endpoint data, proceeds only for event type 1 and non-null callback state, then tail-branches to callback slot `+0x14`.
- `0x0000ce30` — `dispatch_usb_ep_event_type_2` (38 bytes): same lookup/guard sequence for event type 2, using callback slot `+0x10`.
- `0x0000d044` — `enqueue_request_record` (38 bytes): fills request fields and appends the record to a global head/tail queue; no higher-level request category is inferred.
- `0x0000d140` — `configure_sctimer_output_channel` (122 bytes): bounds-checks the channel index, allocates one of eight available records when needed, updates channel state, and calls `0x10384` with SCTimer base `0x40004000`.
- `0x0000d1c8` — `disable_sctimer_output_channel` (42 bytes): bounds-checks the index, clears the active state bit for its mapped channel, and calls `0x10384` with a zeroed output value.

Hardware-register operations are named only by observed mechanics and explicit addresses/helper calls; this round performed no hardware operations.

## Verification and limits

Final combined validation is recorded in `docs/ROUNDS58-65-VALIDATION.md`. The 918-entry denominator remains unproven as a complete raw function census. Hardware metrics remain 15/38 normal-mode commands confirmed live, 259,584/262,144 flash bytes backed up and hash-verified, and 0/10 write-class operations tested.
