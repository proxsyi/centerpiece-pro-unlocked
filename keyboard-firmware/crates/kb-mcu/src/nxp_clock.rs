//! Minimal FFI into the vendored NXP `fsl_clock` driver (see
//! `vendor/README.md`), compiled by `build.rs` into a static library
//! for the confirmed exact part `LPC5526JBD100`.
//!
//! [`core_sys_clk_freq_hz`] wraps NXP's own `CLOCK_GetCoreSysClkFreq`,
//! deliberately chosen as the one function exercised here because it
//! is **read-only**: it queries the current SYSCON clock-select/
//! divider register state and computes a frequency from it. It has no
//! side effects and requires no board-specific pin/clock values to be
//! invented -- unlike a real clock-tree bring-up (`CLOCK_AttachClk`/
//! `POWER_...` calls that actually reconfigure the PLL), which needs
//! schematic-level facts about the Centerpiece Pro carrier board this
//! project does not yet have (`REBUILD-ROADMAP.md` milestone 2: "only
//! against confirmed hardware facts"). Calling this from `kb-mcu`'s
//! `main()` proves the vendor C code actually compiles, links, and is
//! callable from Rust -- the same "prove it's linked, not dead-
//! stripped" discipline this project applies to every other module --
//! without configuring or assuming anything about the real board.

unsafe extern "C" {
    fn CLOCK_GetCoreSysClkFreq() -> u32;
}

/// The MCU's current core/system clock frequency in Hz, as computed by
/// NXP's own vendored clock-tree math from live SYSCON register state.
/// Read-only; does not reconfigure any clock.
pub fn core_sys_clk_freq_hz() -> u32 {
    // SAFETY: `CLOCK_GetCoreSysClkFreq` takes no arguments, returns a
    // plain `uint32_t`, and (per NXP's own implementation) only reads
    // SYSCON registers -- no pointers, no global mutable state beyond
    // the hardware registers themselves, and no reentrancy hazard for
    // a single-threaded bare-metal `main`.
    unsafe { CLOCK_GetCoreSysClkFreq() }
}
