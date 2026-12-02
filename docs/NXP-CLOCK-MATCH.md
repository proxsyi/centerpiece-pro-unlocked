# Candidate NXP LPC55S69 SYSCON/ANACTRL clock driver: confirmed matches

**Scope:** static analysis of the public CDN candidate firmware `0.6.2-362dfdd`,
SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
Reference: NXP `mcux-sdk` (github.com/nxp-mcuxpresso/mcux-sdk), device
`LPC55S69`, `devices/LPC55S69/drivers/fsl_clock.c`/`.h` and
`system_LPC55S69_cm33_core0.h` (cloned read-only for comparison; not vendored
into this repository). No device access occurred. This extends the earlier
`CLOCK_GetFro1MFreq`/`CLOCK_GetFroHfFreq`/`CLOCK_EnableUsbhs0DeviceClock`/
`CLOCK_SetClkDiv`/CMSIS/`__aeabi_*` matches already present in `src/`.

## Match method

Each candidate function in `src/module_0000e000_0000ffff.c` was compared
against `fsl_clock.c` using three independent checks, applied together:

1. **Exact register offset + bitmask.** E.g. the candidate tests
   `*(uint*)(base+0x20) & 0x1000000`; `LPC55S69_cm33_core0.h` defines
   `ANACTRL_Type.XO32M_CTRL` at struct offset `0x20` and
   `ANACTRL_XO32M_CTRL_ENABLE_SYSTEM_CLK_OUT_MASK = 0x1000000` — an exact,
   non-generic match (not a common/round constant).
2. **Exact literal constant.** E.g. the candidate's `CLOCK_GetOsc32KFreq`
   candidate returns literal `0x8000`; `system_LPC55S69_cm33_core0.h` defines
   `CLK_RTC_32K_CLK = 32768` (`0x8000`) exactly.
3. **Case-table shape.** Clock-select switch statements in `fsl_clock.c`
   have distinct, non-generic case sets (which selector values are present,
   which are missing, and in what order they call which other `CLOCK_Get*`
   function). Several candidate switches reproduce an upstream getter's
   exact case list, including upstream's *missing* case numbers (e.g.
   `CLOCK_GetCTimerClkFreq` has no `case 2`; the matched candidate function
   has no `case 2` either, in the same position relative to cases `0,1,3,4,5,6`).

## Matched functions

| Candidate address | Renamed to | Match basis |
|---|---|---|
| `0xf61c` | `CLOCK_GetExtClkFreq` | Exact `XO32M_CTRL` offset (`0x20`) + exact mask (`0x1000000`); returns stored global (matches `s_Ext_Clk_Freq`) |
| `0xf680` | `CLOCK_GetOsc32KFreq` | Exact literal `0x8000` = `CLK_RTC_32K_CLK` (32768); two-bitfield-test shape matches `PDRUNCFG0`/`RTCOSC32K` branches |
| `0xf6b4` | `CLOCK_GetCoreSysClkFreq` | Nested switch on two selector globals exactly reproduces `MAINCLKSELA`/`MAINCLKSELB` branching, calling the already-matched `CLOCK_GetFro1MFreq`/`CLOCK_GetFroHfFreq`/`CLOCK_GetExtClkFreq` in the same case positions |
| `0xf76c` | `CLOCK_GetFlexCommInputClock` | Indexed register read at `SYSCON+0x2b0+id*4` (`FCCLKSELX[id]`); case list `0..7` calls `CoreSysClk`/`Pll0Out÷div`/`Fro12M`/`FroHf÷div`/`Fro1M`/`I2SMClk`/`Osc32K`/`0`, matching upstream exactly in order |
| `0xf7dc` | `CLOCK_GetHsLspiClkFreq` | Same case shape as above but on a single fixed register (not indexed) and missing case `5` — matches `HSLSPICLKSEL`'s case list exactly (upstream also has no case 5) |
| `0xf840` | `CLOCK_GetCTimerClkFreq` | Case list `0,1,3,4,5,6,7` (no case 2) on an indexed register at offset `0x26c` — matches `CTIMERCLKSELX[id]` exactly, including the missing case 2 |
| `0xf884` | `CLOCK_GetFreq` | Outer switch directly on the first parameter (not a register read) with `case 0,1,2 == kCLOCK_CoreSysClk,kCLOCK_BusClk,kCLOCK_ClockOut` per the `clock_name_t` enum order in `fsl_clock.h`; case 2's body inlines the exact `CLOCK_GetClockOutClkFreq` case-table (`CLKOUTSEL` selector, `0..6` in enum order, `÷CLKOUTDIV`) |

Firmware-functions-named count moves from 59/900 to 66/900 (7.33%) as a
direct result.

## What this does and does not establish

- **Establishes:** the candidate's clock subsystem is (or derives from) NXP's
  own `fsl_clock.c` for the LPC55S69, not merely a register-compatible
  reimplementation — three independent, non-generic signals (offsets,
  masks/constants, case-table shape) agree across seven functions.
- **Does not establish:** the exact MCUXpresso SDK version, that every
  `fsl_clock.c` function is present unmodified, or the exact physical part
  (LPC55S69 vs. a close sibling in the LPC55xx family sharing the same
  SYSCON/ANACTRL layout).
- Two larger neighboring functions (`0xf8fc`, `0xf92c`, `0xfa08`) were
  examined and are plausibly PLL/FRO setup routines, but no upstream
  function reproduced their exact structure closely enough to name them
  with the same confidence; they remain `FUN_xxxxxxxx`.

## Reproduction

```sh
git clone --depth 1 --filter=blob:none --sparse https://github.com/nxp-mcuxpresso/mcux-sdk.git
cd mcux-sdk && git sparse-checkout set devices/LPC55S69
grep -n "XO32M_CTRL\b" devices/LPC55S69/LPC55S69_cm33_core0.h
grep -n "ANACTRL_XO32M_CTRL_ENABLE_SYSTEM_CLK_OUT_MASK" devices/LPC55S69/LPC55S69_cm33_core0.h
grep -n "CLK_RTC_32K_CLK" devices/LPC55S69/system_LPC55S69_cm33_core0.h
grep -n "^uint32_t CLOCK_Get\|^uint32_t CLOCK_Set\|typedef enum _clock_name" devices/LPC55S69/drivers/fsl_clock.c devices/LPC55S69/drivers/fsl_clock.h
```
Compare against `src/module_0000e000_0000ffff.c` at the addresses above.
