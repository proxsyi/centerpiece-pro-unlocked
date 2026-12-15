//! Real MMIO for the four IOCON pin-mux registers `kb_core::pin_mux`
//! identifies. This is the one place the actual `read_volatile`/
//! `write_volatile` side effects happen -- `kb_core::pin_mux` itself
//! contains only pure, host-testable address/mask math.
//!
//! Calling [`configure_kscan_adc_sct_pins`] performs the exact
//! candidate sequence Round 296 traced: ungate the IOCON peripheral
//! clock via `SYSCON AHBCLKCTRLSET0`, then read-modify-write each of
//! the four IOCON registers to `FUNC=4`/`DIGIMODE=1`. It writes real
//! hardware registers if ever executed on the real board -- which this
//! project does **not** do without separate device-write approval.
//! This module only needs to build and link for Cortex-M33 (verified
//! by `cargo build --target thumbv8m.main-none-eabihf`); it is not
//! flashed or run on real hardware by anything in this repository.
#![allow(unsafe_code)] // kb-mcu is the one crate allowed real MMIO.

use kb_core::pin_mux::{
    func4_digital_rmw, iocon_register_address, syscon_ahbclkctrlset0_address,
    KSCAN_ADC_SCT_PINS, SYSCON_IOCON_CLOCK_ENABLE_BIT,
};

/// Ungates the IOCON peripheral clock, then configures the four
/// physical package pins Round 296 found wired to `SCT0_OUTn`
/// channels (`PIO0_19`, `PIO1_31`, `PIO1_4`, `PIO0_26` -> package pins
/// 90, 91, 1, 60) to `FUNC=4`/`DIGIMODE=1`, preserving every other
/// field of each register's existing value.
///
/// # Safety
///
/// The caller must ensure this runs with the MCU's memory map already
/// live (i.e. after reset, before anything else touches these same
/// IOCON registers concurrently) -- the same precondition any
/// bare-metal register-level driver call requires. This project does
/// not call this from anything that actually executes on hardware.
pub unsafe fn configure_kscan_adc_sct_pins() {
    let syscon_addr = syscon_ahbclkctrlset0_address() as *mut u32;
    core::ptr::write_volatile(syscon_addr, SYSCON_IOCON_CLOCK_ENABLE_BIT);

    for pin in KSCAN_ADC_SCT_PINS.iter() {
        let addr = iocon_register_address(pin) as *mut u32;
        let current = core::ptr::read_volatile(addr);
        core::ptr::write_volatile(addr, func4_digital_rmw(current));
    }
}
