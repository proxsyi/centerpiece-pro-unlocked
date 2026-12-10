# Round 10 — Zephyr VFS dispatch-table wrappers

**Date:** 2026-12-04
**Scope:** static/offline firmware analysis only; no device interaction.
**Firmware:** `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Exact mappings

All ten functions below are thin wrappers that validate/resolve a mount point and tail-call (or
`blx`) a function pointer loaded from a fixed byte offset inside Zephyr's `struct
fs_file_system_t` vtable (`include/fs/fs_sys.h` in both pinned comparison tags, identical in
v2.7.0 and v3.2.0). The struct's field order and 4-byte-per-pointer layout on this 32-bit target
give unambiguous byte offsets:

```
open=0x00 read=0x04 write=0x08 lseek=0x0c tell=0x10 truncate=0x14 sync=0x18 close=0x1c
opendir=0x20 readdir=0x24 closedir=0x28 mount=0x2c unmount=0x30 unlink=0x34 rename=0x38
mkdir=0x3c stat=0x40 statvfs=0x44
```

| Firmware address | Name | Vtable offset | Evidence |
|---|---|---|---|
| `0x0001814c` | `fs_read` | `+0x04` | `ldr r3,[r0,#4]` (zfp->mp) → `-EBADF`(-9) if null → `ldr r3,[r3,#28]` (mp->fs) → `ldr r3,[r3,#4]` → `-ENOTSUP`(-134) if null, else `bx r3`. Matches `fs_read()` exactly, including its distinctive `-EBADF` (not `-EINVAL`) null-mount-point error, shared only by `fs_read`/`fs_write`/`fs_seek` in the upstream source. |
| `0x00018164` | `fs_write` | `+0x08` | Byte-identical shape to `fs_read`, vtable slot `+8`. |
| `0x0001817c` | `fs_seek` | `+0x0c` | Byte-identical shape, vtable slot `+0xc`. Caller `0x16822` uses `whence=2` (`FS_SEEK_END`) then `whence=0` (`FS_SEEK_SET`) — an idiomatic append-then-seek-absolute pattern that only makes sense for `fs_seek`. |
| `0x00018194` | `fs_closedir` | `+0x28` | `cbnz` on `zdp->mp`; null branch zeroes `zdp->dirp` and returns 0; non-null branch calls `fs->closedir` at `+0x28`, then on success does a single `strd r3,r3,[r4]` (storing two zero words) — the exact machine-code form of `zdp->dirp = NULL; zdp->mp = NULL;` in upstream `fs_closedir()`. |
| `0x000181bc` | `fs_mkdir` | `+0x3c` | Path validation (non-null, `strlen≥2`, leading `/`) → `vfs_path_mount_resolve` → read-only-flag test (`ldrb [mp+0x20]; lsls #30; bmi` tests bit 1 → `-EROFS`/-30) → `ldr r3,[r3,#60]` (`fs->mkdir`) → `-ENOTSUP` if null, else tail-call. Matches `fs_mkdir()`'s exact validation/CHECKIF/-EROFS sequence. |
| `0x0001820c` | `fs_unlink` | `+0x34` | Byte-identical structure to `fs_mkdir` but vtable slot `+0x34` (`ldr r3,[r3,#52]`). Matches `fs_unlink()`. |
| `0x0001825c` | `fs_rename` | `+0x38` | Validates **both** `param_1` and `param_2` as paths (unique among this cluster — matches the two-path signature `fs_rename(const char *from, const char *to)`), calls `vfs_path_mount_resolve`, then `0x1dd42` (same-mount-point check, itself still `FUN_` — not independently verified this round), then dereferences vtable `+0x38` (`ldr r3,[r3,#56]`) and tail-calls with 3 args `(mp, from, to)`. |
| `0x000182d4` | `fs_stat` | `+0x40` | Single-path validation, **no** read-only-flag check (consistent with a read-only op), `vfs_path_mount_resolve`, vtable `+0x40` (`ldr r3,[r0,#64]`... read via `mp->fs` at `[r3+28]` then `[r3+64]`). Caller `module_00006000_00007fff.c:1182` passes `(path, out_struct)`, matching `fs_stat(const char*, struct fs_dirent*)`. |
| `0x0001831a` | `fs_statvfs` | `+0x44` | Byte-identical shape to `fs_stat`, vtable slot `+0x44` — directly follows `stat` at `+0x40` in the declared struct order. Caller `module_00004000_00005fff.c:622` passes `(path, out_struct)`, matching `fs_statvfs(const char*, struct fs_statvfs*)`. |
| `0x00018360` | `fs_unmount` | `+0x30` | Null-mp check → `-EINVAL`; locks a mutex with the classic Zephyr `k_mutex_lock(m, K_FOREVER)` two-word-(-1,-1) calling convention; "not mounted" (unlinked) check → `-EINVAL`; vtable `+0x30` (`ldr r3,[r3,#48]`) → `-ENOTSUP` if null, else `blx`; on success performs an inline doubly-linked-list unlink (`sys_dlist_remove(&mp->node)` realized as load-pair/store-pair plus a zeroing `strd`) before unlocking and returning. Matches `fs_unmount()`'s exact control flow. |

Independent corroboration: `0x0000c7ac` (`vfs_path_mount_resolve`) was already named in prior rounds
and is the common path-resolution callee for `fs_mkdir`/`fs_unlink`/`fs_rename`/`fs_stat`/`fs_statvfs`
above — its continued consistent use here is evidence the surrounding wrapper cluster is the VFS
layer, not a coincidence.

## Verification performed

Each address's raw Thumb bytes were independently re-disassembled with
`arm-none-eabi-objdump -b binary -marm -Mforce-thumb` against the pinned firmware image and checked
by hand against the pinned `include/fs/fs_sys.h` struct layout (identical in both v2.7.0 and
v3.2.0 comparison tags) before applying any rename; this is not solely a delegated-subagent claim.

## Not applied from this pass

- `0x0001dd42` (same-mount-point helper called from `fs_rename`) — plausible role, not
  independently verified at the instruction level this round; left `FUN_`.
- `0x0001cc02` — resembles littlefs's orphan-fixup loop (`lfs_dir_orphaningcommit`,
  `lfs_fs_parent`, `lfs_dir_get`, `lfs_gstate_hasmovehere`, `lfs_fs_preporphans`,
  `lfs_pair_isnull` all appear in the expected combination), but the pinned local littlefs
  checkout is v2.11.3, whose `lfs_fs_deorphan` was rewritten into a two-pass half-orphan/full-orphan
  algorithm with a `bool powerloss` parameter that does not match this firmware's simpler
  single-pass shape; additionally the decompiled signature shows only one parameter while callers
  pass four. Left `FUN_` pending either an older pinned littlefs reference or resolved ABI evidence.
- A read-only audit of `0x00016000-0x00017fff` found a byte-exact SLIP (RFC 1055) encoder/decoder
  cluster (`0x16392`, `0x163c8`, `0x163d4`, `0x163e6`, `0x16406`, `0x16414`, `0x16480`, `0x16710`)
  but no pinned/vendor source for this proprietary MCU↔SOM "commander" link protocol exists locally
  to assign an exact symbol name against; left `FUN_`. Automated signature-similarity hits in the
  same range against FreeRTOS/littlefs/NXP-SDK corpora were previously flagged by the project's own
  tooling as ambiguous/false-positive (this firmware is Zephyr/ZMK-based, not FreeRTOS) and were not
  reconsidered.

## Verification boundary

Ten functions named this round. `python3 tools/progress.py` reports 248/916 (27.07%). The unit
test suite passes (1/1) and `git diff --check` passes. No firmware was built or flashed; no device
command, commit, or push occurred.
