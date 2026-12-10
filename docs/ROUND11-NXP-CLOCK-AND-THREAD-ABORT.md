# Round 11 — NXP clock-config match + ARM thread-abort wrapper

**Date:** 2026-12-04
**Scope:** static/offline firmware analysis only; no device interaction.
**Firmware:** `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Exact mappings: NXP MCUX-SDK clock config (LPC55S69)

Pinned reference: `/Users/cashm/.hermes/cache/scratch/cpro-re-analysis/refs/mcux-sdk`,
`devices/LPC55S69/project_template/clock_config.c`. This is the vendor SDK's generic project
template, a comparison reference — it does not prove the firmware's exact build/version.

| Firmware address | Name | Evidence |
|---|---|---|
| `0x0000413c` | `BOARD_BootClockPLL150M` | Byte-for-byte call sequence and literal-pool constants match the pinned template's `BOARD_BootClockPLL150M()` exactly: `POWER_DisablePD(FRO192M)→CLOCK_SetupFROClocking(12MHz)→CLOCK_AttachClk(FRO12M)→POWER_DisablePD(XTAL32M/LDOXO32M)→CLOCK_SetupExtClocking(16MHz)→CLOCK_CTRL\|=CLKIN_ENA→XO32M_CTRL\|=ENABLE_SYSTEM_CLK_OUT→POWER_SetVoltageForFreq(150MHz)→CLOCK_SetFLASHAccessCyclesForFreq(150MHz)→CLOCK_AttachClk(EXT_CLK)→POWER_DisablePD(PLL0/PLL0_SSCG)→CLOCK_SetPLL0Freq(&pll0Setup)→CLOCK_SetClkDiv(AHB,1,false)→CLOCK_AttachClk(PLL0)`. All 8 `pll_setup_t` fields read directly from the firmware's literal pool match the template's macro-expanded values exactly: `pllctrl=0x207f50` (`CLKEN\|SELI(53)\|SELP(31)`, SELP(31) is unique to the 150MHz config vs. SELP(26) for 100MHz), `pllndec=8`, `pllpdec=1`, `pllsscg[1]=0x10025800` (`SEL_EXT\|MDIV_EXT(150)`), `pllRate=150000000`, `flags=2` (`WAITLOCK`). PDRUNCFG bit constants (`0x20,0x100,0x100000,0x200,0x800000`) match `fsl_power.h` exactly in the correct order. |
| `0x00004254` | `BOARD_BootClockFROHF96M` | `void→void` wrapper: `FUN_00004200(DAT_00004264); SystemCoreClockUpdate();`. `DAT_00004264` read from the firmware image is exactly `96,000,000`. The callee `FUN_00004200` reproduces `BOARD_BootClockFROHF96M()`'s body exactly when inlined with that literal, but is **not itself renamed**: it takes the frequency as a runtime parameter (`void FUN_00004200(undefined4 param_1)`), while the real NXP function is `void BOARD_BootClockFROHF96M(void)` — an ABI/argument-count disagreement that disqualifies the inner helper from an exact rename (it is a shared helper with this one caller). Only the outer `void(void)` wrapper, whose ABI and net effect match the real function exactly, is renamed. |

All literal-pool values above were independently re-read from the firmware binary with
`struct.unpack_from('<I', data, addr)` (not taken on the delegated audit's word), and the pinned
source's `pll_setup_t` fields were independently confirmed from
`devices/LPC55S69/project_template/clock_config.c:259-301`.

Callers: `response_builder.c:FUN_00015c4a`, `module_00006000_00007fff.c` (two call sites), and
`storage.c` already consistently pair these with `SystemCoreClockUpdate()`, matching the standard
NXP `main()`-level `BOARD_BootClockXXX(); SystemCoreClockUpdate();` idiom.

## Exact mapping: ARM-specific `k_thread_abort` wrapper

| Firmware address | Name | Evidence |
|---|---|---|
| `0x0000bee0` | `z_impl_k_thread_abort` | Matches `arch/arm/core/aarch32/cortex_m/thread_abort.c`'s `z_impl_k_thread_abort(k_tid_t thread)` **exactly as written in pinned v3.2.0** (not v2.7.0, which lacks one of the two statements present here — see below), followed by `z_thread_abort(thread)`/`end_thread()` inlined. |

Detailed correspondence:

- `if (_current == thread)` → `*(int*)(DAT_0000bf04+8) == param_1`.
- `if (arch_is_in_isr())` → `getCurrentExceptionNumber()&0x1ff != 0` (the exact body of the
  now-named `arch_is_in_isr`, see `docs/ROUND9-ZEPHYR-CPU-IDLE.md`).
- `SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk` (bit 28, `0x10000000`) → firmware ORs `0x10000000` into the
  word at `DAT_0000bf08+4`; SCB's `ICSR` register is at struct offset `0x04` in CMSIS
  `SCB_Type` (`CPUID=0x00, ICSR=0x04`) — offset agreement, not a guessed constant.
- **v3.2.0-only line** `SCB->SHCSR &= ~SCB_SHCSR_SVCALLPENDED_Msk` (bit 15, `0x8000`) → firmware
  ANDs `0xffff7fff` into the word at `iVar3+0x24`; `SHCSR` is at `SCB_Type` offset `0x24`
  (`CPUID=0x00,ICSR=0x04,VTOR=0x08,AIRCR=0x0C,SCR=0x10,CCR=0x14,SHP[12]=0x18,SHCSR=0x24`). Pinned
  v2.7.0's `thread_abort.c` does **not** contain this statement at all; v3.2.0 added it. The
  firmware has it, which is instruction-level evidence it postdates whatever Zephyr revision added
  this SHCSR clear — it does **not** prove the firmware is exactly v3.2.0, only that it is at least
  as new as the commit that introduced this line.
- The rest of the function (lock via `getBasePriority`/`setBasePriority(0x20)` — this firmware's
  consistent `irq_lock()`-equivalent idiom — a `_THREAD_DEAD`-state early-exit test, conditional
  `sys_dlist_remove()` gated on a "queued" bit, conditional `unpend_thread_no_timeout`,
  `z_abort_timeout(thread+0x18)`, a join-queue drain loop calling `unpend_thread_no_timeout` /
  `z_abort_timeout` / `ready_thread`, then `update_cache(1)`) matches `end_thread()`'s inlined body
  in `kernel/sched.c`, using this binary's own already-named `unpend_thread_no_timeout`,
  `z_abort_timeout`, `ready_thread`, and `update_cache` symbols as independent corroboration — this
  call cluster's identity does not depend solely on this new mapping.
- The final self-abort branch (taken only when `thread==_current && !arch_is_in_isr()`) calls
  `FUN_0000bf0c(uVar5)`, which stores the lock key into `thread+0x88`
  (`arch.basepri`), writes `-EAGAIN`-shaped data into `thread+0x8c`
  (`arch.swap_return_value`), ORs `SCB_ICSR_PENDSVSET_Msk`, clears `BASEPRI`, and returns —
  an exact match to Zephyr's `arch_swap(unsigned int key)`. This independently confirms the call
  site sits exactly where `z_swap(&sched_spinlock, key)` sits in `z_thread_abort`. `FUN_0000bf0c`
  itself is not renamed this round (out of scope; needs its own evidence write-up).

Three call sites (`module_00012000_00013fff.c:1311`, `module_00018000_00019fff.c:66`, and
`rpc_registry.c:621`) each pass a single thread-object pointer, matching `k_thread_abort(k_tid_t
thread)`'s one-pointer-argument ABI. The `rpc_registry.c` caller sits inside the function at
`0x9ef0` (the entry trampoline called from the already-matched `arch_switch_to_main_thread`-shaped
`0xc128`), i.e. a thread-entry-return path that aborts the thread after its entry function
returns — the exact use case `k_thread_abort()`'s self-abort path exists for.

## Not applied from this pass

See `docs/ROUND10-ZEPHYR-VFS-MATCH.md` and the delegated-audit `checked_no_match` notes for
`0x0000be8c` (reset-vector hand-written assembly, no nameable C symbol), the Cortex-M fault
dispatcher cluster (`0xbd38`/`0xbcc0`/`0xbc58`/`0xbbfc`, correct control-flow shape but per-bit
constants don't match either pinned tag), and multiple product-specific keyboard/keymap/HID
clusters in `module_00006000_00007fff.c`, `module_00008000_00009fff.c`, `module_00002000_00003fff.c`,
and `response_builder.c` where prior automated FreeRTOS-shaped signature hits are known false
positives (this firmware is confirmed Zephyr/ZMK-based) and no SDK/Zephyr struct-offset or
instruction-level match was found.

## Exact mapping: `arch_swap`

| Firmware address | Name | Evidence |
|---|---|---|
| `0x0000bf0c` | `arch_swap` | Raw Thumb (independently re-disassembled): loads a thread-pointer global (`0x20007d10+8`, the already-established `_current`-style pointer used identically elsewhere in this file) and writes the argument to `thread+0x88` (`arch.basepri`); dereferences a literal pool pointer at `0xbf3c` → `0x226b8`, whose contents are the 32-bit value `-11` (`-EAGAIN`), and writes it to `thread+0x8c` (`arch.swap_return_value`); ORs `0x10000000` (`SCB_ICSR_PENDSVSET_Msk`) into the word at `[0xe000ed00+4]` — `0xe000ed00` is exactly the CMSIS `SCB_BASE` address, `+4` is `ICSR`; clears `BASEPRI`, executes `ISB`, and returns `thread->arch.swap_return_value`. This is byte-for-byte `arch_swap(unsigned int key)` from `arch/arm/core/aarch32/cortex_m/swap_helper.S`/`kswap.h`: `_current->arch.basepri = key; _current->arch.swap_return_value = -EAGAIN; SCB->ICSR |= PENDSVSET; irq_unlock(0); return _current->arch.swap_return_value;`. Immediately followed in the same file by the already-named `z_arm_pendsv` (`0xbf44`), matching the expected PendSV-triggers-next-switch relationship. Seven call sites across `queue_scheduler.c`, `module_0000a000_0000bfff.c`, and `module_00014000_00015fff.c` are all gated by the same `isCurrentModePrivileged()`/`arch_is_in_isr()`-shaped checks used by every other named scheduler primitive in this firmware, including the self-abort path inside the newly named `z_impl_k_thread_abort` above. |

## Verification boundary (updated)

Four functions named this round (two NXP clock-config, `z_impl_k_thread_abort`, `arch_swap`).
`python3 tools/progress.py` reports 252/916 (27.51%). Source and manifest reconcile exactly across
all 916 addresses. The unit test suite passes (1/1) and `git diff --check` passes. No firmware was
built or flashed; no device command, commit, or push occurred.
