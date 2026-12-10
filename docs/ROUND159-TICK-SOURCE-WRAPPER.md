# Round 159 — 64-bit wrapper and nested helper boundaries

## Reconstructed entry

- Address: `0x15bce`
- Extent: `[0x15bce, 0x15bde)` — 16 bytes
- Name: `call_0xa6c_with_0x14c58_result_and_10_return_u64`
- Raw bytes: `08 b5 07 f0 6c fe 0a 22 00 23 ea f7 48 ff 08 bd`

The instructions push `r3` and `lr`, call the four-byte thunk at `0x1d8ac`, set `r2=10` and `r3=0`, call `0x00a6c`, then pop `{r3,pc}`. The thunk is a `B.W 0x14c58`; the existing function at `0x14c58` returns its 64-bit result in `r0:r1`. Those words are passed to `0x00a6c` in `r0:r1`, with the observed constants in `r2:r3`. The wrapper returns the target's `r0:r1`; its epilogue restores the caller's original `r3`. The label describes the transfer and register values, not a higher-level timeout, device, or peripheral role.

The `0x00a6c` target has a four-register input and a 64-bit result. Its raw return is at `0x0a9a`; the next entry begins at `0x0a9c`. Corrected its source and manifest extent from 50 bytes to 48 bytes, `[0x0a6c,0x0a9c)`, removing the two-byte overlap into that next entry.

The source model for `0x1d8ac` was also corrected to `return sys_clock_tick_get();`, matching its exact four-byte tail branch. Its address-derived name was retained: a full-image scan found 22 direct `BL` sites, including sites without a unique catalog owner and a site inside overlapping manifest extents. Caller mapping remains incomplete, so this round makes no rename or prototype claim for that thunk.

## Direct callers and result use

A full-image scan found exactly eight direct `BL` instructions to `0x15bce`. Every site lies in exactly one current manifest extent:

| Call site(s) | Caller extent | Observed result use |
|---|---|---|
| `0x1046`, `0x106e`, `0x1072`, `0x10c2` | `[0x0fd0,0x10e2)` | `r0:r1` is overwritten or discarded before use. |
| `0x1510`, `0x1610` | `[0x14f0,0x178c)` | `r0:r1` is overwritten or discarded before use. |
| `0x15be0`, `0x15bf2` | `[0x15bde,0x15c12)` | The first result is saved from `r0:r1` into `r4:r5`; the second is subtracted from it as a 64-bit value and compared with `101`. |

The source call sites now match that evidence: six discard the result, while `poll_until_helper_clears_or_101_ticks` captures both 64-bit results. `0x15bce` consumes no incoming C arguments; `r2:r3` are assigned before the calculator call. Although raw code restores incoming `r3`, the scanned callers overwrite or do not consume that value after return.

**Address correction:** `0x4068` is not a direct caller of `0x15bce`; raw code there calls `0x0eaec`. The containing function separately calls the thunk at `0x1d8ac` and `0x00a6c` at later addresses. That inlined sequence is distinct from the eight direct calls listed above.

## Source and catalog changes

- Replaced the `void`/zero-argument pseudocode with an `undefined8` zero-argument model, forwarding the 64-bit `0x14c58` result and constants `10, 0` to `0x00a6c`, then returning its result.
- Removed the inferred fifth `in_r3` argument, which is not supplied to `0x00a6c` by the raw wrapper.
- Corrected the source body at `0x1d8ac` to the observed tail-call model without changing its address-derived name.
- Corrected the `0x00a6c` extent in both source header and manifest.
- Added `tests/test_tick_count_wrapper_round159.py` before production edits. Its initial RED run exposed the stale name, ABI, thunk body, and `0x00a6c` extent.

## Verification and remaining uncertainty

- Focused tests: 6/6 passed. Full suite: 80/80 passed.
- `python3 tools/progress.py`, `python3 tools/treemap.py`, and `git diff --check` passed; the treemap contains 21 modules.
- Coverage: 729/980 (74.39%), 251 unnamed; six more names reach the provisional 75% threshold of 735. Strict non-placeholder count: 715/980, excluding 14 `thunk_FUN_########` labels. The denominator remains provisional.
- Manifest/source reconciliation: 980 rows and 980 source headers; zero duplicates, missing/extra addresses, or address/name/size mismatches; manifest and per-file source order are valid.
- Adjacent-extent sweep: 544 gaps, 28 overlaps, and 33,542 gap bytes. These figures do not establish census completeness.
- Firmware SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics: 15/38 normal-mode commands confirmed live; 259,584/262,144 bytes backed up and hash-verified; 0/10 write-class operations tested.
- While tracing the `0x14c58` return path, raw code at `0x14a0c` showed a conditional branch to `0xee54` or a zero return; `0xee54` is not in the manifest. The current `0x14a0c` manifest extent is 66 bytes and includes bytes beyond that short branch/return block, while another prologue begins at `0x14a20`. This boundary and the related gap remain unresolved and were not changed in this round.
- Static/offline analysis only. No device interaction, firmware build, flash, reset, commit, push, deployment, or Photon message; 75% has not been reached.
