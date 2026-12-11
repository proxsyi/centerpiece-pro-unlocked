# Vendor NXP/ARM SDK files

This directory vendors a minimal, hand-picked subset of **official NXP and ARM
source files** needed to compile real board-support C for the now-confirmed
exact MCU part, `LPC5526JBD100` (see `docs/HARDWARE-SOFTWARE-MAP.md` §2.1 in
the main repo for how that part number was confirmed). This is the "board-
supported C where it makes sense" exception to this project's otherwise
all-Rust, clean-room policy: vendor-supplied clock/peripheral-register
boilerplate is exactly the kind of code a vendor SDK already solves
correctly, and reimplementing a chip's own register layout from scratch
would add risk for zero benefit. None of this is the *keyboard application
logic* this project is independently rebuilding in Rust (`kb-core`) --
it is strictly register-access/clock-math boilerplate.

## `cmsis/` and `drivers/` -- NXP MCUXpresso SDK, `LPC5526_DFP` CMSIS pack

- **Source:** `https://mcuxpresso.nxp.com/cmsis_pack/repo/NXP.LPC5526_DFP.26.06.00.pack`
  (official NXP CMSIS Device Family Pack for LPC5526, version 26.6.0, fetched
  2026-12-11).
- **License:** every individual file copied here declares
  `SPDX-License-Identifier: BSD-3-Clause` in its own header comment --
  checked file-by-file before copying, not assumed from the pack's overall
  cover license. Only BSD-3-Clause files were copied; no middleware or
  proprietary-licensed component from the pack is included.
- **Files kept:** CMSIS peripheral-access-layer device headers
  (`LPC5526.h`, `LPC5526_COMMON.h`, `LPC5526_features.h`,
  `fsl_device_registers.h`, `periph/*.h` -- raw register struct layouts,
  no logic), plus the `fsl_common`, `fsl_common_arm`, `fsl_clock`,
  `fsl_power`, and `fsl_iocon` drivers (clock-tree math and basic
  peripheral-clock gating; `fsl_iocon.h` is header-only register
  definitions). GCC linker scripts `LPC5526_flash.ld`/`LPC5526_ram.ld` are
  also kept for future reference but **not currently used** by this
  project's build (see `main.rs`'s doc comment on why `cortex-m-rt`'s own
  linker integration is kept instead, for now).
- **Deliberately NOT vendored:** the startup assembly file
  (`startup_LPC5526.S`) and `system_LPC5526.c`'s `SystemInit` --
  `cortex-m-rt` already owns the reset vector table and early init in this
  project, and duplicating/overriding that is out of scope for this module.
  Also not vendored: any ADC/GPIO/pin-mux driver, and any board-specific
  `clock_config.c`/`pin_mux.c`/`board.c` template -- those require real
  schematic-level pin/clock-tree facts about the Centerpiece Pro carrier
  board that are not yet available (see `REBUILD-ROADMAP.md` milestone 2:
  "only against confirmed hardware facts").

## `arm-cmsis-core/` -- ARM CMSIS-Core (Cortex-M)

- **Source:** `https://github.com/ARM-software/CMSIS_5`, `CMSIS/Core/Include/`,
  fetched from the `master` branch 2026-12-11. This is a separate,
  ARM-maintained dependency that NXP's own device header
  (`LPC5526_COMMON.h`) `#include`s but does not bundle in its own pack.
- **License:** `SPDX-License-Identifier: Apache-2.0` (Arm Limited), checked
  per-file before copying.
- **Files kept:** `core_cm33.h`, `cmsis_version.h`, `cmsis_compiler.h`,
  `cmsis_gcc.h` (the GCC-toolchain branch of `cmsis_compiler.h`'s compiler
  dispatch -- this project only builds with `arm-none-eabi-gcc`/`cc` via
  the `cc` crate, so the Clang/ARMCC/IAR variants were not needed and were
  not copied), `mpu_armv8.h`. The older CMSIS3-era `core_cmFunc.h`/
  `core_cmInstr.h`/`core_cmSimd.h` headers `core_cm33.h` used to need no
  longer exist upstream (confirmed 404 from the same fetch) and are not
  `#include`d by the current `core_cm33.h`.

## Toolchain requirement

Compiling real NXP driver C requires an `arm-none-eabi-gcc` with
bundled newlib headers (`assert.h`, `stdlib.h`, etc. -- NXP's driver
sources `#include` these). This project's existing Homebrew
`arm-none-eabi-gcc` formula (used for the Rust cross-build's linking
step) is **compiler-only** and does not bundle newlib at all --
confirmed via `arm-none-eabi-gcc -print-search-dirs`, which lists no
`arm-none-eabi/include` path with libc headers. `build.rs` therefore
looks for a *second*, newlib-bundling toolchain specifically for
compiling vendor C (it does not replace or affect the Homebrew
compiler used everywhere else):

```
mkdir -p ~/.local/share
curl -L -o /tmp/xpack-arm.tar.gz \
  https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack/releases/download/v15.2.1-1.1/xpack-arm-none-eabi-gcc-15.2.1-1.1-darwin-arm64.tar.gz
tar xzf /tmp/xpack-arm.tar.gz -C /tmp
mv /tmp/xpack-arm-none-eabi-gcc-15.2.1-1.1 ~/.local/share/xpack-arm-none-eabi-gcc
```

(substitute the matching release asset for a non-macOS-arm64 host).
`build.rs` checks this exact path, or the `CPRO_ARM_GCC_WITH_NEWLIB`
environment variable as an override, and panics with this same
instruction if neither is found -- it does not silently fall back to
a compiler that would fail the same way on `#include <assert.h>`.
This ~1 GiB toolchain download is not committed to the repository or
tracked by git in any way; it is a one-time local machine setup.

## Build integration

`build.rs` compiles `drivers/fsl_clock.c` only (not `fsl_common.c`/
`fsl_common_arm.c` -- confirmed by inspecting `fsl_clock.c`'s actual
call graph that it needs neither; those two files pull in
`malloc`/`free`/`memset` dependencies this module has no need for) via
the `cc` crate into a static library linked into the `kb-mcu` binary,
with both `cmsis/` and `arm-cmsis-core/` on the include path.
`src/nxp_clock.rs` is a minimal `extern "C"` FFI binding to a single
function, `CLOCK_GetCoreSysClkFreq`, deliberately chosen because it is
**read-only** (queries the current SYSCON clock-select/divider
register state and computes a frequency; it has no side effects and
requires no board-specific pin/clock values to be invented). Calling
it from `kb-mcu`'s `main()` proves the vendor C code actually
compiles, links, and is callable from Rust for this exact confirmed
part -- the same "prove it's linked, not dead-stripped" discipline
this project applies to every other module.

Nothing in this vendor directory, nor anything it drives, writes to flash,
reconfigures clocks, or touches GPIO/ADC/pin-mux registers. That remains
explicitly out of scope until real schematic-level board facts are
available (clock-tree/pin-mux bring-up) and, separately, until real
on-device execution is authorized (not just a Cortex-M33 cross-build).
