# Round 17 — ARM MPU region-programming cluster + littlefs fs_lock/fs_unlock

**Date:** 2026-12-04
**Scope:** static/offline firmware analysis only; no device interaction.
**Firmware:** `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

All six verified directly against pinned `arch/arm/core/aarch32/mpu/arm_mpu_v8_internal.h` (v2.7.0
`3f826560aaf81a444018293bd6acce3c339fe150`, identical in v3.2.0) and `subsys/fs/littlefs_fs.c`
(v3.2.0 `4256cd41df6c60f1832fd2deb14edc30ac7debab`) before applying.

## ARM Cortex-M33 MPU region cluster (`module_0000c000_0000dfff.c`)

| Address | Name | Evidence |
|---|---|---|
| `0x0000c1f8` | `region_init` | Writes `MPU_RNR`=index, then `MPU_RBAR=(base&~0x1f)\|(attr&0x1f)` and `MPU_RLAR=(limit&~0x1f)\|((attr>>5&7)<<1)\|1` at SCB_BASE(`0xE000ED00`)+`0x98`/`0x9c`/`0xa0` — exact ARMv8-M MPU RNR/RBAR/RLAR register triplet with `ARM_MPU_SetRegion()` inlined, bit-for-bit matching `region_init()`'s `MPU_RBAR_XN\|AP\|SH` mask (`0x1F`) and `MPU_RLAR_AttrIndx_Pos`(1, 3-bit field)/`MPU_RLAR_EN_Msk`(1). Cross-checked against the already-named sibling `arm_core_mpu_enable` using the same base pointer and `+0x94`=MPU_CTRL register. |
| `0x0000c22c` | `mpu_configure_regions_and_partition` | 328-byte region-partitioning loop: skips zero-size entries, validates start/end land in the same underlying region (else `-EINVAL`), compares against the caller's `reg_index`, reads back RBAR/RLAR for the underlying region, and branches on exact-start/exact-end/strictly-inside cases calling the already-matched `region_init` in the split case — exact structural match to the `CONFIG_MPU_GAP_FILLING` partitioning algorithm. |
| `0x0000c3a4` | `mpu_configure_static_mpu_regions` | 14-byte wrapper: reads the global `static_regions_num`, calls `mpu_configure_regions_and_partition(regions, num, static_regions_num)`, writes the result back to the same global — exact match to the pinned function's body (`mpu_reg_index = static_regions_num; ... static_regions_num = mpu_reg_index; return mpu_reg_index;`), with the two unused incoming registers matching the source's `ARG_UNUSED(background_area_base/end)`. |
| `0x0000c3b8` | `mpu_mark_areas_for_dynamic_regions` | 170-byte loop populating a `dynamic_region_info[]` array: validates start/end land in one region, stores the matched region index, re-reads RBAR/RLAR and packs the attribute byte plus base/limit — exact match to `mpu_region_get_conf()`'s inlined body (`mpu_region_get_access_attr` + base + `r_limit`) as used by this function. |

## littlefs mutex wrappers (`module_0000c000_0000dfff.c`)

| Address | Name | Evidence |
|---|---|---|
| `0x0000c5b0` | `fs_lock` | `z_impl_k_mutex_lock(fixed_mutex, timeout, -1, -1)` — the `0xffffffff`/`0xffffffff` pair is exactly `k_timeout_t K_FOREVER`; the mutex pointer is fully constant-folded (zero visible args at every call site) because this firmware links exactly one `struct fs_littlefs` instance. Matches `littlefs_fs.c`'s `static inline void fs_lock(struct fs_littlefs *fs) { k_mutex_lock(&fs->mutex, K_FOREVER); }`, specialized by the compiler. Cross-checked: `lfs_storage_mount_or_format` calls `z_impl_k_mutex_init` on the same base object at word-offset `0x3c` (byte `0xf0`), consistent with `fs->mutex` sitting at the tail of `struct fs_littlefs`. Both callers (`lfs_free`, `0x0000c5d0`) confirmed updated. |
| `0x0000c5c4` | `fs_unlock` | `z_impl_k_mutex_unlock(fixed_mutex)`, always paired 1:1 with `fs_lock` at every call site — matches `littlefs_fs.c`'s `static inline void fs_unlock(struct fs_littlefs *fs) { k_mutex_unlock(&fs->mutex); }`, same specialization. |

## Explicitly NOT renamed

- **`0x0000c0dc`/`0x0000c128`/`0x0000c170`** (privileged-mode/syscall-trap cluster): bodies are raw CMSIS
  MRS/MSR intrinsic sequences resembling `z_arm_userspace_enter`/`z_arm_do_syscall`, but those are
  hand-written assembly (`userspace.S`) in both pinned tags — no C source exists to diff
  instruction-by-instruction. `0x0000c0dc`'s guard also tests a byte at `thread+0xc`, inconsistent with
  the established `k_thread.thread_state` offset (`+0xd`). Left unnamed.
- **`0x0000c1c0`**: calls both newly-named MPU functions back-to-back but corresponds to no single
  Zephyr-named symbol (the two public wrappers each have separate `__ASSERT` bodies in source); likely
  fused/inlined board-init glue. Left unnamed.
- **`0x0000c470`**: boot-time memory-domain region programming calling `region_init` per entry, but the
  3-way type dispatch (`0x100000`/`0x200000`/`0x400000`) does not appear verbatim in the pinned
  arch-layer sources and may be SoC-layer code not in the pinned Zephyr checkout. Left unnamed.
- **`0x0000c790`/`0x0000c7a0`**: exact behavioral match to `subsys/fs/fs.c`'s repeated inline
  `k_mutex_lock(&mutex, K_FOREVER)`/`k_mutex_unlock(&mutex)` guarding the global mount list — but unlike
  `littlefs_fs.c`, `fs.c` has **no** corresponding named `fs_lock`/`fs_unlock` helper; the calls are
  written inline at 6 separate source sites. These are most plausibly compiler identical-code-folding of
  that repeated sequence, not a named Zephyr symbol. Left unnamed rather than invent one.
- **`0x0000d044`** (linked-list enqueue) and **`0x0000d10c`/`0x0000d140`/`0x0000d1c8`** (likely an NXP
  MCUX DMA per-channel callback/IRQ table, not the originally-hypothesized generic ARM interrupt
  controller table): no exact struct/symbol match found in the pinned trees. Left unnamed.

## Also checked, no renames

A full-file first-pass audit of `module_00002000_00003fff.c` (27 functions, 1 already named) found this
file is entirely the Hall-effect analog keyswitch ADC calibration subsystem backing USB command 11
(`dispatch_command11_cal`, already named) — bespoke per-key neighbor-compensation, averaging, and
pass/fail-aggregation logic built on already-named NXP LPADC and Zephyr kernel primitives, using
firmware-specific fixed-point scale constants and debug-string literals not present anywhere in the
pinned Zephyr/MCUX-SDK/LittleFS trees. Zero renames applied there, correctly — consistent with the
keymap cluster found in `module_00008000_00009fff.c` (Round 16).

## Verification boundary

6 functions named this round. All 9 caller sites across `module_0000c000_0000dfff.c` and
`module_00018000_00019fff.c` patched and confirmed via diff; zero stray `FUN_0000c1f8`/`c22c`/`c3a4`/
`c3b8`/`c5b0`/`c5c4` references remain anywhere in `src/`. `python3 tools/progress.py` reports
**301/916 (32.86%)**. Source and manifest reconcile exactly across all 916 addresses. The unit test
suite passes (1/1) and `git diff --check` passes. No firmware was built or flashed; no device command,
commit, or push occurred.
