# Round 16 — Zephyr VFS fs_mount cluster + littlefs open/opendir/closedir

**Date:** 2026-12-04
**Scope:** static/offline firmware analysis only; no device interaction.
**Firmware:** `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Exact mappings (`module_0000c000_0000dfff.c`)

All verified directly against pinned `subsys/fs/fs.c`, `subsys/fs/fs_impl.c`, `subsys/fs/littlefs_fs.c`
(v3.2.0 `4256cd41df6c60f1832fd2deb14edc30ac7debab`) and `arch/arm/core/aarch32/mpu/arm_mpu.c` (v2.7.0
`3f826560aaf81a444018293bd6acce3c339fe150`) before applying.

| Address | Name | Evidence |
|---|---|---|
| `0x0000c390` | `arm_core_mpu_disable` | `DataMemoryBarrier(0x1f); MPU->CTRL=0;` — exact two-statement match to `arch_arm_core_mpu.c`'s `arm_core_mpu_disable()`, and the disable-counterpart sitting immediately after this file's already-named `arm_core_mpu_enable` (same `+0x94` MPU_CTRL register offset). |
| `0x0000c748` | `fs_type_get` | Fully-unrolled 2-entry filesystem-type registry lookup (this firmware registers exactly 2 backends). Matches `fs.c`'s `fs_type_get(int type)` → `registry_find`. Sole caller is `fs_mount`, called exactly where `fs_type_get(mp->type)` sits in source. |
| `0x0000c9ac` | `fs_mount` | Field-for-field, error-code-for-error-code match to `fs.c fs_mount()`: struct `fs_mount_t` offsets `0x8`=type, `0xc`=mnt_point, `0x10`=fs_data, `0x18`=mountp_len all used exactly as laid out in the pinned header; literal return codes `-0x16`/`-0x10`/`-2`/`-0x86` match `-EINVAL`/`-EBUSY`/`-ENOENT`/`-ENOTSUP` exactly. Caller in `module_00004000_00005fff.c` confirmed updated. |
| `0x0000cabc` | `fs_impl_strip_prefix` | Line-for-line match to `fs_impl.c`'s one-function body: null-guard, advance pointer by `mp->mountp_len` (offset `0x18`, confirmed consistent with `fs_mount`'s use of the same offset), fall back to a static `"/"` constant if the result is empty. Five call sites across `module_0000c000_0000dfff.c` and `module_00018000_00019fff.c` confirmed updated. |
| `0x0000cae0` | `release_file_data` | Matches `littlefs_fs.c`'s `release_file_data(struct fs_file_t*)`: conditionally releases a cache block (`config.buffer`/`cache_block` fields near struct tail), unconditionally frees the pool slot, NULLs `fp->filep`. Called from `littlefs_open`'s error path and from `littlefs_close` (in `module_00018000_00019fff.c`), matching every pinned call site. |
| `0x0000cb08` | `lfs_to_errno` | Non-negative passthrough; negative values translated through a bounded (83-byte) lookup table — the compiled shape of `littlefs_fs.c`'s `lfs_to_errno()` switch over sparse `LFS_ERR_*` values, default `-EIO`(-5). Nine call sites across both files confirmed updated, matching every pinned `lfs_to_errno()` call site (open/opendir/closedir/read/write/seek/truncate/sync/close/unlink/rename). |
| `0x0000cb44` | `littlefs_open` | Exact structural match to `littlefs_fs.c littlefs_open()`: pool-alloc file struct, zero it, allocate a cache block, strip the mount prefix, lock, call the littlefs open (`thunk_FUN_000125e4`, the real `lfs_file_opencfg`), unlock, release-on-error, translate errno. The zflags munging (`param_3&3 \| (param_3&0x10)<<4 \| (param_3&0x20)<<6`) matches the non-identity `FS_O_*`→`LFS_O_*` bit remap in `lfs_flags_from_zephyr()`. |
| `0x0000cbf0` | `littlefs_opendir` | Pool-alloc, `memset(dir,0,0x34)` (exactly `sizeof(struct lfs_dir)` computed from pinned LittleFS v2.11.3 `lfs.h`: 52 bytes), strip prefix, lock/`lfs_dir_open`/unlock, free-on-error, translate errno — exact match to `littlefs_opendir()`. |
| `0x0000cc58` | `littlefs_closedir` | Lock/`lfs_dir_close`/unlock/pool-free/translate-errno in exact source order — exact match to `littlefs_closedir()`. |

## Verification boundary

9 functions named this round. All 16 caller sites across `module_00004000_00005fff.c`,
`module_0000c000_0000dfff.c`, and `module_00018000_00019fff.c` patched and independently
re-verified — one intermediate patch attempt introduced an unintended variable-rename bug
(`uVar1`→`iVar1` in `littlefs_unlink`'s rename-prefix line, which would have made the subsequent
`lfs_to_errno` call reference a stale value) that was caught by re-reading the diff immediately
after applying and corrected in a follow-up patch before verification. Final `search_files` sweep
confirms zero stray `FUN_0000c390`/`c748`/`c9ac`/`cabc`/`cae0`/`cb08`/`cb44`/`cbf0`/`cc58` references
remain anywhere in `src/`. `python3 tools/progress.py` reports **295/916 (32.21%)**. Source and
manifest reconcile exactly across all 916 addresses. The unit test suite passes (1/1) and `git diff
--check` passes. No firmware was built or flashed; no device command, commit, or push occurred.

## Also checked, no renames

A parallel full-file audit of `module_00008000_00009fff.c` (35 functions, previously only 1 named)
confirmed this entire file is bespoke Finalmouse Centerpiece Pro keymap/behavior-binding product code
(consistent with prior findings in `docs/KEYMAP-PERSISTENCE.md`/`docs/GET-KEYMAP-SERIALIZER.md`) —
behavior-ID lookup tables, layer-order tables, per-position binding-slot accessors, a 6-key-rollover
HID report builder, and debounce state machines, none of which has a Zephyr/NXP-SDK/LittleFS
counterpart. Zero renames applied there, correctly.
