# Round 139 — LittleFS callback status and mutex ABI

## Scope and result

Static/offline reconstruction only. Round 139 names two mutex tail-call wrappers, adds three evidence-backed LittleFS operation entries, and corrects related return and argument models. It does not claim the referenced callback table is registered or that any of its entries is invoked at runtime.

The progress generator reports **708/979 named entries (72.32%)**, 271 unnamed. At the provisional denominator, 735 names reach 75%, so 27 additional names are needed. The raw extent census remains provisional.

## Mutex ABI

At `0x18454`, the 14-byte wrapper (`[0x18454,0x18462)`) loads `0xffffffff` into `r2` and `r3`, adds `0xf0` to `r0`, then tail-branches to `z_impl_k_mutex_lock` at `0x13f28`. The target saves the incoming timeout words from `r2/r3` and returns status in `r0`; the wrapper therefore returns the target status. Eighteen direct wrapper call sites are represented in source.

The target uses a mutex pointer in `r0` and timeout in the aligned `r2:r3` pair, consistent with a 64-bit second argument under AAPCS32. The C model now uses `int z_impl_k_mutex_lock(int *param_1, long long timeout)`, explicitly extracts the low/high 32-bit words, tests the full timeout for zero, and passes the timeout words as the final two stack arguments to `z_pend_curr`. The raw pend call stores the words together at `[sp]`; they are not an inferred high half of a return value. Eight full-image direct `BL` sites to `0x13f28` were verified; each sets `r2` and `r3` to `-1`.

The raw `0xc5b0` lock helper returns the target status. The ten-byte entry at `0xc790`, now `tailcall_z_impl_k_mutex_lock_at_0x200075d0_with_r0_r1_timeout_return_status`, moves incoming `r0/r1` to target `r2/r3`, loads mutex address `0x200075d0` from the literal at `0xc79c`, and tail-branches to `0x13f28`; target `r0` is returned. A full-image scan found six direct `BL` sites (`0xc7cc`, `0xc86c`, `0xc93c`, `0xc9de`, `0xca7a`, `0x1836e`), each setting `r0/r1` to `-1`. Three sites are modeled as one-argument `-1LL` calls in source (`0xc7cc`, `0xc9de`, `0x1836e`); the other three lie in uncataloged gaps and have no claimed containing-function model. The `0xc790` extent is `[0xc790,0xc79a)`; the following NOP and literal are outside it.

## LittleFS entries and status flow

| Address | Extent | Local name | Raw behavior and status path |
|---|---:|---|---|
| `0x186ac` | 52 bytes | `littlefs_mkdir` | Takes mount/path in `r0/r1`; strips the path prefix, locks the filesystem mutex, calls `lfs_mkdir`, unlocks, and maps the returned status through `lfs_to_errno`. |
| `0x186e0` | 74 bytes | `littlefs_stat` | Takes mount/path/output in `r0/r1/r2`; calls `lfs_stat_`, unlocks, converts returned info on nonnegative status, then maps status through `lfs_to_errno`. |
| `0x1872a` | 86 bytes | `littlefs_statvfs` | Takes mount/path/output in `r0/r1/r2`; copies three geometry words from context offsets `+0xdc+[24,28,32]`, locks, calls the four-byte thunk at `0x1ce1c` to `lfs_fs_size_`, unlocks, computes free blocks as total minus used on success, and maps status. |

The neighboring `littlefs_rename` extent at `0x1866a` is 66 bytes, ending exactly at `0x186ac`; its source model now returns the mapped rename status. `littlefs_unlink` at `0x18636` is modeled with its observed mount/path arguments and mapped status. `littlefs_readdir` at `0x185b8` returns the mapped `lfs_dir_read` status instead of discarding it.

At `0x1cce8`, raw `lfs_stat_` calls `lfs_dir_find`. A negative result flows to the epilogue unchanged; otherwise it calls `lfs_dir_getinfo` at `0x10d68`, whose status remains in `r0` through return. The source signature now returns `int` and preserves either status. The source at `0x1ce1c` now models its exact four-byte tail branch to the one-argument `lfs_fs_size_` at `0x11a0c`, rather than duplicating the target body.

## Pointer-table evidence and limits

Little-endian Thumb-tagged words at image offsets `0x22328`, `0x2232c`, and `0x22330` resolve to `0x186ac`, `0x186e0`, and `0x1872a`. Neighboring words in the same contiguous region point to the adjacent LittleFS operations, supporting an operations-table interpretation. These are **references only**: no registration store or runtime indirect-dispatch path was established, and this report does not claim either.

## Validation

- Focused Round 139 tests: 11/11 passed.
- Full repository tests: 16/16 passed.
- Progress: 708/979 (72.32%); treemap: 21 modules.
- All 979 manifest rows reconcile to exactly one source header by address, name, and size; no duplicate addresses or ordering errors.
- Adjacent-extent sweep: 544 positive gaps, 29 overlaps, and 33,628 gap bytes; method and census remain provisional.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, or push.
