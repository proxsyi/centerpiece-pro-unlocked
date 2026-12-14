# Round 296 — candidate pin-mux cross-reference identifies four physical
# MCU package pins used by the key-scan/ADC SCTimer setup

**Date:** 2026-12-14 (local)

**Scope:** Candidate-static register-level trace of one already-cataloged
function, cross-referenced against NXP's public (freely downloadable, not
proprietary/leaked) `LPC55S2x/LPC552x` product data sheet pin description
table. No device interaction, physical probing, schematic access, or any
non-public documentation was used.

## Background

Round 163 split the inflated `kscan_adc_init` entry and established that its
only path tail-calls `configure_sctimer_channels_for_kscan_adc` at `0x6154`,
whose body makes verified calls to `CLOCK_GetFreq`, `SCTIMER_GetDefaultConfig`,
`SCTIMER_Init`, and `SCTIMER_CreateAndScheduleEvent` (×2) — all
already-cataloged, independently verified manifest entries. `kscan_adc_init`
itself has four real, decoded direct callers (`dispatch_command11_cal`,
`dispatch_command9`, `FUN_00006d88`×2). This round traces one function that
`configure_sctimer_channels_for_kscan_adc` calls early in its body —
`configure_pin_muxes_for_analog_function` at `0x6098` — down to the exact
physical package pins it touches.

## Finding

Raw disassembly of `[0x6098,0x60da)` (verified directly against the image,
not only against the existing decompiler output):

```text
6098: mov.w   r3, #0x40000000
609c: mov.w   r2, #0x2000
60a0: str.w   r2, [r3, #0x220]        ; SYSCON+0x220 (AHBCLKCTRLSET0) = 0x2000 (bit 13)
60a4: add.w   r3, r3, #0x1000         ; r3 = 0x40001000 (IOCON base)
60a8: ldr     r2, [r3, #0x4c]
60aa: ldr     r1, [pc, #48] @ (0x60dc) ; r1 = 0xfffffef0
60ac: ands    r2, r1                   ; clear bits [3:0] and bit 8
60ae: orr.w   r2, r2, #0x104           ; set FUNC=4, DIGIMODE=1
60b2: str     r2, [r3, #0x4c]
60b4: ldr.w   r2, [r3, #0xfc]
60b8: ands    r2, r1
60ba: orr.w   r2, r2, #0x104
60be: str.w   r2, [r3, #0xfc]
60c2: ldr.w   r2, [r3, #0x90]
60c6: ands    r2, r1
60c8: orr.w   r2, r2, #0x104
60cc: str.w   r2, [r3, #0x90]
60d0: ldr     r2, [r3, #0x68]
60d2: ands    r2, r1
60d4: orr.w   r2, r2, #0x104
60d8: str     r2, [r3, #0x68]
60da: bx      lr
```

The literal pool word at `0x60dc` is `0xfffffef0` (confirmed by reading the
raw image bytes, little-endian), i.e. `~0x10f`: this clears exactly the
4-bit `FUNC` field (bits `[3:0]`) and the `DIGIMODE` bit (bit 8) before
OR-ing in `0x104` (`FUNC=4`, `DIGIMODE=1`), leaving every other field
(`MODE`, `SLEW`, `INVERT`, pull configuration, etc.) at whatever it already
was. This matches the standard "set function and digital mode, preserve the
rest" pin-mux idiom, and is consistent with the vendored CMSIS header
`PERI_IOCON.h`'s own field layout (`IOCON_PIO_FUNC_MASK=0xF`,
`IOCON_PIO_DIGIMODE_MASK=0x100`) already present in this repository at
`keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk/cmsis/periph/PERI_IOCON.h`.

The IOCON peripheral (per the same CMSIS header) is laid out as
`PIO[port][pin]` with `array step: index*0x80, index2*0x4` from base
`0x40001000` — i.e. register address = `0x40001000 + port*0x80 + pin*4`.
Decoding the four touched offsets against that layout:

| IOCON offset | `port*0x80 + pin*4` decode | Pin name |
| --- | --- | --- |
| `0x4c` | port 0, pin 19 | `PIO0_19` |
| `0xfc`  | port 1, pin 31 | `PIO1_31` |
| `0x90`  | port 1, pin 4  | `PIO1_4` |
| `0x68`  | port 0, pin 26 | `PIO0_26` |

## Cross-reference against NXP's public data sheet

NXP's `LPC55S2x/LPC552x` product data sheet (publicly downloadable from
`nxp.com/docs/en/nxp/data-sheets/LPC55S2x_LPC552x.pdf`; this is the exact
part family already confirmed physically present on the board — see
`research/source-captures/keyboard-live-mcu-physical-chip-marking-2026-12-11.txt`)
documents, for the `LPC5526JBD100` HLQFP100 package, that `FUNC=4` on each of
these four pins selects:

| Pin name | 100-pin HLQFP package pin | `FUNC=4` signal |
| --- | --- | --- |
| `PIO0_19` | 90 | `SCT0_OUT2` — SCTimer/PWM output 2 |
| `PIO0_26` | 60 | `SCT0_OUT5` — SCTimer/PWM output 5 |
| `PIO1_4`  | 1  | `SCT0_OUT0` — SCTimer/PWM output 0 |
| `PIO1_31` | 91 | `SCT0_OUT6` — SCTimer/PWM output 6 |

This is consistent across every independently retrieved copy of the data
sheet (NXP's own PDF, and mirrors on Mouser/TME/alldatasheet all show the
identical `FUNC` table for these four pins).

## What this establishes, and what it does not

**Establishes:** the candidate firmware's `configure_pin_muxes_for_analog_function`
— called immediately before `SCTIMER_Init`/`SCTIMER_CreateAndScheduleEvent`
inside the one function reachable only from the real, multiply-called
`kscan_adc_init` entry point — configures exactly four physical package
pins (1, 60, 90, 91 on the `LPC5526JBD100` HLQFP100 package) as four
distinct SCTimer PWM output channels (`SCT0_OUT0`, `SCT0_OUT2`, `SCT0_OUT5`,
`SCT0_OUT6`). This identifies four specific, physically locatable MCU pins
plausibly involved in driving the Hall-effect key-matrix scan (e.g. as
timed mux-select/enable lines feeding the LPADC), derived entirely from
already-possessed firmware evidence and NXP's own public datasheet — no
schematic, continuity trace, or other board-specific/proprietary source
was used or needed.

**Does not establish:** that these four SCTimer channels actually drive the
key-matrix/sensor-mux lines rather than some other PWM consumer; which PCB
trace or connector pin each of these four package pins is wired to on the
`179311-PCB-REV-05` carrier (no photo or schematic evidence of that routing
exists yet); the function's own full behavior beyond this configuration
step (its complete body, 632 bytes, is only partially traced per Round
163); or any runtime/execution fact — this is candidate-static only. The
function's own naming (`configure_sctimer_channels_for_kscan_adc`,
`kscan_adc_init`) is this project's established convention from Round 163,
not vendor-confirmed source.

This finding is independently and cheaply falsifiable without a multimeter
or schematic: physical package pins 1, 60, 90, and 91 of the board's own
`LPC5526JBD100` can be checked for PWM-like activity with a basic
oscilloscope probe, which is a far narrower and more tractable check than
blind continuity tracing of an unknown connector.

## Pinned method and limits

Candidate length: **153,296 bytes**. Candidate SHA-256:
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
Disassembler: GNU objdump 2.47.20260726, forced-Thumb, `--adjust-vma=0`,
bounded `[0x6098,0x60da)` plus the literal pool word at `0x60dc`.

## Regression and verification

Added `tests/test_sctimer_pinmux_package_pin_identification_round296.py`
with image-pinned characterization tests for: candidate identity; the
exact raw bytes/instructions of `configure_pin_muxes_for_analog_function`;
the literal mask `0xfffffef0`; the IOCON-offset-to-`PIOx_y` decode math; and
the capture's hedging (it must state this does not establish board-level
wiring or runtime execution).

Focused command:

```text
python3 -m unittest discover -s tests -p 'test_sctimer_pinmux_package_pin_identification_round296.py' -v
```

## Remaining work

Trace the rest of `configure_sctimer_channels_for_kscan_adc`'s 632-byte body
(only partially covered by Round 163) to see how the four SCTimer channels
are actually scheduled/triggered, which could narrow whether they are
scan-drive lines, PWM dimming, or another use. If a physical board photo or
schematic ever becomes available, check whether package pins 1, 60, 90, 91
route toward the key-matrix/sensor connector rather than elsewhere. No
device write, flash, or physical probing occurred or is implied by this
round.
