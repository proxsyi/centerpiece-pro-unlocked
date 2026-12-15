//! The fixed demo keyboard shape this CLI drives.
//!
//! **What is real here:** the USB device identity bytes
//! ([`kb_core::usb_device::RAW_DEVICE_DESCRIPTOR`]) and the HID report
//! descriptor ([`kb_core::descriptor::RAW_REPORT_DESCRIPTOR`]) are the
//! same live/candidate-confirmed constants used throughout `kb-core`'s
//! own tests (VID `0x361D`, PID `0x0200`; a 104-bit NKRO keyboard
//! bitmap report and a 6-slot consumer-control report) — the host-
//! visible report *shapes* this simulator produces are the real ones.
//!
//! **What is explicitly synthetic / not a confirmed CPro fact:**
//!
//! - The USB *configuration* descriptor (interface/endpoint layout):
//!   no confirmed live capture exists (see `usb_control.rs`'s module
//!   doc); this crate reuses the same disclosed 41-byte synthetic
//!   fixture as `kb-core`'s tests and `kb-mcu::main`.
//! - **The key count, layer count, and default keymap below.**
//!   `config_protocol.rs`'s module doc notes the real device's
//!   candidate-static per-key settings table has ~68 logical slots
//!   with an unconfirmed physical mapping. This simulator deliberately
//!   does *not* reconstruct that unproven table; [`KEYS`]/[`LAYERS`]
//!   are this project's own small demo shape, chosen only so the CLI
//!   has something concrete to remap/actuate/replay against.
//! - The calibration curve (`default_lut`) is a synthetic flat curve,
//!   not a captured Hall-effect sensor response.
//!
//! **What is real again:** [`SECTOR_LEN`] uses the one live-confirmed
//! flash fact this project has — `docs/HARDWARE-SOFTWARE-MAP.md`'s
//! `GetProperty(5)` result of 32,768-byte sectors — purely to size the
//! simulated storage realistically; it does not imply any profile
//! record actually occupies anywhere near a full sector (it does not:
//! see [`kb_core::storage`]'s record-length formula).

use kb_core::consumer::usage;
use kb_core::{ActuationConfig, Binding, KeyLut, Keycode, Keymap};

/// This simulator's demo key count — **not** the real CPro key count
/// (unconfirmed; see module doc).
pub const KEYS: usize = 6;
/// Calibration curve points per key.
pub const CALIBRATION_POINTS: usize = 3;
/// Layers in the demo keymap (base layer + one momentary layer).
pub const LAYERS: usize = 2;
/// Independently saved/selectable profiles.
pub const PROFILES: usize = 4;
/// Live-confirmed real flash sector size (see module doc); used only
/// to size the simulated storage file, not a claim about record size.
pub const SECTOR_LEN: usize = 32_768;

// Synthetic, disclosed: same 41-byte fixture convention as
// kb-core's tests/usb_enumeration.rs, tests/device_harness.rs, and
// kb-mcu::main -- no confirmed real configuration descriptor capture
// exists for this device.
pub const SYNTHETIC_CONFIGURATION_DESCRIPTOR: [u8; 41] = [
    9, 0x02, 41, 0, 1, 1, 0, 0x80, 50, 9, 0x04, 0, 0, 2, 3, 0, 0, 0, 9, 0x21, 0x11, 0x01, 0, 1,
    0x22, 126, 0, 7, 0x05, 0x01, 0x03, 64, 0, 10, 7, 0x05, 0x81, 0x03, 64, 0, 10,
];

/// A flat, synthetic calibration curve (see module doc) shared by
/// every key in the demo shape.
pub fn default_lut() -> KeyLut<CALIBRATION_POINTS> {
    KeyLut::new([0, 2000, 4000], [0, 2000, 4000]).expect("built-in demo curve is well-formed")
}

pub fn default_lut_bank() -> [KeyLut<CALIBRATION_POINTS>; KEYS] {
    [default_lut(); KEYS]
}

pub fn default_actuation() -> ActuationConfig {
    ActuationConfig {
        actuation_point: 2000,
        release_point: 1500,
        rapid_trigger: false,
        rt_sensitivity: 0,
    }
}

pub fn default_configs() -> [ActuationConfig; KEYS] {
    [default_actuation(); KEYS]
}

/// The factory-default keymap: base layer is `A B C D E F` with key 0
/// doubling as a momentary layer-hold for layer 1, where key 1 becomes
/// a consumer volume-up control. Entirely this project's own demo
/// choice -- see module doc.
pub fn default_layers() -> [[Binding; KEYS]; LAYERS] {
    [
        [
            Binding::LayerHold(1),
            Binding::Key(Keycode::B),
            Binding::Key(Keycode::C),
            Binding::Key(Keycode::D),
            Binding::Key(Keycode::E),
            Binding::Key(Keycode::F),
        ],
        [
            Binding::Transparent,
            Binding::Consumer(usage::VOLUME_INCREMENT),
            Binding::Transparent,
            Binding::Transparent,
            Binding::Transparent,
            Binding::Transparent,
        ],
    ]
}

pub fn default_keymap() -> Keymap<KEYS, LAYERS> {
    Keymap::new(default_layers())
}
