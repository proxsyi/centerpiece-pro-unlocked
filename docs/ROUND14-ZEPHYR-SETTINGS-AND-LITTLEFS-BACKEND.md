# Round 14 — Zephyr settings subsystem + littlefs VFS backend

**Date:** 2026-12-04
**Scope:** static/offline firmware analysis only; no device interaction.
**Firmware:** `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

21 functions named this round, independently verified against pinned Zephyr source (`subsys/settings/src/`
and `subsys/fs/littlefs_fs.c`, v3.2.0 `4256cd41df6c60f1832fd2deb14edc30ac7debab`) before applying — each
checked directly against the decompiled body and, where available, caller context in this binary, not
accepted on delegated-audit claim alone.

## Zephyr settings subsystem (9 functions)

| Address | Name | Evidence |
|---|---|---|
| `0x000167fe` | `write_handler` | `settings_file.c write_handler`: `fs_seek(file,0,FS_SEEK_END)` then `fs_write`, with the `rc = rc>0 ? 0 : rc` idiom compiled as `rc & (rc>>31)`. Exact match. |
| `0x00016822` | `read_handler` | `settings_file.c read_handler`: clamps `len` against `entry_ctx->len`, seeks to `entry_ctx->seek+off`, reads, returns 0 on success. Field offsets (`param_1[0]`=file,`[1]`=seek,`[2]`=len) match the same `line_entry_ctx` struct already used by this file's confirmed `settings_next_line_ctx`/`settings_line_name_read`. Exact match. |
| `0x00017e24` | `settings_load` | Locks a mutex, walks the `settings_load_srcs` slist calling each source's `csi_load(cs,&arg)` via double-indirection (`cs_itf` is field 2, `csi_load` is `cs_itf`'s field 1), then calls the newly-confirmed `settings_commit_subtree(NULL)`, always unlocking. Matches `settings_store.c settings_load_subtree(NULL)`/`settings_load()`. Caller in `module_00004000_00005fff.c` confirmed updated. |
| `0x00017ee4` | `settings_line_len_calc` | One-line `strlen(name)+val_len+1`. Exact arithmetic match to `settings_line.c`. |
| `0x00017ef2` | `settings_line_raw_read` | Pure forwarder into `settings_line_raw_read_until` (below) with an added NULL until-char arg. Matches `settings_line.c`'s one-line wrapper exactly; corroborated by 4 call sites all matching this binary's already-confirmed `settings_next_line_ctx`/`settings_line_read_cb`/`settings_line_dup_check_cb`/`settings_line_name_read` callers of the real Zephyr function. |
| `0x0000b474` | `settings_src_register` | Single-pointer `sys_slist_append` against a fixed global `settings_load_srcs` list head/tail pair; sits immediately before the already-named `storage_backend_register_global` (`settings_dst_register`), mirroring the source's adjacent pair. Sole caller in `module_00006000_00007fff.c` confirmed updated. |
| `0x0000b5c8` | `settings_parse_and_lookup` | Two-loop bestmatch search (static handler array, stride 20 bytes = `sizeof(settings_handler_static)`, then dynamic slist), each loop calling `settings_name_steq` twice per iteration (match + tie-break) — the unique double-call idiom in `settings.c settings_parse_and_lookup`. Sole caller is the already-named `settings_call_set_handler`, calling it at exactly the position `settings_parse_and_lookup(name,&name_key)` sits in source; caller confirmed updated. |
| `0x0000b660` | `settings_commit_subtree` | Walks the same static array + dynamic slist, filtering by `settings_name_steq(name,subtree)` when non-NULL, invoking each handler's `h_commit` (4th struct field) and aggregating a sticky non-zero return code. Matches `settings.c settings_commit_subtree` under default (all-cprio-0) configuration — no other cprio-setting code exists in this corpus, so the single-pass behavior is exactly equivalent. Called from the newly-confirmed `settings_load`. |
| `0x0000b70c` | `settings_line_raw_read_until` | 6-argument signature; 32-byte (`0x20`, exact literal) `temp_buf`; computes `off = seek/rwbs*rwbs` using the `settings_io_cb` struct's 4th byte (`rwbs` field); calls `read_cb(cb_arg,off,buf,&len)` via the struct's first field. All struct-field offsets and the 32-byte literal match `settings_line.c settings_line_raw_read_until` exactly — the strongest match in this batch. |

## littlefs VFS backend (12 functions, `module_00018000_00019fff.c`)

All twelve follow the exact `fs_lock(fs)` / `lfs_*` call / `fs_unlock(fs)` / `lfs_to_errno(ret)` template
established by this binary's already-named `fs_read`/`fs_write`/etc. VFS-level wrappers (Round 10), one
layer down at the littlefs-backend level (`subsys/fs/littlefs_fs.c`). Each callee (`lfs_file_read`,
`lfs_file_write_`, `lfs_file_seek_`, `lfs_file_tell_`, `lfs_file_truncate`, `lfs_file_sync_`,
`lfs_file_close_`, `lfs_dir_read`, `lfs_deinit`, `lfs_remove`, `lfs_rename`) was already named in a prior
round, giving strong independent corroboration via argument count and call order, not just structural shape.

| Address | Name |
|---|---|
| `0x00018466` | `littlefs_read` |
| `0x0001849a` | `littlefs_write` |
| `0x000184ce` | `littlefs_seek` |
| `0x00018504` | `littlefs_tell` (the sole wrapper in the cluster that returns the raw value without `lfs_to_errno`, matching source exactly) |
| `0x0001852a` | `littlefs_truncate` |
| `0x0001855a` | `littlefs_sync` |
| `0x00018586` | `littlefs_close` |
| `0x000185b8` | `littlefs_readdir` (calls the newly-confirmed `info_to_dirent` on success) |
| `0x00018600` | `littlefs_unmount` |
| `0x00018636` | `littlefs_unlink` |
| `0x0001866a` | `littlefs_rename` |
| `0x0001842a` | `info_to_dirent` — field-offset match: `info->type==LFS_TYPE_DIR(2)` boolean collapse, `info->size` at offset 4, `info->name` (257 bytes) at offset 8 copied via `strncpy`-equivalent with trailing NUL. |

None of the 12 littlefs-backend functions have any other caller in the decompiled corpus (search confirmed
zero remaining `FUN_000184xx`/`FUN_000185xx`/`FUN_000186xx` references) — expected, since they are reached
only through the `fs_file_system_t`/`fs_dir_t` vtable, exactly as in the pinned Zephyr source.

## Verification boundary

21 functions named this round (9 settings-subsystem + 12 littlefs-backend). All caller sites across
`module_0000a000_0000bfff.c`, `module_00016000_00017fff.c`, `module_00006000_00007fff.c`, and
`module_00004000_00005fff.c` patched and confirmed via diff output; zero stray `FUN_*` references to any
of these 21 addresses remain anywhere in `src/`. `python3 tools/progress.py` reports **283/916 (30.9%)**.
Source and manifest reconcile exactly across all 916 addresses. The unit test suite passes (1/1) and
`git diff --check` passes. No firmware was built or flashed; no device command, commit, or push occurred.
