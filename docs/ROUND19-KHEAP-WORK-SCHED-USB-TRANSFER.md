# Round 19 — Zephyr k_heap/k_mem_slab, work.c statics, scheduler, USB transfer, settings_line

**Progress after this round: 353 / 916 named (38.54%).** Prior checkpoint: 335/916 (36.57%).

## Method

Same as Round 18: independent verification against pinned reference checkouts
before any rename, via `git -C <repo> show <tag>:<path>`.

## Applied: 7 Zephyr kernel heap/work functions (module_0001c000_0001dfff.c)

Confirmed against `kernel/kheap.c` (v3.2.0), `kernel/mem_slab.c` (v2.7.0), and
`kernel/work.c` (v3.2.0):

| Addr | Name |
|---|---|
| 0x0001d256 | `sys_heap_init` |
| 0x0001d268 | `k_heap_aligned_alloc` |
| 0x0001d2ee | `k_heap_alloc` (tail-call to `k_heap_aligned_alloc` with align=4=`sizeof(void*)`) |
| 0x0001d302 | `k_heap_free` |
| 0x0001d368 | `k_mem_slab_free` |
| 0x0001d438 | `unschedule_locked` (static, `kernel/work.c`) |
| 0x0001d59c | `cancel_delayable_async_locked` (static, `kernel/work.c`; body is exactly `unschedule_locked(dwork); return cancel_async_locked(&dwork->work);`) |

## Applied: 2 Zephyr scheduler primitives (module_00014000_00015fff.c)

- `0x0001479c` → `z_sched_init` — body is exactly `sys_dlist_init(&_kernel.ready_q.runq)`
  inlined (self-referential dlist node store), matching `kernel/sched.c` under
  `CONFIG_SCHED_DUMB` + no `CONFIG_TIMESLICING`.
- `0x000148e0` → `z_impl_z_current_get` — single load `return _current_cpu->current`
  (struct `_cpu`: `nested`@0, `irq_stack`@4, `current`@8, confirmed identical in
  `include/kernel_structs.h` v2.7.0/v3.2.0).

## Applied: 9 Zephyr USB transfer-layer + settings_line functions (module_0000a000_0000bfff.c)

Confirmed against `subsys/usb/usb_transfer.c`, `subsys/usb/usb_device.c`, and
`subsys/settings/src/settings_line.c` (v2.7.0):

| Addr | Name |
|---|---|
| 0x0000a824 | `usb_data_to_host` |
| 0x0000a9cc | `usb_enable` |
| 0x0000ad78 | `usb_transfer_work` |
| 0x0000aed8 | `usb_transfer` |
| 0x0000aff8 | `usb_cancel_transfers` (ECANCELED=140 literal confirmed against pinned `errno.h`) |
| 0x0000b040 | `usb_transfer_init` |
| 0x0000b900 | `settings_line_val_get_len` |
| 0x0000b914 | `settings_line_entry_copy` |
| 0x0000b990 | `settings_line_load_cb` |

## Declined: `lfs_bd_erase` (0x0001c2a0, moderate confidence)

Single-instruction tail call through `cfg+0xc`, single call site, missing
second parameter (Ghidra tail-call artifact). Too thin an evidence base on its
own (field-order inference from sibling callers, not a direct body match) —
left unnamed per the no-speculation threshold used throughout this project.

## Verification

```
python3 tools/progress.py   # 353 / 916 (38.54%)
python3 -m unittest discover -s tests -v   # 1 passed
git diff --check   # clean
```

MANIFEST.csv/source reconciliation: 916/916 entries match exactly, 0 missing,
0 extra, 0 name mismatches.

No device interaction, firmware build, flash, or network access performed.
