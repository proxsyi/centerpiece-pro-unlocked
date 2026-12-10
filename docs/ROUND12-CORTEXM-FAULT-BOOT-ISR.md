# Round 12 — Cortex-M fault/boot/ISR-dispatch cluster

**Date:** 2026-12-04
**Scope:** static/offline firmware analysis only; no device interaction.
**Firmware:** `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

All four mappings below were independently re-disassembled and checked against pinned Zephyr
source line-by-line before applying (not accepted on a delegated-subagent claim alone).

## Exact mappings

| Firmware address | Name | Evidence |
|---|---|---|
| `0x0000be50` | `z_arm_fault_init` | Raw body is exactly `SCB->CCR \|= 0x10; bx lr` — `[0xe000ed00+0x14]` is CMSIS `SCB_Type.CCR`, and `0x10` is `SCB_CCR_DIV_0_TRP_Msk`. Matches `arch/arm/core/aarch32/cortex_m/fault.c`'s `z_arm_fault_init(void)` exactly in both pinned tags, with `CONFIG_BUILTIN_STACK_GUARD` and `CONFIG_TRAP_UNALIGNED_ACCESS` both off (single-statement body, lines 1062–1088 in v2.7.0, 1104–1133 in v3.2.0). Caller `module_00012000_00013fff.c:1455` sits inside the hand-written boot/reset-init sequence that also zeroes several other SCB registers immediately before it — consistent with early-boot fault setup. |
| `0x0000be60` | `z_arm_hard_fault` | Raw body: `mrs r0,MSP; mrs r1,PSP; push {r0,lr}; mov r2,lr; bl 0xbd38; pop {r0,pc}` — an exact, register-for-register match to the shared Cortex-M fault-entry trampoline in `arch/arm/core/aarch32/cortex_m/fault_s.S` (`CONFIG_EXTRA_EXCEPTION_INFO` off): `mrs r0,MSP / mrs r1,PSP / push {r0,lr} / mov r2,lr / bl z_arm_fault / pop {r0,pc}`. Upstream aliases six symbols at this one address (`z_arm_hard_fault`, `z_arm_mpu_fault`, `z_arm_bus_fault`, `z_arm_usage_fault`, `z_arm_debug_monitor`, `z_arm_exc_spurious`); `z_arm_hard_fault` is used as the canonical vector-table name. The callee `0x0000bd38` (unnamed) receives `(MSP, PSP, EXC_RETURN)` in `r0:r1:r2`, matching `z_arm_fault`'s call signature, but its body was not independently instruction-matched this round and is **not** renamed. |
| `0x0000c198` | `_isr_wrapper` | Raw body: `push {r0,lr}; mrs r0,IPSR; sub r0,r0,#16; lsl r0,r0,#3; ldr r1,=0x20001244; add r1,r1,r0; ldm r1!,{r0,r3}; blx r3; pop {r0,lr}; ldr r1,=0xbbe0+1; bx r1` — instruction-for-instruction identical to the `CONFIG_CPU_CORTEX_M`/`CONFIG_ARMV7_M_ARMV8_M_MAINLINE` branch of `arch/arm/core/aarch32/isr_wrapper.S`'s `_isr_wrapper` (both pinned tags, lines ~209–259 in v3.2.0): `mrs r0,IPSR / sub r0,r0,#16 / lsl r0,r0,#3 / ldr r1,=_sw_isr_table / add r1,r1,r0 / ldm r1!,{r0,r3} / blx r3`. The tail jump target `0x0000bbe0` (not independently instruction-matched this round, not renamed) was separately disassembled by the delegated audit and resembles `z_arm_int_exit`; this is corroborating context only. `0x20001244` is a RAM address consistent with a relocated/dynamic `_sw_isr_table`. |
| `0x0000c040` | `z_arm_prep_c` | Raw body, independently re-read: `SCB->VTOR = 0; DSB; ISB` (`[0xe000ed08]`, matching `relocate_vector_table()`'s `SCB->VTOR = 0` for this image's non-XIP/zero-based vector table) → `SCB->CPACR = (CPACR & 0xff0fffff) \| 0x500000` (`[0xe000ed88]` is CMSIS `SCB_Type.CPACR`; the OR pattern `0x500000` sets CP10/CP11 to the `01b` "privileged access only" encoding at bits 20–23, matching the **non**-`CONFIG_USERSPACE` branch of `z_arm_floating_point_init()`) → `FPU->FPCCR = 0xC0000000` (`[0xe000ef34]` is `FPU_Type.FPCCR`; `0xC0000000` is exactly `FPU_FPCCR_ASPEN_Msk\|FPU_FPCCR_LSPEN_Msk`) → `DSB; ISB` → calls `0x13a3c`, `0x149d8` (plausibly `z_bss_zero`/`z_data_copy`; **not** independently matched or renamed this round), the already-named `z_arm_interrupt_init()`, then `0x13ad0` (plausibly `z_cstart`; **not** renamed this round, but see `docs/ZEPHYR-RTOS-MATCH.md`/`ROUND11` for its role setting up and switching to the main thread via the `z_setup_new_thread`/`ready_thread`/`0xc128` chain). This exact sequence and exact register offsets match `arch/arm/core/aarch32/prep_c.c`'s `z_arm_prep_c(void)` (`relocate_vector_table(); z_arm_floating_point_init(); z_bss_zero(); z_data_copy(); z_arm_interrupt_init(); z_cstart(); CODE_UNREACHABLE;`) in both pinned tags. |

### Known decompiler artifact (not a correctness issue)

One additional apparent call site, `module_0000a000_0000bfff.c:2090` (`iVar6 =
z_arm_prep_c((cVar3!='\x01')<<1 \| cVar2!='\x01' \| 2)`), passes a synthesized integer argument that
`z_arm_prep_c(void)` does not take, and the code immediately following it duplicates the exact
`SCB->ICSR`/`SCB->SHCSR` pattern already seen inside `z_impl_k_thread_abort`. This is Ghidra
tail-call/no-return confusion (the same kind of artifact already documented for `0x0000c040`'s own
body, which ends by calling the no-return `z_cstart`-shaped `0x13ad0`): the raw bytes at this
address are the real `z_arm_prep_c` entry point, and this caller's "argument" is leftover
register content from the decompiler's control-flow reconstruction, not a real parameter. The
rename is still correct; the call site now reads `z_arm_prep_c(...)` with the pre-existing garbled
argument expression left untouched, consistent with how other decompiler artifacts are preserved
elsewhere in this codebase.

## Verification boundary

Four functions named this round (`z_arm_fault_init`, `z_arm_hard_fault`, `_isr_wrapper`,
`z_arm_prep_c`). `python3 tools/progress.py` reports 256/916 (27.95%). Source and manifest
reconcile exactly across all 916 addresses. The unit test suite passes (1/1) and `git diff
--check` passes. No firmware was built or flashed; no device command, commit, or push occurred.
