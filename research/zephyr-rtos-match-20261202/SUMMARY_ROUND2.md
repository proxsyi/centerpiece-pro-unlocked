# Round 2 summary

Result: **the firmware's RTOS kernel is Zephyr.** FreeRTOS and ThreadX do not fit. Details and per-instruction evidence: `FINDINGS_ROUND2.md`.
Round 1's "FreeRTOS-shaped" queue note, and its two ruled-out PendSV candidates, were compared against the wrong kernels.

## Goal A

1. **Zephyr compiles standalone for Cortex-M33 Thumb.** Round 1 reported it could not. Approach (a) worked, no SDK or network needed:
   - hand-written `zgen/autoconf.h` (Kconfig stand-in: Cortex-M33, single core, no MMU/userspace, `SCHED_SIMPLE`, `WAITQ_SIMPLE`, `NUM_IRQS=60`), empty devicetree stub, stub kobject enum, a CMSIS-Core shim built on v1's `core_cm33.h`;
   - `zephyr/syscalls/*.h` generated with Zephyr's own `parse_syscalls.py` / `gen_syscalls.py` (both ran under `python3 -I`);
   - `zephyr/offsets.h` extracted from Zephyr's own `arch/arm/core/offsets/offsets.c` with `nm` (`gen_offset_header.py` needs `pyelftools`, which is not installed; I did not install anything);
   - Zephyr's own minimal libc headers (`lib/libc/minimal/include`).
   Units built: 23 kernel `.c` (sched, queue, work, mutex, sem, condvar, events, msg_q, mailbox, pipe, mem_slab, timeout, timer, thread, stack, poll, idle, kheap, mempool, fatal, device, busy_wait, ...) and 13 Cortex-M arch files, including `swap_helper.S` (classic PendSV), `svc.S`,
   `fault_s.S`, and `arm-m-switch.c` (the newer C context switch, built with `CONFIG_USE_SWITCH`). 148 object-compiles, 128 ok.
   **Did not compile** (all four opt levels): `kernel/system_work_q.c`, `arch/.../thread_abort.c`, `fault.c`, `scb.c`, `prep_c.c` (each needs a Kconfig symbol or CMSIS register macro my stubs lack). `kernel/priority_queues.c` fails against my scheduler config and was not pursued. Functions in those files cannot be matched.
2. **CMSIS-RTX was not attempted.** The brief made it conditional on Zephyr failing. For the record, `refs/cmsis-rtx` lacks `cmsis_os2.h`, `os_tick.h`, `tz_context.h`, `RTE_Components.h` and the CMSIS-Core headers, so it would need a larger set of invented headers than Zephyr did.
3. **Scored** all 912 firmware functions (`0x0a00-0x16000` included) against round 1's 490 symbols plus 542 new ones (Zephyr 260, ThreadX 247, mcux 35), using round 1's scorer and `HIGH` rule **unchanged**.
   ThreadX compiled completely: 201 units (all `common/src/tx*.c` plus the Cortex-M33 GNU port `.c`/`.S`), 804/804 object-compiles. Result: 20 new `HIGH` (all Zephyr), 0 changes to round 1's 78 `HIGH`, `CAND` 154 -> 196.
   The 0x0a00-0x16000 "cluster" is not a regional anomaly (FreeRTOS best-match rate 14% inside vs 20% outside the range); see FINDINGS_ROUND2.md.
4. **`0xbf44` re-examined: it is `z_arm_pendsv`** (Dice 0.60, next best symbol 0.38, FreeRTOS `PendSV_Handler` 0.31, ThreadX port symbols below the 0.45 pre-filter), confirmed instruction-by-instruction by hand. Also confirmed by hand: `0x13dc4` = `z_impl_k_msgq_put`, `0xbfdc` = `z_arm_svc`, `0xbe74` = `z_arm_interrupt_init`, `0x1d5fa` = `add_to_waitq_locked`.
   The firmware's `z_do_kernel_oops` call has one fewer argument than the reference tree's, so the firmware's Zephyr is older than `refs/zephyr` (`4.5.99`); exact version not determined.

## Goal B: nothing new from drivers

- The `refs/mcux-sdk` checkout contains only `common, flashiap, flexcomm, lpadc, lpc_gpio, lpc_iocon, sctimer, syscon` under `drivers/`. **There is no `crc`, `rng`, `dma`, `mrt`, `utick`, `wwdt`, `casper`, or `powerquad` source**, so those cannot be scored. Fetching them was out of bounds; they would need to be added to `refs/`.
- `lpc_gpio`, `flashiap` (IAP), `i2c`, `spi`, `usart`, `flexcomm`, `lpadc`, `sctimer`, clock/power/reset were already compiled and scored in round 1.
- Added now: `fsl_i2s.c`, `fsl_{usart,spi,i2c}_freertos.c`, `fsl_notifier.c` (compile; **zero new `HIGH`**). Could not compile: `fsl_syscon.c` (needs `fsl_syscon_connections.h`), all `*_dma.c` (need `fsl_dma.h`), `fsl_shell.c` (needs `fsl_str.h`); none of those headers is in `refs/`.
- `lpc_iocon` is header-only.

## Calibration

Same rule, bigger reference set: 13/18 known matches `HIGH` and correct, 0 wrong-symbol, 0 `HIGH` on 18 known-different functions (identical to round 1); cross-optimisation self-test 4 wrong in 495 `HIGH` (round 1: 3 in 257). Thresholds not re-tuned.

## Caveats

Zephyr built against guessed Kconfig and stub headers, so struct offsets differ from the firmware's and Dice is understated on struct-heavy code; 15 of the 20 new `HIGH` are tool-only, not hand-verified; `CAND` names are leads, not matches (several top-1 names are wrong where I could check).
Sandbox rules respected: no git, no device access, no network; `python3 -I` used for everything that reads reference trees. One early `find /` for a header was broader than the sandbox; it was stopped immediately and its output unused.

## Files

`FINDINGS_ROUND2.md` (matches, evidence, verification), `CANDIDATES_ROUND2.md` (every function in `0x0a00-0x16000` with best FreeRTOS/Zephyr/ThreadX symbol), `tools_v2/` (`refbuild2.py`, `run2.py`, `report2.py`, `run_all2.sh`, `zgen/` stubs), `work2/` (caches, build log).
