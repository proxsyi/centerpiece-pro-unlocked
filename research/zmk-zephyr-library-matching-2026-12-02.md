# ZMK / Zephyr / NXP MCUXpresso-SDK library-function matching against the decompiled firmware

**Date:** 2026-12-02
**Scope:** attempt to build a reference Zephyr/ZMK image for the closest NXP LPC55-family
board, extract named symbols from it, and use those as ground truth to propose names for
currently-unnamed `FUN_xxxxxxxx` functions in `src/*.c`.

This document proposes renames only. No file under `src/` was edited. All proposed matches
are intended for the maintainer to review and apply manually.

---

## 1. Environment / tool versions

| Tool | Version | Install method |
|---|---|---|
| Homebrew | 7.0.18 | pre-installed |
| `west` | v1.5.0 | `pip install west` inside a fresh venv |
| Python (west venv) | 3.12.13 | `brew install python@3.12` (system `/usr/bin/python3` is 3.9.6 and is too old for Zephyr's `requirements-base.txt`, which pins `patool>=2.0.0` requiring Python ≥3.10) |
| `cmake` | 4.5.1 | `brew install cmake` |
| `ninja` | 1.13.2 | `brew install ninja` |
| `dtc` (device-tree compiler) | 1.8.1 | `brew install dtc` |
| `arm-none-eabi-gcc` (+ binutils) | GCC 16.2.0 / binutils 2.47 | `brew install arm-none-eabi-gcc` (pulls `arm-none-eabi-binutils` as a dependency) |
| Zephyr | `main` branch, cloned 2026-12-02 | `west init -m https://github.com/zephyrproject-rtos/zephyr --mr main .` |
| `hal_nxp`, `cmsis`, `cmsis_6` modules | pinned revisions from Zephyr's `main` manifest (`f613017212db…` for hal_nxp) | `west update cmsis cmsis_6 hal_nxp` (narrowed to just the 3 modules actually needed for the LPC55 SoC + CMSIS core headers, to avoid a multi-GB full `west update` of every HAL in the manifest) |
| ZMK | `zmkfirmware/zmk`, shallow clone, `main` | `git clone --depth 1 https://github.com/zmkfirmware/zmk.git` — cloned for reference/string-search purposes; **the actual reference builds below are plain Zephyr samples, not a ZMK application build** (see §3) |

Toolchain selection: `ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb`, `GNUARMEMB_TOOLCHAIN_PATH=/opt/homebrew`
(Homebrew's `arm-none-eabi-gcc`, not the official Zephyr SDK — the Zephyr SDK download was skipped
to save time/bandwidth; the GNU ARM Embedded toolchain is explicitly supported by Zephyr's
`gnuarmemb` variant and built successfully on the first try).

Workspace location: `/Users/cashm/.hermes/cache/scratch/zmk-work/` (outside the git repo, as required).
Not committed, not pushed anywhere.

---

## 2. Board selection

`docs/HARDWARE-SOFTWARE-MAP.md` live-confirms (via the NXP bootloader's own `GetProperty`
responses against the physical device):

- Flash size: `0x00040000` = **262,144 bytes (256 KiB)**
- Flash sector size: `0x00008000` = **32,768 bytes (32 KiB)**
- MCU family: NXP LPC55-family (bootloader self-identifies as "NXP SEMICONDUCTOR INC.")

Zephyr's `boards/nxp/` tree (as of this `main` checkout) has five LPC55-family boards:
`lpcxpresso55s06`, `lpcxpresso55s16`, `lpcxpresso55s28`, `lpcxpresso55s36`, `lpcxpresso55s69`.
Checking each board's declared flash size (`grep flash: boards/nxp/<board>/*.yaml` /
devicetree `reg`):

| Board | Declared flash | Match? |
|---|---|---|
| lpcxpresso55s16 | 256 KB | **exact match** |
| lpcxpresso55s28 | 512 KB | no |
| lpcxpresso55s36 | 246 KB (LPC55S36 has an odd flash map w/ a reserved region) | no |
| lpcxpresso55s69 (cpu0, non-secure) | 256 KB | exact match, but dual-core (cpu0/cpu1), TrustZone-partitioned, PowerQuad/DSP-equipped — a materially more complex part than what's needed for a simple USB-HID keyboard MCU |

**Chosen board: `lpcxpresso55s16` / SoC `lpc55s16`.** It is the simplest single-core LPC55
part that exactly matches the live-confirmed 256 KB flash figure, and is the most conservative
choice given we have no other evidence (dual-core usage, security-world split, DSP use) that
would justify picking the more complex S69.

---

## 3. Builds attempted

A full ZMK application build was **not** attempted: ZMK's existing board definitions are
essentially all nRF52-family; porting a ZMK `.keymap`/shield config to a brand-new
`lpcxpresso55s16` target was judged lower-value for the actual goal (symbol names) than just
building plain Zephyr samples for that exact board, which is the documented fallback in the task
brief. All three builds below are `west build -b lpcxpresso55s16 <sample>`, toolchain env as in
§1.

| Sample | Result | Notes |
|---|---|---|
| `zephyr/samples/hello_world` | **SUCCESS** | 20,328 B flash / 244 KB (8.14%), 4,312 B RAM used |
| `zephyr/samples/subsys/usb/hid-mouse` | **SUCCESS** | 61,696 B flash (24.69%), pulls in the full USB device stack (`subsys/usb/device_next`), `drivers/usb/udc`, `drivers/input`, `drivers/hwinfo` |
| `zephyr/samples/drivers/flash_shell` | **SUCCESS** | 72,380 B flash (28.97%), 44,232 B RAM (67.49%) — pulls in `drivers/flash`, the NXP flash HAL, and (because the shell's `%f`/float-capable formatting path is linked in) the full `libgcc` soft-double-precision-float library |

All three produced a working `zephyr.elf` with full debug symbols (`arm-none-eabi-gcc -g`,
Zephyr's default). No build failures to report — the toolchain and manifest-narrowing approach
worked cleanly on the first attempt once Python was upgraded to 3.12.

---

## 4. Matching methodology

Two approaches were tried; only the second produced usable evidence.

### 4a. String-based matching (unsuccessful — documented for completeness)

`strings` run against `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` turns up extremely strong,
unambiguous ZMK/Zephyr evidence: literal strings `zmk_usb_conn_state_changed` (the actual name
of a ZMK core event-struct type), `kscan_adc`, `usb_mcux`, `sysworkq`/`usbworkq` (Zephyr's
default system/USB workqueue names), devicetree node paths (`flexcomm@86000`, `gpio@0`,
`pint@4000`, `adc@a0000`, `syscon@0`, `ctimer@28000`, `pwm@85000` — all exactly how Zephyr
shell's `device list` / devicetree full-path strings are formatted), and vendor shell-command
help text (`"Reboot LPC to bootloader"`, `"System clock: %d MHz"`, `"Start HID keyboard
(kscan_adc)"`, `"LPC commands"`). This is independent, strong confirmation that the firmware is
genuinely Zephyr-based with CONFIG_SHELL left enabled.

**However**, every one of these strings lives at firmware offset `0x22a5d`–`0x237b4`. The
decompiled `src/*.c` modules only cover `0x00000000`–`0x0001dfff` (`module_00000000_…` through
`module_0001c000_0001dfff.c`, plus the hand-named files). **The `.rodata` string region (and
whatever additional ~30 KB of code lives beyond `0x1e000`, up to the 153,296-byte image end) has
not yet been decompiled into `src/`.** So no currently-named `FUN_xxxxxxxx` in the repo can be
matched by string reference — there simply are no string literals in the already-decompiled
region (checked: the only quoted strings anywhere in `src/*.c` are Ghidra's own disassembly-comment
artifacts, e.g. `"pop {...,lr}; b.w 0x15c5c"`, not program data).

**Recommendation for follow-up:** decompiling `0x0001e000`–`0x00025690` (the remainder of the
image) would very likely yield a large batch of easy, high-confidence renames once those strings
are in Ghidra's output, since e.g. `"Reboot LPC to bootloader"` as a shell-command help string is
only ever referenced from exactly one function (the handler + the `SHELL_CMD_REGISTER` macro's
static struct).

### 4b. Exact byte-sequence matching against the firmware binary (successful)

This is the approach described in the task brief as preferable when tractable. Method:

1. For each reference build, extract the `text` ELF section's raw bytes (`arm-none-eabi-objcopy
   -O binary --only-section=text`).
2. For every code (`T`/`t`) symbol from `arm-none-eabi-nm -S --size-sort`, slice out its exact
   byte range from the extracted section.
3. For every such function body ≥24 bytes, do an **exact substring search** (no masking,
   no fuzzing) for that byte sequence inside `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, restricted
   to the `0x00000000`–`0x0001dfff` range that is actually covered by `src/*.c`.
4. Keep a hit only if: (a) it is an exact byte-for-byte match, (b) the byte sequence occurs
   **exactly once** in that region of the firmware (`fw_code.count(bytes) == 1`), and (c) it is
   ≥24 bytes (chosen to keep false-positive risk from generic short prologues near zero — a
   24+-byte exact match has astronomically low odds of being coincidental).
5. For each firmware offset that got a hit, map the offset to a `FUN_xxxxxxxx` name by checking
   whether a Ghidra function definition starts at exactly that address in `src/*.c`.

This is deliberately conservative — it will produce **false negatives** (misses) whenever the
vendor's actual compiler/optimization flags differ even slightly from Homebrew's GCC 16.2.0 at
`-O2`/Zephyr defaults, but it should produce **zero false positives**, because unrelated code
essentially never agrees byte-for-byte for 24+ consecutive bytes by chance.

Caveat on what these matches mean: a `libgcc` soft-double-precision-float routine or NXP
MCUXpresso-SDK driver routine matching byte-for-byte doesn't just mean "this logic is similar" —
it means the vendor's firmware was compiled from the **literal same upstream source file**
(`libgcc`'s `ieee754-df.S`-derived C soft-float routines, or NXP's `fsl_clock.c`/`fsl_gpio.c`/
`fsl_usart.c` from the same/adjacent MCUXpresso SDK release) with a compiler that happened to
produce identical codegen for that one function. This is strong, not circumstantial, evidence.

---

## 5. Proposed renames

All of the following are backed by an exact, ≥24-byte, globally-unique-in-region byte match
between a `FUN_xxxxxxxx` in `src/*.c` and a named symbol in one of the three reference builds.
Signatures were cross-checked against the AAPCS calling convention for `double` (passed/returned
as two 32-bit register halves, hence Ghidra's `ulonglong`/`uint,uint,uint,uint` signatures below)
as a second, independent confirmation layer.

| `FUN_` (file) | Size | Proposed name | Confidence | Evidence |
|---|---|---|---|---|
| `FUN_00000138` (`module_00000000_00001fff.c:38`) | 634 B | `__aeabi_dsub` (libgcc soft-fp double subtract) | **High** | Exact 634-byte match at firmware offset `0x138`; Ghidra signature `ulonglong FUN(uint,uint,uint,uint)` matches AAPCS `double`-pair-in/`double`-pair-out exactly |
| `FUN_0000013c` (`module_00000000_00001fff.c:278`) | 630 B | `__aeabi_dadd` (libgcc soft-fp double add) | **High** | Exact 630-byte match at offset `0x13c`, immediately adjacent to the above (consistent with libgcc's combined add/sub object); same AAPCS-consistent signature |
| `FUN_000003b4` (`module_00000000_00001fff.c:517`) | 30 B | `__aeabi_ui2d` (unsigned int → double) | **High** | Exact 30-byte match at offset `0x3b4` |
| `FUN_000003d4` (`module_00000000_00001fff.c:585`) | 34 B | `__aeabi_i2d` (signed int → double) | **High** | Exact 34-byte match at offset `0x3d4` |
| `FUN_000003f8` (`module_00000000_00001fff.c:661`) | 66 B | `__aeabi_f2d` (float → double) | **High** | Exact 66-byte match at offset `0x3f8` |
| `FUN_000004a8` (`module_00000000_00001fff.c:760`) | 596 B | `__aeabi_dmul` (libgcc soft-fp double multiply) | **High** | Exact 596-byte match at offset `0x4a8` |
| `FUN_000006fc` (`module_00000000_00001fff.c:990`) | 464 B | `__aeabi_ddiv` (libgcc soft-fp double divide) | **High** | Exact 464-byte match at offset `0x6fc` |
| `FUN_000008dc` (`module_00000000_00001fff.c:1267`) | 122 B | `__cmpdf2` (libgcc soft-fp double 3-way compare; aliased to `__eqdf2`/`__nedf2`) | **High** | Exact 122-byte match at offset `0x8dc` |
| `FUN_00000958` (`module_00000000_00001fff.c:1314`) | 32 B | `__aeabi_cdrcmple` (AAPCS reversed double compare helper) | **High** | Exact 32-byte match at offset `0x958` |
| `FUN_0000c024` (`module_0000c000_0000dfff.c:38`) | 28 B | `arm_irq_enable` (Zephyr Cortex-M arch layer) | **High** | Exact 28-byte match at offset `0xc024`; also called from `endpoint_dispatch.c` (consistent with an IRQ-enable utility called from protocol/command-dispatch code) |
| `FUN_0000c378` (`module_0000c000_0000dfff.c:463`) | 24 B | `arm_core_mpu_enable` (Zephyr ARM MPU driver) | **High** | Exact 24-byte match at offset `0xc378` |
| `FUN_0000f604` (`module_0000e000_0000ffff.c:1352`) | 24 B | `CLOCK_GetFro1MFreq` (NXP MCUXpresso SDK clock driver, `fsl_clock.c`) | **High** | Exact 24-byte match at offset `0xf604` |
| `FUN_0000f634` (`module_0000e000_0000ffff.c:1392`) | 24 B | `CLOCK_GetFroHfFreq` (NXP MCUXpresso SDK clock driver) | **High** | Exact 24-byte match at offset `0xf634`, immediately adjacent to the FRO-1MHz getter above (matches `fsl_clock.c`'s source layout, where these getters are defined back-to-back) |
| `FUN_0000fb00` (`module_0000e000_0000ffff.c:1878`) | 48 B | `CLOCK_EnableUsbhs0DeviceClock` (NXP MCUXpresso SDK, USB-HS device clock enable) | **High** | Exact 48-byte match at offset `0xfb00`; strongly consistent with this being a USB-composite-HID device (confirmed USB VID/PID in `docs/HARDWARE-SOFTWARE-MAP.md`) |
| `FUN_0001a6e0` (`rpc_registry.c:1907`) | 52 B | `CLOCK_SetClkDiv` (NXP MCUXpresso SDK clock divider setter) | **High** | Exact 52-byte match at offset `0x1a6e0`; called 3× with args `(0x20, 1, 0)`, consistent with `CLOCK_SetClkDiv(clock_div_name_t clkDiv, uint32_t divider, bool reset)`'s 3-argument signature |
| `FUN_0001aef2` (`module_0001a000_0001bfff.c:900`) | 30 B | `USART_Enable9bitMode` (NXP MCUXpresso SDK USART driver) | **High** | Exact 30-byte match at offset `0x1aef2` |

**16 proposed renames**, all High confidence by the exact-byte-match criterion above.

### Lower-confidence / informational findings (not proposed as renames)

- **`FUN_0000086a`** (`module_00000000_00001fff.c:1197`, `ulonglong FUN(uint,uint,uint,uint)`)
  contains, as a sub-range starting at offset `0x8cc` relative to file start, exact matches for
  `__gedf2`/`__gtdf2` (138 B) and, a few bytes further in, `__ledf2`/`__ltdf2` (130 B) — consistent
  with libgcc's convention of implementing the double-comparison family (`gt`/`ge`/`lt`/`le`/`eq`/`ne`)
  as several entry points sharing one body. Because the match doesn't align with `FUN_0000086a`'s
  own start address, this is reported as informational only — a rename here would be a guess
  about which specific entry-point name best represents the whole function, not a direct match.
- **`FUN_00019126`** (`module_00018000_00019fff.c:1924`, 52 B total per Ghidra) contains an exact
  32-byte match for NXP's `gpio_mcux_lpc_port_set_masked_raw` (Zephyr GPIO driver for this SoC)
  starting ~20 bytes into the function rather than at its start. Reported as informational; not
  proposed as a rename because the offset mismatch suggests Ghidra's function boundary here
  doesn't cleanly correspond 1:1 with the reference symbol (possibly inlined alongside a short
  wrapper/prologue).
- Firmware offsets `0x43c` (`__aeabi_ul2d`/`__floatundidf`, 106 B) and `0x44c`
  (`__aeabi_l2d`/`__floatdidf`, 90 B) matched exactly, but fall in the gap between
  `FUN_000003f8` (ends `0x3f8+66=0x43a`) and `FUN_000004a8` (starts `0x4a8`) — i.e. inside a
  ~110-byte span that Ghidra did not carve out as its own top-level function in the current
  `src/*.c`. No rename proposed since there is no `FUN_xxxxxxxx` identifier to rename at that
  address.
- `__aeabi_cdrcmple`'s match address (`0x958`) coincides exactly with the already-matched
  `FUN_00000958`, so it's the same row as the `__aeabi_cdrcmple` entry in the main table above
  (not a separate finding).

---

## 6. Honest summary of what this does and doesn't establish

- **868 total functions, 850 unnamed before this work.** This pass proposes names for **16** of
  them (≈1.9% of the unnamed set) — all libgcc soft-float helpers, two Zephyr arch/MPU helpers,
  and four NXP MCUXpresso SDK clock/GPIO/USART driver routines. These are overwhelmingly the
  *easiest possible* category to match (compiler/vendor-library code that is identical across
  builds), not application logic — expect essentially none of the keyboard's actual
  command-dispatch, rapid-trigger/ADC, or storage logic to be matchable this way, since that code
  is unique to this firmware and was never going to appear in a generic Zephyr sample's symbol
  table.
- The build-side goal (any compiled LPC55 reference ELF with debug symbols) **succeeded** on the
  first real attempt, for all three sample types tried, using only `brew`-installed tools (no
  Zephyr SDK download was needed).
- The most promising lead for *further* matching — the big cluster of Zephyr/ZMK-specific and
  vendor-shell-command strings (`zmk_usb_conn_state_changed`, `kscan_adc`, devicetree node paths,
  `"Reboot LPC to bootloader"`, etc.) — sits entirely in firmware bytes `0x1e000`–`0x25690`,
  **outside the currently decompiled `src/*.c` range**. Decompiling that remaining ~30 KB region
  is very likely to be far more productive than further byte-matching against generic Zephyr
  samples, because those strings are each referenced from exactly one function and immediately
  identify it (e.g. the function that loads the literal `"Reboot LPC to bootloader"` string
  pointer is, almost by definition, the bootloader-entry command handler).
- No part of this task touched the physical device, and no `src/*.c` file was modified — only this
  new report file was created.
