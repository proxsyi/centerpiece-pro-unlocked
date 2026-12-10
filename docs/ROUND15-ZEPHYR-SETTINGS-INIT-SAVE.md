# Round 15 — Zephyr settings subsystem init/save cluster

**Date:** 2026-12-04
**Scope:** static/offline firmware analysis only; no device interaction.
**Firmware:** `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Exact mappings (`module_0000a000_0000bfff.c`)

| Address | Name | Evidence |
|---|---|---|
| `0x0000b528` | `settings_save_subtree` | Guards on `settings_save_dst==NULL → -ENOENT(-2)`, matching `settings_store.c`'s `if (!cs) return -ENOENT;`. Calls the destination's `csi_save_start`(+4)/`csi_save_end`(+0xc) struct-itf fields around two export loops (static `settings_handler_static` array, stride 20 bytes = 5 words, calling the 5th field `h_export`; then a dynamic `sys_slist` walk calling the field immediately before the node pointer, matching `h_export` adjacent to `node` in `struct settings_handler`). Accumulates only the first nonzero return code (`if (!rc) rc = rc2;`). The real function's subtree-name filter (`settings_name_steq(ch->name, subtree)`) is absent — consistent with the compiler folding away the always-false branch for the `subtree==NULL` instantiation (i.e. this is `settings_save_subtree(NULL)`, effectively `settings_save()`'s body). Sole caller in `module_00004000_00005fff.c` confirmed updated. |
| `0x0000b5b8` | `settings_init` | Zeroes two separate 2-word (head,tail) list pairs — exact structural match to `settings_init()` with `settings_store_init()` inlined (`sys_slist_init(&settings_handlers); sys_slist_init(&settings_load_srcs);`, each just zeroing head+tail). Sole caller is the newly-named `settings_subsys_init`, called exactly where Zephyr's `settings_subsys_init()` calls `settings_init()`. |
| `0x0000b6d0` | `settings_subsys_init` | Exact control-flow match to `subsys/settings/src/settings_init.c settings_subsys_init()`: locks the global settings mutex, checks `!settings_subsys_initialized`, calls `settings_init()` then `settings_backend_init()` (already-named `0x00007404`), sets the initialized flag only on success, always unlocks, returns the error code. The mutex literal pool `DAT_0000b708` was independently confirmed via objdump to resolve to the same RAM address (`0x20001538`) as every other settings-subsystem mutex reference in this binary (`storage_kv_write_dispatch`'s `DAT_0000b470`, `settings_load`'s `DAT_0000b4e4`, and `FUN_0000b420`'s `DAT_0000b428`) — confirming this is Zephyr's single static `K_MUTEX_DEFINE(settings_lock)`. Both callers in `module_00004000_00005fff.c` confirmed updated. |

## Explicitly NOT renamed: `0x0000b420`

Investigated as a candidate `settings_lock_release`. Independently confirmed via objdump that its own mutex literal pool, `storage_kv_write_dispatch`'s, `settings_load`'s, and `settings_subsys_init`'s all resolve to the identical address `0x20001538` — the one global settings-subsystem mutex. However, this exact same unlock operation is *also* emitted inline directly in `settings_subsys_init` (`z_impl_k_mutex_unlock(DAT_0000b708)`) rather than by calling `0x0000b420` — i.e. the same semantic operation appears once as a standalone 6-byte helper and once inlined. This is the signature of compiler/linker identical-code-folding of a trivial one-call wrapper body, not a hand-written, separately-named Zephyr API (Zephyr's own `settings.c` has no exported `settings_lock_release` symbol; it calls `k_mutex_unlock(&settings_lock)` directly inline everywhere). Left as `FUN_0000b420` rather than overstating the evidence.

## Also checked, no renames

A parallel audit of the k_work/k_sem/UART-async-driver cluster in the remainder of `module_0000a000_0000bfff.c` (`0x0000a05c`, `0x0000a284`, `0x0000ad78`, `0x0000aed8`, `0x0000aff8`, `0x0000b040`, `0x0000b1c8`, `0x0000b2f4`, `0x0000b364`) found a coherent bespoke pooled-work-item/UART-TX-buffer subsystem built on already-named Zephyr primitives (`z_impl_k_sem_take/give`, `k_work_submit_to_queue`), but no 1:1 match to any single file in the pinned Zephyr `drivers/serial/` or NXP MCUX-SDK trees (checked `uart_mcux_flexcomm.c`, `uart_async_to_irq.c`) — left unnamed as firmware-specific orchestration rather than ported code.

A second audit of the remainder of `module_00018000_00019fff.c` (48 functions between the VFS and littlefs-backend clusters, addresses `0x1866c`-`0x19910`) found this region is entirely NXP MCUX-SDK peripheral driver glue (LPADC sequencing, DMA scatter-gather, SCTIMER PWM duty-cycle updates, clock-frequency helpers, USART status-register polling) wrapping already-named Zephyr sync primitives — no littlefs-core (`lfs_dir_*`, `lfs_mkdir`, `lfs_fs_traverse`, etc.) or additional kernel-sync primitives found. No renames applied.

## Verification boundary

Three functions named this round. All caller sites patched and confirmed via diff; zero stray `FUN_0000b528`/`FUN_0000b5b8`/`FUN_0000b6d0` references remain in `src/`. `python3 tools/progress.py` reports **286/916 (31.22%)**. Source and manifest reconcile exactly across all 916 addresses. The unit test suite passes (1/1) and `git diff --check` passes. No firmware was built or flashed; no device command, commit, or push occurred.
