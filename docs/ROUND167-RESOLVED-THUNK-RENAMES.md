# Round 167 — Eleven resolved-target thunks renamed

## Finding

Of the project's 14 `thunk_FUN_########` placeholder entries, 11 are exact 4-byte unconditional `B.W` tail branches whose target address is *already* an independently named, verified manifest entry — the thunk's own name was simply never updated to reflect that. This matches existing precedent in the codebase (`thunk_copy_bytes`, `thunk_zero_32_bytes_store_two_words_tailcall_0x199d0`, `thunk_initialize_40_byte_record_from_flag_selected_pointers`), which already use `thunk_<target_name>` naming once the target is resolved.

Verified via raw `objdump` that each thunk is exactly 4 bytes and its only instruction is `b.w <target>`, and cross-checked each target address against the manifest to confirm it already carries a real (non-placeholder) name:

| Thunk address | Target address | Target name |
|---|---|---|
| `0x17af4` | `0x140e4` | `z_impl_k_sem_take` |
| `0x17af8` | `0x14098` | `z_impl_k_sem_give` |
| `0x18462` | `0x1401c` | `z_impl_k_mutex_unlock` |
| `0x1cce4` | `0x1bde0` | `lfs_deinit` |
| `0x1cd12` | `0x125e4` | `lfs_file_opencfg_` |
| `0x1cd16` | `0x1ccb2` | `lfs_file_close_` |
| `0x1cd1a` | `0x1cc1e` | `lfs_file_sync_` |
| `0x1cd4c` | `0x1c8aa` | `lfs_file_write_` |
| `0x1cd50` | `0x1cb70` | `lfs_file_seek_` |
| `0x1ce1c` | `0x11a0c` | `lfs_fs_size_` |
| `0x1d8ac` | `0x14c58` | `sys_clock_tick_get` |

Each was renamed `thunk_<target_name>` in both the manifest and source (formal header definition and every call site across 15 source files). No raw boundaries, extents, or call-graph facts were changed — only the placeholder-to-resolved-name mapping.

At the Round 167 checkpoint, three `thunk_FUN_########` rows remained: `0x16a1c` → `FUN_00007fe0`, `0x18008` → `FUN_00013974`, and `0x1d24e` → `FUN_0001ded6`. That count is historical, not current. The current manifest names these as `thunk_find_storage_device_by_pointer_or_name`, `thunk_handle_fatal_error_halt_and_abort_thread` (resolved in Round 249), and `thunk_fill_bytes_with_value`. A fresh manifest search finds no remaining `thunk_FUN_########` entries; this naming result does not prove catalog completeness or runtime reachability.

## Metric note

The project's official coverage metric (`tools/progress.py`) only treats a name as a placeholder if it matches `^FUN_[0-9a-f]{8}$` exactly — `thunk_FUN_########` names never matched that pattern and so were already counted as "named" in the official percentage, even before this round. This round's renames therefore do not move the official 738/981 figure, but they do materially improve the project's own stricter internal tally (which explicitly excludes `thunk_FUN_########` as a second placeholder class): from 724/981 to **735/981**, and the `thunk_FUN_########` placeholder count from 14 to 3.

## Validation and limits

- Round 167 focused regression tests: 3/3; full suite: 113/113 (four Round 139/159 regression tests needed their hardcoded old thunk names updated to match the legitimate rename — not new behavior, just updated expectations).
- Official progress unchanged: 738/981 (75.23%), per the metric note above.
- Strict non-placeholder count improved: 735/981, excluding the 3 remaining `thunk_FUN_########` labels (down from 14).
- Reconciled all 981 manifest rows with 981 source headers across 21 files: zero duplicates, missing/extra records, or name/size mismatches.
- Adjacent-extent sweep unchanged (renames do not affect extents): 541 gaps, 27 overlaps, 32,864 gap bytes.
- Treemap generated for 21 modules; `git diff --check` clean. Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up and hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, or deployment.
