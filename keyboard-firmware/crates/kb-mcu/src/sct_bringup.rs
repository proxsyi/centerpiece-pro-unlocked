//! Minimal FFI into the vendored NXP `fsl_sctimer` driver (see
//! `vendor/README.md`) plus this crate's own glue
//! (`csrc/sct_bringup.c`), compiled by `build.rs` for the confirmed
//! exact part `LPC5526JBD100`.
//!
//! [`sct0_bringup`] performs the real SCTimer peripheral bring-up
//! sequence Round 297 traced in the candidate firmware's own
//! `configure_sctimer_channels_for_kscan_adc` (`SCTIMER_GetDefaultConfig`
//! then `SCTIMER_Init`, which in turn ungates the SCT0 clock via
//! `CLOCK_EnableClock` and writes `CONFIG`/`CTRL`/`OUTPUT`) -- using
//! NXP's own default configuration values, not any invented
//! board-specific setting.
//!
//! Deliberately stops here: the candidate's further per-channel edge-
//! event scheduling (`schedule_two_events_and_link_masks`,
//! `configure_sctimer_pwm_edge_event_and_outputs`) has an open
//! interpretation question Round 298 flagged (why only 4 of the 8
//! internal `SCT0_OUTn` channels it configures are physically pinned
//! out) that has not been resolved; porting that part now would risk
//! committing an unreviewed, possibly-wrong translation into code that
//! looks authoritative. See `keyboard-firmware/REBUILD-ROADMAP.md`'s
//! latest entry for the explicit next step.

unsafe extern "C" {
    fn kb_mcu_sct0_bringup() -> i32;
}

/// NXP SDK's own `kStatus_Success` value (`fsl_common.h`,
/// `MAKE_STATUS(kStatusGroup_Generic, 0)` evaluates to `0`).
pub const STATUS_SUCCESS: i32 = 0;

/// Runs the vendored SCTIMER driver's default-config bring-up for
/// `SCT0`. Returns the SDK's own `status_t`
/// ([`STATUS_SUCCESS`] on success).
///
/// # Safety
///
/// Calls into real vendor C that writes SCT0 and SYSCON hardware
/// registers if ever executed on the real board. The same
/// single-threaded, run-once-at-boot precondition
/// [`crate::pin_mux::configure_kscan_adc_sct_pins`] documents applies
/// here. This project does not call this from anything that actually
/// executes on hardware.
pub unsafe fn sct0_bringup() -> i32 {
    unsafe { kb_mcu_sct0_bringup() }
}
