# Round 28 — `z_thread_entry`

## Result

Renamed `0x00009ef0` (52 bytes, `src/rpc_registry.c`) from `FUN_00009ef0` to `z_thread_entry`. Updated its sole direct caller in `src/module_0000c000_0000dfff.c` and the `MANIFEST.csv` row. `0x00009f24` (the adjacent 8-byte function) is unrelated and was left unnamed.

## Evidence

- Raw Thumb disassembly of `0x00009ef0`–`0x00009f1e` (firmware image, `arm-none-eabi-objdump -b binary -marm -Mforce-thumb`) shows: save `entry`/`p1`/`p2`/`p3` into `r5`–`r8`; `bl z_impl_z_current_get` (`0x148e0`); `bl FUN_0001dfbc` (`0x1dfbc`, TLS-slot resolver); store the current-thread id into that slot; `blx r5` to call `entry(p1,p2,p3)`; reload the slot; `bl z_impl_k_thread_abort` (`0xbee0`); then nop padding. All three callees were already-named Zephyr primitives before this round.
- Both pinned Zephyr checkouts — v2.7.0 (`3f826560aaf81a444018293bd6acce3c339fe150`) and v3.2.0 (`4256cd41df6c60f1832fd2deb14edc30ac7debab`) — have byte-identical `lib/os/thread_entry.c` bodies under `CONFIG_THREAD_LOCAL_STORAGE`: `z_tls_current = z_current_get(); entry(p1, p2, p3); k_thread_abort(k_current_get());`. This matches the raw sequence exactly: TLS-slot store of the current thread, call to the entry pointer with 3 forwarded arguments, then thread-abort on the current thread.
- Ghidra's decompiled pseudocode appends `*extraout_r1 = DAT_00009f2c; return 1;` after the `z_impl_k_thread_abort` call. This is **not** part of the function: the raw bytes end cleanly at the `bl` to `z_impl_k_thread_abort` (`0x9f1a`) followed by a `nop` (`0x9f1e`); the appended pseudocode statements are Ghidra mis-decoding the *next* function's own bytes/literal pool (`0x00009f24`, a separate unrelated 8-byte setter) as a continuation, because `z_impl_k_thread_abort` is effectively noreturn for a self-abort and Ghidra's control-flow recovery spills past it. This matches the project's previously documented "noreturn/tail-call boundary confusion" artifact class.
- Sole caller: `FUN_0000c128` in `src/module_0000c000_0000dfff.c`, an ARM privileged-mode/stack-pointer/interrupt-enable thread-start trampoline, calls `z_thread_entry(param_3, 0, 0, 0)` — consistent with initial-thread-start usage where `param_3` is the thread's entry function and the remaining arguments are the (here all-zero) `p1`/`p2`/`p3`.

## Limits

Static/offline only: no device interaction, firmware build, flash, reset, commit, or push. The pinned Zephyr tags are comparison references, not proof of the firmware's exact upstream revision. `0x00009f24` was independently inspected during this evidence trail but was not renamed — its own raw body (`ldr r3,[pc,#4]; str r3,[r0,#0]; movs r0,#1; bx lr`) is a trivial, generic single-field setter with no distinguishing upstream match.
