//! Fixed keyboard shapes this CLI can operate on, selected at compile
//! time via `--layout` (see `main.rs`'s `run_for_shape` dispatch: one
//! monomorphization per shape, same generic command logic for both --
//! this is what "keep the existing demo compatible" while adding a
//! full-size layout means here: one codebase, two concrete
//! instantiations, not a duplicated CLI).
//!
//! **What is real here, for both shapes:** the USB device identity
//! bytes ([`kb_core::usb_device::RAW_DEVICE_DESCRIPTOR`]) and the HID
//! report descriptor ([`kb_core::descriptor::RAW_REPORT_DESCRIPTOR`])
//! are the same live/candidate-confirmed constants used throughout
//! `kb-core`'s own tests (VID `0x361D`, PID `0x0200`; a 104-bit NKRO
//! keyboard bitmap report and a 6-slot consumer-control report) --
//! the host-visible report *shapes* this simulator produces are the
//! real ones, independent of how many physical keys either demo shape
//! declares. [`demo::SECTOR_LEN`]/[`full::SECTOR_LEN`] both reuse the
//! one live-confirmed flash fact this project has --
//! `docs/HARDWARE-SOFTWARE-MAP.md`'s `GetProperty(5)` result of
//! 32,768-byte sectors -- purely to size the simulated storage
//! realistically.
//!
//! **What is explicitly synthetic / not a confirmed CPro fact, for
//! both shapes:** the USB *configuration* descriptor (no confirmed
//! live capture exists; see `usb_control.rs`'s module doc -- both
//! shapes reuse the same disclosed 41-byte synthetic fixture already
//! used by `kb-core`'s tests and `kb-mcu::main`), the calibration
//! curve (a synthetic flat curve, not a captured Hall-effect sensor
//! response), and -- the whole point of this module -- the **key
//! count, layer count, and default keymap**. `config_protocol.rs`'s
//! module doc notes the real device's candidate-static per-key
//! settings table has ~68 logical slots with an unconfirmed physical
//! mapping; this simulator does not reconstruct that unproven table.
//! [`full`]'s 104-key/3-layer layout is a standard US ANSI full-size
//! keyboard *shape* (function row, number row, QWERTY block, nav
//! cluster, numpad -- 104 physical positions is the textbook ANSI
//! count), built entirely from real, public USB HID Usage Tables
//! keycodes (`kb_core::keycode`) -- "stock semantics" in the sense of
//! using the real standard key-usage IDs a real full-size keyboard
//! would send, but the specific physical arrangement, which key is a
//! layer-hold/toggle, and the Fn-layer media bindings are this
//! project's own fixture choice, not a captured CPro layout.

use kb_core::consumer::usage;
use kb_core::keycode::Keycode;
use kb_core::{ActuationConfig, Binding, KeyLut};

// Synthetic, disclosed: same 41-byte fixture convention as kb-core's
// tests/usb_enumeration.rs, tests/device_harness.rs, kb-mcu::main, and
// the earlier (pre-full-layout) kb-sim -- no confirmed real
// configuration descriptor capture exists for this device, and this
// one placeholder is reused by both shapes (it describes USB-level
// interface/endpoint framing, not key count).
pub const SYNTHETIC_CONFIGURATION_DESCRIPTOR: [u8; 41] = [
    9, 0x02, 41, 0, 1, 1, 0, 0x80, 50, 9, 0x04, 0, 0, 2, 3, 0, 0, 0, 9, 0x21, 0x11, 0x01, 0, 1,
    0x22, 126, 0, 7, 0x05, 0x01, 0x03, 64, 0, 10, 7, 0x05, 0x81, 0x03, 64, 0, 10,
];

const fn default_actuation() -> ActuationConfig {
    ActuationConfig { actuation_point: 2000, release_point: 1500, rapid_trigger: false, rt_sensitivity: 0 }
}

/// The original 6-key demo shape (unchanged from before the full-size
/// layout was added) -- see module doc.
pub mod demo {
    use super::*;

    pub const KEYS: usize = 6;
    pub const CALIBRATION_POINTS: usize = 3;
    pub const LAYERS: usize = 2;
    pub const PROFILES: usize = 4;
    pub const SECTOR_LEN: usize = super::SECTOR_LEN;
    pub const NAME: &str = "demo6";

    fn default_lut() -> KeyLut<CALIBRATION_POINTS> {
        KeyLut::new([0, 2000, 4000], [0, 2000, 4000]).expect("built-in demo curve is well-formed")
    }

    pub fn default_lut_bank() -> [KeyLut<CALIBRATION_POINTS>; KEYS] {
        [default_lut(); KEYS]
    }

    pub fn default_configs() -> [ActuationConfig; KEYS] {
        [default_actuation(); KEYS]
    }

    /// Base layer is `A B C D E F` with key 0 doubling as a momentary
    /// layer-hold for layer 1, where key 1 becomes a consumer
    /// volume-up control -- this project's own demo choice.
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
}

/// A full-size (104-key, US ANSI shape) layout fixture, 3 layers --
/// see module doc for exactly what in here is real vs. this project's
/// own fixture choice.
pub mod full {
    use super::*;

    pub const KEYS: usize = 104;
    pub const CALIBRATION_POINTS: usize = 3;
    pub const LAYERS: usize = 3;
    pub const PROFILES: usize = 4;
    pub const SECTOR_LEN: usize = super::SECTOR_LEN;
    pub const NAME: &str = "full104";

    /// Flat key index 0..103 in standard reading order: Esc+F-row
    /// (13), number row (14), QWERTY/Tab row (14), home/Caps row
    /// (13), bottom-letter/Shift row (12), modifier/Space row (8),
    /// nav cluster (9), arrow cluster (4), numpad (17) = 104. This
    /// row grouping is a layout convention, not a claim about any
    /// physical PCB matrix.
    const BASE_KEYCODES: [Keycode; KEYS] = [
        // Esc + F1..F12 (13) -- indices 0..12
        Keycode::ESCAPE,
        Keycode::F1,
        Keycode::F2,
        Keycode::F3,
        Keycode::F4,
        Keycode::F5,
        Keycode::F6,
        Keycode::F7,
        Keycode::F8,
        Keycode::F9,
        Keycode::F10,
        Keycode::F11,
        Keycode::F12,
        // Number row (14) -- indices 13..26
        Keycode::GRAVE,
        Keycode::NUM_1,
        Keycode::NUM_2,
        Keycode::NUM_3,
        Keycode::NUM_4,
        Keycode::NUM_5,
        Keycode::NUM_6,
        Keycode::NUM_7,
        Keycode::NUM_8,
        Keycode::NUM_9,
        Keycode::NUM_0,
        Keycode::MINUS,
        Keycode::EQUAL,
        Keycode::BACKSPACE,
        // Tab row (14) -- indices 27..40
        Keycode::TAB,
        Keycode::Q,
        Keycode::W,
        Keycode::E,
        Keycode::R,
        Keycode::T,
        Keycode::Y,
        Keycode::U,
        Keycode::I,
        Keycode::O,
        Keycode::P,
        Keycode::LEFT_BRACKET,
        Keycode::RIGHT_BRACKET,
        Keycode::BACKSLASH,
        // Caps/home row (13) -- indices 41..53
        Keycode::CAPS_LOCK,
        Keycode::A,
        Keycode::S,
        Keycode::D,
        Keycode::F,
        Keycode::G,
        Keycode::H,
        Keycode::J,
        Keycode::K,
        Keycode::L,
        Keycode::SEMICOLON,
        Keycode::APOSTROPHE,
        Keycode::ENTER,
        // Shift row (12) -- indices 54..65
        Keycode::LEFT_SHIFT,
        Keycode::Z,
        Keycode::X,
        Keycode::C,
        Keycode::V,
        Keycode::B,
        Keycode::N,
        Keycode::M,
        Keycode::COMMA,
        Keycode::PERIOD,
        Keycode::SLASH,
        Keycode::RIGHT_SHIFT,
        // Bottom row (8) -- indices 66..73
        Keycode::LEFT_CTRL,
        Keycode::LEFT_GUI,
        Keycode::LEFT_ALT,
        Keycode::SPACE,
        Keycode::RIGHT_ALT,
        Keycode::RIGHT_GUI,
        Keycode::APPLICATION,
        Keycode::RIGHT_CTRL,
        // Nav cluster (9) -- indices 74..82
        Keycode::PRINT_SCREEN,
        Keycode::SCROLL_LOCK,
        Keycode::PAUSE,
        Keycode::INSERT,
        Keycode::HOME,
        Keycode::PAGE_UP,
        Keycode::DELETE,
        Keycode::END,
        Keycode::PAGE_DOWN,
        // Arrow cluster (4) -- indices 83..86
        Keycode::UP_ARROW,
        Keycode::LEFT_ARROW,
        Keycode::DOWN_ARROW,
        Keycode::RIGHT_ARROW,
        // Numpad (17) -- indices 87..103
        Keycode::NUM_LOCK,
        Keycode::KEYPAD_SLASH,
        Keycode::KEYPAD_ASTERISK,
        Keycode::KEYPAD_MINUS,
        Keycode::KEYPAD_7,
        Keycode::KEYPAD_8,
        Keycode::KEYPAD_9,
        Keycode::KEYPAD_PLUS,
        Keycode::KEYPAD_4,
        Keycode::KEYPAD_5,
        Keycode::KEYPAD_6,
        Keycode::KEYPAD_1,
        Keycode::KEYPAD_2,
        Keycode::KEYPAD_3,
        Keycode::KEYPAD_ENTER,
        Keycode::KEYPAD_0,
        Keycode::KEYPAD_PERIOD,
    ];

    /// Right Alt (index 70) is the Fn/media layer-hold; Right Ctrl
    /// (index 73) toggles the remap/"gaming" layer -- this project's
    /// own fixture choice, disclosed, not a captured CPro layout.
    const RIGHT_ALT_INDEX: usize = 70;
    const RIGHT_CTRL_INDEX: usize = 73;

    fn default_lut() -> KeyLut<CALIBRATION_POINTS> {
        KeyLut::new([0, 2000, 4000], [0, 2000, 4000]).expect("built-in full-layout curve is well-formed")
    }

    pub fn default_lut_bank() -> [KeyLut<CALIBRATION_POINTS>; KEYS] {
        [default_lut(); KEYS]
    }

    pub fn default_configs() -> [ActuationConfig; KEYS] {
        [default_actuation(); KEYS]
    }

    pub fn default_layers() -> [[Binding; KEYS]; LAYERS] {
        let mut base = [Binding::NoOp; KEYS];
        for (i, code) in BASE_KEYCODES.into_iter().enumerate() {
            base[i] = Binding::Key(code);
        }
        base[RIGHT_ALT_INDEX] = Binding::LayerHold(1);
        base[RIGHT_CTRL_INDEX] = Binding::LayerToggle(2);

        // Layer 1: held via Right Alt -- F1..F7 become media controls
        // (one of this crate's 7 defined consumer usages each), every
        // other key transparent so the base layer still resolves.
        let mut fn_layer = [Binding::Transparent; KEYS];
        fn_layer[1] = Binding::Consumer(usage::SCAN_PREVIOUS_TRACK); // F1
        fn_layer[2] = Binding::Consumer(usage::PLAY_PAUSE); // F2
        fn_layer[3] = Binding::Consumer(usage::SCAN_NEXT_TRACK); // F3
        fn_layer[4] = Binding::Consumer(usage::STOP); // F4
        fn_layer[5] = Binding::Consumer(usage::MUTE); // F5
        fn_layer[6] = Binding::Consumer(usage::VOLUME_DECREMENT); // F6
        fn_layer[7] = Binding::Consumer(usage::VOLUME_INCREMENT); // F7

        // Layer 2: toggled via Right Ctrl -- W/A/S/D become arrow
        // keys (a common "gaming layer" remap), everything else
        // transparent.
        let mut remap_layer = [Binding::Transparent; KEYS];
        remap_layer[29] = Binding::Key(Keycode::UP_ARROW); // W
        remap_layer[42] = Binding::Key(Keycode::LEFT_ARROW); // A
        remap_layer[43] = Binding::Key(Keycode::DOWN_ARROW); // S
        remap_layer[44] = Binding::Key(Keycode::RIGHT_ARROW); // D

        [base, fn_layer, remap_layer]
    }
}

/// Shared by both shapes -- see module doc.
const SECTOR_LEN: usize = 32_768;
