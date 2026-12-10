# Round 29 — `RESET_PeripheralReset`, `DMA_SetCallback`, `arch_system_halt`

## Result

Three renames in `src/module_0001a000_0001bfff.c` and `src/module_0001c000_0001dfff.c`, callers patched across `src/`, `MANIFEST.csv` updated:

| Address | Name | Size | Source |
|---|---|---:|---|
| `0x0001a77a` | `RESET_PeripheralReset` | 44 B | MCUX-SDK `drivers/fsl_reset.c` |
| `0x0001ab50` | `DMA_SetCallback` | 6 B | MCUX-SDK `drivers/lpc_dma/fsl_dma.c` |
| `0x0001d236` | `arch_system_halt` | 18 B | Zephyr `kernel/fatal.c` (weak default) |

A fourth candidate from the same delegated audit, `USART_GetDefaultConfig` for `0x0001ace8`, was independently checked and **rejected**: the pinned `refs/mcux-sdk` `fsl_usart.c` default `baudRate_Bps` is `9600`, but the firmware stores `0x1c200` (115200) at the matching struct offset — confirmed by direct `arm-none-eabi-objdump` of the firmware bytes at `0x1ace8`. This is a real content mismatch, not a decompiler artifact, so the candidate remains `FUN_0001ace8`.

## Evidence

- `RESET_PeripheralReset`: raw Thumb shows `push{r3,lr}; bl 0x1a740 (RESET_SetPeripheralReset, already named); pop{r3,lr}; b.w 0x1a75c`. `0x1a75c`–`0x1a778` is a real 28-byte code block with no own manifest row (Ghidra tail-call boundary artifact) whose instructions exactly reproduce `RESET_ClearPeripheralReset`'s PRESETCTRLCLR (offset `0x140`) clear-and-poll sequence. Net effect `SetPeripheralReset(p); ClearPeripheralReset(p);` matches the pinned `fsl_reset.c` wrapper's control flow and PRESETCTRLSET/CLR offsets (`0x120`/`0x140`) exactly. All 7 direct callers across `src/` (`module_00010000_00011fff.c`, `module_0000c000_0000dfff.c`, `module_0000a000_0000bfff.c`) pass a single peripheral-id value.
- `DMA_SetCallback`: raw Thumb is `strd r1,r2,[r0]; bx lr` — `*handle = callback; handle[1] = userData`, byte-for-byte the pinned `fsl_dma.c` `DMA_SetCallback(handle, callback, userData)` body (sets `dma_handle_t.callback`/`.userData` at offsets 0/4). One caller (`module_0000c000_0000dfff.c:1525`) passes an actual function-pointer symbol as the 2nd argument, confirming the callback-typed parameter; both callers use the 3-argument ABI.
- `arch_system_halt`: raw Thumb is `mov.w r2,#32; mrs r3,BASEPRI; msr BASEPRI_MAX,r2; isb sy; b.n <self>` — byte-exact for Zephyr's weak default `arch_system_halt(reason)` (`kernel/fatal.c`), which inlines `arch_irq_lock()` followed by `for(;;){}`, identical in both pinned tags (v2.7.0 `3f826560...`, v3.2.0 `4256cd41...`). The constant `0x20` is `Z_EXC_PRIO(_IRQ_PRIO_OFFSET)` for a 3-priority-bit Cortex-M, not a free parameter the comparison could coincidentally match. The function never returns; its sole caller `FUN_0001d248` is a thin forwarding stub left unnamed (per the delegated audit, likely an identical-code-folded noreturn-call stub shared by multiple fatal-error paths). Ghidra's decompiled tail of `FUN_0001d248` (treating the call's "return value" as a pointer and looping) is the project's previously documented noreturn/tail-call boundary artifact, not real control flow, and was disregarded.

## Limits

Static/offline only: no device interaction, firmware build, flash, reset, commit, or push occurred. Pinned Zephyr/MCUX-SDK tags are comparison references, not proof of the firmware's exact upstream revision. `FUN_0001d248` and `FUN_0001ace8` remain `FUN_` for the documented reasons above and were not forced to a name.
