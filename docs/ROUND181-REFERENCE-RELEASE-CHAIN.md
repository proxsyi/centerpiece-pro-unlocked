# Round 181: Reconstruct the Reference-Release Chain

## Summary

- Renamed the existing 142-byte entry at `0x9fc8` to
  `release_reference_and_run_callback_or_schedule_work`. The body was already
  present; raw behavior corroborates reference-bit validation, optional
  semaphore protection, reference-count decrement, final callback, and
  deferred-work scheduling. Updated the chain walker’s comment and call site.
- Corrected `0xa05c` from a 234-byte placeholder to a 250-byte function named
  `release_reference_chain_recursively_and_run_callback_or_schedule_work`.
  The old extent omitted the reachable 6-byte sem-take-failure tail at
  `0xa150..0xa156`; the raw body also contained a misreconstructed branch and
  bogus `halt_baddata()` in place of the real atomic retry/release path.
  Corrected the genuine recursive call to pass the `next` pointer in `r0`.
- Updated the Round 143 regression expectation for the corrected extent and
  added four focused Round 181 regression tests.

## Evidence

- `0x9fc8` raw range `[0x9fc8, 0xa056)` is 142 bytes and ends with
  `pop {r3,r4,r5,r6,r7,pc}`. Its raw calls include the atomic bit test at
  `0x17ae8`, the semaphore path at `0x17af4`, and chain cleanup at `0x17af8`;
  the zero-reference path invokes the stored callback and schedules work.
- `0xa05c` raw range `[0xa05c, 0xa156)` is 250 bytes. The prologue reads the
  object from `r0`; recursive call at `0xa0ae` passes the next-node pointer in
  `r0`. The false-result branch at `0xa0be` reaches the `ldaex`/`stlex` retry
  loop at `0xa0d8`, then reference-count/callback handling at `0xa0e8` onward.
  The semaphore-take failure at `0xa09a` branches to the tail block at
  `0xa150` (`mvn.w r4,#10; b.n 0xa066`), establishing the corrected end.
- At the Round 181 checkpoint, a full-image raw scan found two `bl 0xa05c`
  instructions: the recursive call and an external call at `0x75d0`. The
  external site was then in an uncatalogued gap. Round 185 located it inside
  the raw entry candidate at `0x758c`; Round 187 catalogued the 110-byte entry
  as `replace_global_pointer_0x20006548_with_0x20878` and verified the call's
  containment. The external call is now mapped to that source body. Round 192
  separately confirmed the adjacent `0x756c` as its own independent 26-byte
  entry (`write_global_status_byte_to_kv_0x236aa`), resolving the open
  hypothesis about whether that address was a standalone function.

## Verification

- Focused tests: 4/4 passed.
- Full suite: 179/179 passed.
- `tools/progress.py`: 780/1002 named functions (77.84%); 222 remain unnamed.
- Source/manifest reconciliation: 1002 rows and 1002 source headers, with no
  missing, extra, duplicate, or address/name/size-mismatched entries.
- Adjacent-extent sweep: 549 gaps, 22 overlaps, 32,098 gap bytes; census
  remains provisional pending raw boundary reconciliation.
- Separate ordering checks found one manifest inversion (`0x84f8` followed by
  `0x833c`) and out-of-address-order source headers in the
  `0x8000..0x9fff` and `0xe000..0xffff` modules. These unrelated older cluster
  placements were left untouched; address/name/size reconciliation remains
  exact.
- Firmware SHA-256 unchanged:
  `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live;
  259,584/262,144 bytes backed up and hash-verified; 0/10 write-class
  operations tested.

Static/offline analysis only. No device interaction, firmware build,
flash/reset, commit, push, or deployment.
