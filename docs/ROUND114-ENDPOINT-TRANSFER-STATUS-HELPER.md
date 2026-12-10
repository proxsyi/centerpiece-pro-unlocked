# Round 114 — endpoint transfer status helper

## Recovered entry

- Address: `0xafbc`
- Extent: `[0xafbc, 0xaff4)`, 56 bytes. The raw entry saves registers, performs its return at `0xaff2`, and is followed by a literal at `0xaff4`; the next manifest entry starts at `0xaff8`.
- Name: `mark_matching_transfer_minus_140_and_submit_work`

Raw code saves BASEPRI, raises BASEPRI_MAX to `0x20`, and executes ISB. It calls the slot-search helper at `0xad4c` with incoming `r0`. If no matching slot exists, it restores BASEPRI and returns the zero from the lookup. If a slot exists but its word at `+4` is not `-16`, it restores BASEPRI and returns the slot pointer unchanged in `r0`. If the field is `-16`, it stores `-140`, loads the work-queue literal at `0xaff4`, and calls `k_work_submit_to_queue(queue, slot + 0x34)`; after restoring BASEPRI and executing ISB, it returns that call's `r0` status.

Two raw direct callers were confirmed: `0xa4ee` sets `r0` from `r6` before BL, and `0xa73e` sets `r0` from `r7`. Both overwrite `r0` immediately after the call, so neither consumes this helper's return. Their enclosing caller-function boundaries remain outside the current manifest census.

## Related ABI and boundary corrections

- Renamed the 40-byte `0xad4c` helper to `find_transfer_slot_by_endpoint_nonzero_status`. Raw code scans four 0x48-byte records, matching the endpoint byte and requiring a nonzero word at slot `+4`; it returns the matching slot pointer or null.
- Corrected `lookup_result_field_4_equals_minus_16` at `0x17cd8` to accept and forward the endpoint in `r0`. Raw `usb_transfer` at `0xaed8` calls it while `r0` still holds the endpoint; its source call now passes `param_1`.
- Corrected `usb_transfer_work` at `0xad78` from 230 to 256 bytes. Its reachable raw tail includes the callback call at `0xae74` and branch to its epilogue at `0xae76`; the following literal begins at `0xae78`. The next entry hypothesis at `0xae7c` is kept separate: Thumb pointer words `0xae7d` occur at `0x248d8` and `0x248e0`, but that candidate is not cataloged in this round.

## Scope

All evidence is static and offline. The two callers' return use is established, but their full function boundaries and behaviors are not reconstructed here. No device interaction, firmware build, flash, reset, commit, or push.
