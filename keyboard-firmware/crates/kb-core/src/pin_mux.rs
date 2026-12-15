//! Pure, host-testable IOCON pin-mux math for the four physical MCU
//! package pins the candidate firmware's `kscan_adc` SCTimer setup
//! configures as `SCT0_OUTn` channels.
//!
//! This module intentionally contains **no** hardware I/O (no
//! `read_volatile`/`write_volatile`, no `unsafe`): the actual register
//! access lives in `kb-mcu` (the one crate with real MMIO), so the
//! address/mask/or-value math itself can be verified by ordinary host
//! `cargo test`, same as the rest of `kb-core`.
//!
//! Every constant here is a direct, already-reviewed citation of
//! disassembly evidence, not an invented value:
//!
//! - Register addresses, the AND-mask, and the OR-value are the exact
//!   bytes the candidate firmware's `configure_pin_muxes_for_analog_function`
//!   (image address `0x6098`) writes, verified against the raw candidate
//!   image bytes. See
//!   `research/source-captures/keyboard-candidate-sctimer-pinmux-package-pin-identification-round296-2026-12-14.md`.
//! - The `FUNC=4` → `SCT0_OUTn` → physical package pin mapping is NXP's
//!   own public `LPC55S2x/LPC552x` data sheet pin description table for
//!   the `LPC5526JBD100` HLQFP100 package (not a schematic, not
//!   proprietary/leaked data) -- also cited in the same capture.
//!
//! This is firmware-register-configuration knowledge only. It does
//! **not** establish which physical key (if any) each `SCT0_OUTn`
//! channel scans, or how any of the four pins route on the
//! `179311-PCB-REV-05` carrier board -- that still needs either the
//! still-unavailable schematic or continuity tracing on real hardware.

/// IOCON peripheral base address (secure alias), `LPC5526JBD100`.
pub const IOCON_BASE: u32 = 0x4000_1000;

/// `AHBCLKCTRLSET0` offset within the SYSCON block at `0x4000_0000`,
/// and the bit this round's traced setup sets (bit 13, value
/// `0x2000`) to ungate the IOCON peripheral clock before writing any
/// of its registers. Verified at candidate image address `0x6098`.
pub const SYSCON_BASE: u32 = 0x4000_0000;
pub const SYSCON_AHBCLKCTRLSET0_OFFSET: u32 = 0x220;
pub const SYSCON_IOCON_CLOCK_ENABLE_BIT: u32 = 0x2000;

/// AND-mask the candidate applies to each IOCON register before
/// OR-ing in the new function/mode: clears exactly the 4-bit `FUNC`
/// field (bits `[3:0]`) and the `DIGIMODE` bit (bit 8), leaving every
/// other field (`MODE`, `SLEW`, `INVERT`, pull configuration, etc.)
/// untouched. Verified against the literal pool word at candidate
/// image address `0x60dc`.
pub const IOCON_FUNC4_DIGITAL_CLEAR_MASK: u32 = 0xFFFF_FEF0;

/// OR-value the candidate applies after masking: `FUNC=4`,
/// `DIGIMODE=1` (per the vendored CMSIS header's
/// `IOCON_PIO_FUNC_MASK=0xF` / `IOCON_PIO_DIGIMODE_MASK=0x100` field
/// layout). Verified at candidate image address `0x60ae`/`0x60ba`/
/// `0x60c8`/`0x60d4`.
pub const IOCON_FUNC4_DIGITAL_SET_VALUE: u32 = 0x104;

/// One of the four IOCON registers the candidate's
/// `configure_pin_muxes_for_analog_function` touches, and the
/// `SCT0_OUTn` / physical package pin it selects via `FUNC=4` per
/// NXP's public data sheet.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct KscanAdcSctPin {
    /// Offset from [`IOCON_BASE`] of this pin's IOCON register.
    pub iocon_offset: u32,
    /// `PIOx_y` pin name, decoded from the offset via the vendored
    /// CMSIS IOCON layout (`port*0x80 + pin*4`).
    pub pio_name: &'static str,
    /// The `SCT0_OUTn` signal `FUNC=4` selects on this pin.
    pub sct_out_channel: &'static str,
    /// Physical pin number on the confirmed `LPC5526JBD100` HLQFP100
    /// package.
    pub package_pin: u8,
}

/// The four pins `configure_pin_muxes_for_analog_function` configures,
/// in the exact order the candidate writes them (`+0x4c`, `+0xfc`,
/// `+0x90`, `+0x68`).
pub const KSCAN_ADC_SCT_PINS: [KscanAdcSctPin; 4] = [
    KscanAdcSctPin {
        iocon_offset: 0x4c,
        pio_name: "PIO0_19",
        sct_out_channel: "SCT0_OUT2",
        package_pin: 90,
    },
    KscanAdcSctPin {
        iocon_offset: 0xfc,
        pio_name: "PIO1_31",
        sct_out_channel: "SCT0_OUT6",
        package_pin: 91,
    },
    KscanAdcSctPin {
        iocon_offset: 0x90,
        pio_name: "PIO1_4",
        sct_out_channel: "SCT0_OUT0",
        package_pin: 1,
    },
    KscanAdcSctPin {
        iocon_offset: 0x68,
        pio_name: "PIO0_26",
        sct_out_channel: "SCT0_OUT5",
        package_pin: 60,
    },
];

/// Applies the candidate's exact read-modify-write: clear `FUNC`/
/// `DIGIMODE`, then set `FUNC=4`/`DIGIMODE=1`, preserving every other
/// bit of the register's current value.
///
/// Pure function -- no I/O. The caller (`kb-mcu`) is responsible for
/// reading the current register value, passing it here, and writing
/// the result back.
pub const fn func4_digital_rmw(current_register_value: u32) -> u32 {
    (current_register_value & IOCON_FUNC4_DIGITAL_CLEAR_MASK) | IOCON_FUNC4_DIGITAL_SET_VALUE
}

/// Absolute IOCON register address for one of [`KSCAN_ADC_SCT_PINS`].
pub const fn iocon_register_address(pin: &KscanAdcSctPin) -> u32 {
    IOCON_BASE + pin.iocon_offset
}

/// Absolute `SYSCON AHBCLKCTRLSET0` address to write
/// [`SYSCON_IOCON_CLOCK_ENABLE_BIT`] to before touching any IOCON
/// register.
pub const fn syscon_ahbclkctrlset0_address() -> u32 {
    SYSCON_BASE + SYSCON_AHBCLKCTRLSET0_OFFSET
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn mask_clears_exactly_func_and_digimode_bits() {
        // FUNC occupies bits [3:0], DIGIMODE is bit 8: together 0x10f.
        assert_eq!(!IOCON_FUNC4_DIGITAL_CLEAR_MASK & 0xffff, 0x10f);
    }

    #[test]
    fn or_value_selects_func4_and_digital_mode() {
        assert_eq!(IOCON_FUNC4_DIGITAL_SET_VALUE & 0xf, 4);
        assert_eq!((IOCON_FUNC4_DIGITAL_SET_VALUE >> 8) & 1, 1);
    }

    #[test]
    fn rmw_preserves_unrelated_bits() {
        // A register value with every other field already set to
        // something nonzero (MODE, SLEW, INVERT, etc. -- anything
        // outside the 0x10f mask) must survive untouched.
        let noise = 0xDEAD_0000 | 0x0000_0C40; // MODE/SLEW/INVERT-ish bits, FUNC=0, DIGIMODE=0
        let result = func4_digital_rmw(noise);
        assert_eq!(result & !0x10fu32, noise & !0x10fu32);
        assert_eq!(result & 0xf, 4);
        assert_eq!((result >> 8) & 1, 1);
    }

    #[test]
    fn rmw_is_idempotent() {
        let once = func4_digital_rmw(0);
        let twice = func4_digital_rmw(once);
        assert_eq!(once, twice);
    }

    #[test]
    fn four_pins_match_round_296_citation() {
        let offsets: [u32; 4] = KSCAN_ADC_SCT_PINS.map(|p| p.iocon_offset);
        assert_eq!(offsets, [0x4c, 0xfc, 0x90, 0x68]);
        let names: [&str; 4] = KSCAN_ADC_SCT_PINS.map(|p| p.pio_name);
        assert_eq!(names, ["PIO0_19", "PIO1_31", "PIO1_4", "PIO0_26"]);
        let channels: [&str; 4] = KSCAN_ADC_SCT_PINS.map(|p| p.sct_out_channel);
        assert_eq!(channels, ["SCT0_OUT2", "SCT0_OUT6", "SCT0_OUT0", "SCT0_OUT5"]);
        let pins: [u8; 4] = KSCAN_ADC_SCT_PINS.map(|p| p.package_pin);
        assert_eq!(pins, [90, 91, 1, 60]);
    }

    #[test]
    fn iocon_offset_decodes_to_the_named_pio_port_and_pin() {
        // port*0x80 + pin*4, per the vendored CMSIS IOCON layout.
        fn decode(off: u32) -> (u32, u32) {
            (off / 0x80, (off % 0x80) / 4)
        }
        assert_eq!(decode(0x4c), (0, 19)); // PIO0_19
        assert_eq!(decode(0xfc), (1, 31)); // PIO1_31
        assert_eq!(decode(0x90), (1, 4)); // PIO1_4
        assert_eq!(decode(0x68), (0, 26)); // PIO0_26
    }

    #[test]
    fn absolute_addresses_match_the_traced_disassembly() {
        assert_eq!(iocon_register_address(&KSCAN_ADC_SCT_PINS[0]), 0x4000_104c);
        assert_eq!(iocon_register_address(&KSCAN_ADC_SCT_PINS[1]), 0x4000_10fc);
        assert_eq!(iocon_register_address(&KSCAN_ADC_SCT_PINS[2]), 0x4000_1090);
        assert_eq!(iocon_register_address(&KSCAN_ADC_SCT_PINS[3]), 0x4000_1068);
        assert_eq!(syscon_ahbclkctrlset0_address(), 0x4000_0220);
    }
}
