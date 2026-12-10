# Round 67: storage callback boundaries and status mapping

**Date:** 2026-12-06  
**Scope:** Static/offline analysis of the pinned firmware (`cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`). No device interaction, firmware build, flash, reset, commit, push, or network access.

## Result

Added the separately bounded status-mapping function at `0x0000cb24`; corrected and named the erase, write, and read storage callback wrappers at `0x000183de`, `0x000183f2`, and `0x0001840e`; and corrected the selector-dispatch extent at `0x00015e0e`. Current catalog coverage after regeneration is **609/926 (65.77%)**, with **317** catalog entries still unnamed. The 926-entry denominator is still provisional and is not a proven raw-function census.

## Raw evidence

- **`0x0000cb24`, 26 bytes — `map_storage_status_through_error_table_or_minus5`:** A nonnegative input returns zero. Negative inputs are offset by `0x5a`; indices through `0x58` return a sign-extended byte from the table pointer stored at `0xcb40` (`0x23a1e`). Inputs outside that range return `-5`. The code body ends at `0xcb3e`; the following alignment NOP and literal are excluded, consistent with `lfs_to_errno` at `0xcb08` excluding its literal pool. Raw tail-branch callers are `0x183ee`, `0x1840a`, and `0x18426`.
- **`0x000183de`, 20 bytes — `erase_scaled_storage_span_and_map_status`:** Calls `storage_device_erase` with the object handle, `block_index * object[7]`, and `object[7]`, then tail-branches to `0xcb24`. The exact body ends at `0x183f2`; the previous 46-byte catalog span improperly included the next routine.
- **`0x000183f2`, 28 bytes — `write_scaled_storage_span_and_map_status`:** Raw stack/register setup maps the five wrapper inputs to the storage helper as `(handle, block_index * stride + suboffset, buffer, length)`. It then tail-branches to `0xcb24`.
- **`0x0001840e`, 28 bytes — `read_scaled_storage_span_and_map_status`:** Uses the same input mapping for `storage_device_read`, then tail-branches to `0xcb24`.
- **Callback-table evidence:** The mount configuration assigns slots `[1]`, `[2]`, and `[3]` to read, write, and erase, respectively. Literal words at `0xcdf8`, `0xcdfc`, and `0xce00` contain Thumb pointers `0x1840f`, `0x183f3`, and `0x183df`, confirming the three callback addresses.
- **`0x00015e0e`, 22 bytes — `dispatch_selector_7_or_12`:** Compares `r0` with 7 and 12; tail-branches to `0x7f5c` or `0x7f84` with the argument registers unchanged; otherwise returns `-134`. The code ends at `0x15e24`, where the existing eight-byte `zero_two_u32s_at_param` begins. The former 86-byte manifest span incorrectly ran across both adjacent routines. No direct source caller for `0x15e0e` was found; a read-only audit's claimed caller at `0x171fa` is not supported by raw disassembly, which branches to `0x17364`, `0x1736a`, or `0x17370` instead.

## Audit-batch disposition

- The `0x18000–0x19fff` reviewer proposed `0x19dda` as `write_varint_then_advance_output`; the authoritative manifest already names that address `write_length_prefixed_buffer` (32 bytes), so the proposal was not applied. The report's `0x19cda` overlap claim is stale against the current catalog: its 190-byte span ends exactly at `0x19d98`, the next entry. Its raw extent still warrants independent census validation.
- The `0x14000–0x15fff` Codex packet included proposals at `0x15de4`, `0x15e2c`, and `0x15f56` that are already named in the authoritative tree. Its `0x15e0e` proposal was independently checked and applied with the corrected 22-byte boundary; the reported caller mapping was rejected as described above. The Claude audit failed before reading the packet with HTTP 429; the reported reset was December 7, 2026 at 4 p.m. ET.
- One `0x16000–0x17fff` audit could not run because its isolated scratch repository lacked the candidate packet. A second audit returned proposals at `0x17364`, `0x1736a`, `0x1738e`, `0x173b4`, and `0x17cd8`, all already named in the authoritative tree. Its unresolved notes include the `0x17ae8` one-byte manifest extent versus a four-byte raw instruction and missing caller/continuation evidence for other candidates.
- Audit output was partial/truncated; no unverified proposal was applied. All findings above were independently checked against the current source/manifest or raw firmware before edits.

## Validation

`tools/progress.py` reported 609/926; `tools/treemap.py` generated 21 modules; the repository unit test passed (1/1); `git diff --check` passed. A full source/manifest reconciliation found 926 rows and 926 source headers, sorted and unique, with no missing/extra headers or address/name/size mismatches. This validates catalog bookkeeping only, not raw census completeness.
