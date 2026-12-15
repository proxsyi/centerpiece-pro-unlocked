//! Minimal FFI into the vendored NXP `fsl_lpadc` driver (see
//! `vendor/README.md`) plus this crate's own glue
//! (`csrc/lpadc_bringup.c`), compiled by `build.rs`.
//!
//! [`lpadc0_bringup`] performs real (not stubbed) module-level LPADC
//! bring-up (`LPADC_GetDefaultConfig` then `LPADC_Init`, which
//! ungates the clock, resets the module and FIFOs, and applies
//! NXP's own default configuration) -- the same "confirmed-safe,
//! no board-specific value invented" bar `nxp_clock.rs` and
//! `sct_bringup.rs` already apply. Deliberately stops there: no
//! conversion command, channel, or trigger is configured, because
//! that needs the ADC *input* pin-mux trace this project does not
//! have (Round 296/297 only confirmed four SCTimer *PWM output*
//! pins). [`kb_core::adc_scan`]'s `ChannelAssignment::Unconfirmed`
//! gate is what keeps that gap explicit and fail-closed at the
//! logic layer; this module keeps it explicit at the hardware-driver
//! layer by simply not implementing per-channel triggering at all.

unsafe extern "C" {
    fn kb_mcu_lpadc0_bringup();
}

/// Runs the vendored LPADC driver's default-config module-level
/// bring-up for `ADC0`.
///
/// # Safety
///
/// Calls into real vendor C that writes ADC0 and SYSCON hardware
/// registers if ever executed on the real board. The same
/// single-threaded, run-once-at-boot precondition
/// [`crate::pin_mux::configure_kscan_adc_sct_pins`] documents applies
/// here. This project does not call this from anything that actually
/// executes on hardware.
pub unsafe fn lpadc0_bringup() {
    unsafe { kb_mcu_lpadc0_bringup() }
}

/// Why a real-hardware [`AdcChannelReader`](kb_core::adc_scan::AdcChannelReader)
/// call failed.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LpadcError {
    /// Per-channel conversion triggering is not implemented: this
    /// project has not confirmed which physical pins feed the
    /// LPADC's input channels (a separate, not-yet-done trace from
    /// the SCTimer *output* pins Round 296/297 confirmed), so no
    /// conversion-command/trigger configuration exists to call. This
    /// is a deliberate, permanent gate, not a TODO that silently
    /// falls back to a guessed value.
    ChannelConfigNotImplemented,
}

/// The real-hardware [`AdcChannelReader`](kb_core::adc_scan::AdcChannelReader)
/// backend for `ADC0`. Every call currently returns
/// [`LpadcError::ChannelConfigNotImplemented`] -- see this module's
/// doc comment and [`LpadcError::ChannelConfigNotImplemented`]'s own
/// doc for why. Constructing this type and calling
/// [`lpadc0_bringup`] are both real, immediately useful steps
/// (module-level bring-up, matching the real hardware's own
/// confirmed init sequence) that do not require resolving that gap
/// first.
pub struct Lpadc0Reader;

impl kb_core::adc_scan::AdcChannelReader for Lpadc0Reader {
    type Error = LpadcError;

    fn read_channel(&mut self, _channel: u8) -> Result<u16, Self::Error> {
        Err(LpadcError::ChannelConfigNotImplemented)
    }
}
