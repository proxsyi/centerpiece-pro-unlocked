# Candidate NXP SCTimer/PWM driver: confirmed matches

**Scope:** static analysis of the public CDN candidate firmware `0.6.2-362dfdd`,
SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
Reference: NXP `mcux-sdk` (github.com/nxp-mcuxpresso/mcux-sdk),
`drivers/sctimer/fsl_sctimer.c`/`.h` (cloned read-only for comparison; not
vendored into this repository). No device access occurred.

## Why this matters

The SCTimer (state configurable timer) is NXP's general-purpose PWM/event
peripheral. A PWM-capable timer driver being present and reachable from
`module_0001a000_0001bfff.c` (the same bucket already confirmed to host
`USART_Enable9bitMode`) is useful corroborating context for anything in this
firmware that drives analog/PWM-style outputs (RGB lighting, haptics, or
similar) — not yet tied to a specific feature, but newly confirmed as
present.

## Matched functions

| Candidate address | Renamed to | Match basis |
|---|---|---|
| `0x1ac36` | `SCTIMER_GetDefaultConfig` | The candidate writes a 9-byte struct field-by-field: `[0]=1,[1]=0,[2]=0,[3]=0,[4]=0,[5]=0,[6]=0,[7]=0,[8]=0xf`. `sctimer_config_t` has exactly 9 members in this order (`enableCounterUnify, clockMode, clockSelect, enableBidirection_l, enableBidirection_h, prescale_l, prescale_h, outInitState, inputsync`), and upstream's `SCTIMER_GetDefaultConfig` sets them to exactly `true(1), kSCTIMER_System_ClockMode(0), kSCTIMER_Clock_On_Rise_Input_0(0), false, false, 0, 0, 0, 0xFU` — an exact field-for-field, value-for-value match, not a coincidental all-zero memset (the non-zero `1` and `0xf` land on the exact same two fields upstream sets non-zero). |
| `0x1ac50` | `SCTIMER_UpdatePwmDutycycle` | Exact match of upstream's distinctive duty-cycle algorithm: for `dutyCyclePercent < 100`, `pulsePeriod = (period * dutyCyclePercent) / 100` via a 64-bit multiply then unsigned divide (candidate: `lVar1 = param_3 * uVar3` then a 64-bit-by-100 divide helper); for `>= 100`, `pulsePeriod = period + 2` (candidate's exact else-branch: `iVar2 = uVar3 + 2`) rather than any other boundary value — this specific "+2, not +1" edge-case constant is distinctive and matches exactly. The `isHighTrue` output-polarity test (`OUT[output].CLR & (1<<(event+1))`), the `OUTPUT` register set/clear-by-output-bit, and the final `MATCH[n]`/`MATCHREL[n]` dual-write (at the same relative offsets, `+0x100`/`+0x200` from a shared base) all match upstream's body structurally, in the same order, wrapped in the same stop-timer/start-timer (halt-bit) pair. |

Firmware-functions-named count moves from 66/900 to 68/900 (7.56%) as a
direct result.

## What this does and does not establish

- **Establishes:** the SCTimer/PWM driver is present and NXP-SDK-shaped, in
  the same module bucket as the confirmed `USART_Enable9bitMode`.
- **Does not establish:** which physical output(s) this PWM channel drives,
  or the exact MCUXpresso SDK version. Neighboring candidates
  (`FUN_0001acc6`, `FUN_0001ace8`, `FUN_0001ad04`, `FUN_0001adba`) were
  examined as possible `SCTIMER_Init`/`SCTIMER_Deinit`/`StopTimer`/
  `StartTimer` matches but were not confirmed to the same exact-match
  standard (the `SCT_Type` register-struct offsets referenced are
  plausible but not independently verified against the full struct
  layout) and remain `FUN_xxxxxxxx`.

## Reproduction

```sh
git clone --depth 1 --filter=blob:none --sparse https://github.com/nxp-mcuxpresso/mcux-sdk.git
cd mcux-sdk && git sparse-checkout set drivers/sctimer
grep -n "SCTIMER_GetDefaultConfig\|SCTIMER_UpdatePwmDutycycle" drivers/sctimer/fsl_sctimer.c
```
Compare against `src/module_0001a000_0001bfff.c` at `0x1ac36`/`0x1ac50`.
