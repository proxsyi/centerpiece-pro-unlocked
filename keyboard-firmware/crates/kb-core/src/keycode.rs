//! USB HID "Keyboard/Keypad Page" (0x07) usage IDs and modifier bits.
//!
//! These values are taken from the public USB HID Usage Tables
//! specification (§10, "Keyboard/Keypad Page"), not from any vendor
//! firmware. They are the same codes every USB boot-protocol keyboard in
//! existence uses; there is nothing CPro-specific or vendor-derived here.

/// A single HID keyboard usage ID (the "keycode" byte sent in a boot
/// keyboard report's key-array slots). `0x00` is "no event" (reserved).
#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct Keycode(pub u8);

impl Keycode {
    pub const NONE: Keycode = Keycode(0x00);
    pub const ERROR_ROLL_OVER: Keycode = Keycode(0x01);

    pub const A: Keycode = Keycode(0x04);
    pub const B: Keycode = Keycode(0x05);
    pub const C: Keycode = Keycode(0x06);
    pub const D: Keycode = Keycode(0x07);
    pub const E: Keycode = Keycode(0x08);
    pub const F: Keycode = Keycode(0x09);
    pub const G: Keycode = Keycode(0x0A);
    pub const H: Keycode = Keycode(0x0B);
    pub const I: Keycode = Keycode(0x0C);
    pub const J: Keycode = Keycode(0x0D);
    pub const K: Keycode = Keycode(0x0E);
    pub const L: Keycode = Keycode(0x0F);
    pub const M: Keycode = Keycode(0x10);
    pub const N: Keycode = Keycode(0x11);
    pub const O: Keycode = Keycode(0x12);
    pub const P: Keycode = Keycode(0x13);
    pub const Q: Keycode = Keycode(0x14);
    pub const R: Keycode = Keycode(0x15);
    pub const S: Keycode = Keycode(0x16);
    pub const T: Keycode = Keycode(0x17);
    pub const U: Keycode = Keycode(0x18);
    pub const V: Keycode = Keycode(0x19);
    pub const W: Keycode = Keycode(0x1A);
    pub const X: Keycode = Keycode(0x1B);
    pub const Y: Keycode = Keycode(0x1C);
    pub const Z: Keycode = Keycode(0x1D);

    pub const NUM_1: Keycode = Keycode(0x1E);
    pub const NUM_2: Keycode = Keycode(0x1F);
    pub const NUM_3: Keycode = Keycode(0x20);
    pub const NUM_4: Keycode = Keycode(0x21);
    pub const NUM_5: Keycode = Keycode(0x22);
    pub const NUM_6: Keycode = Keycode(0x23);
    pub const NUM_7: Keycode = Keycode(0x24);
    pub const NUM_8: Keycode = Keycode(0x25);
    pub const NUM_9: Keycode = Keycode(0x26);
    pub const NUM_0: Keycode = Keycode(0x27);

    pub const ENTER: Keycode = Keycode(0x28);
    pub const ESCAPE: Keycode = Keycode(0x29);
    pub const BACKSPACE: Keycode = Keycode(0x2A);
    pub const TAB: Keycode = Keycode(0x2B);
    pub const SPACE: Keycode = Keycode(0x2C);

    pub const CAPS_LOCK: Keycode = Keycode(0x39);
    pub const F1: Keycode = Keycode(0x3A);
    pub const F2: Keycode = Keycode(0x3B);
    pub const F3: Keycode = Keycode(0x3C);
    pub const F4: Keycode = Keycode(0x3D);
    pub const F5: Keycode = Keycode(0x3E);
    pub const F6: Keycode = Keycode(0x3F);
    pub const F7: Keycode = Keycode(0x40);
    pub const F8: Keycode = Keycode(0x41);
    pub const F9: Keycode = Keycode(0x42);
    pub const F10: Keycode = Keycode(0x43);
    pub const F11: Keycode = Keycode(0x44);
    pub const F12: Keycode = Keycode(0x45);

    pub const RIGHT_ARROW: Keycode = Keycode(0x4F);
    pub const LEFT_ARROW: Keycode = Keycode(0x50);
    pub const DOWN_ARROW: Keycode = Keycode(0x51);
    pub const UP_ARROW: Keycode = Keycode(0x52);

    // Standard US ANSI punctuation row usage IDs (HID Usage Tables §10,
    // same provenance as every other constant in this file).
    pub const MINUS: Keycode = Keycode(0x2D);
    pub const EQUAL: Keycode = Keycode(0x2E);
    pub const LEFT_BRACKET: Keycode = Keycode(0x2F);
    pub const RIGHT_BRACKET: Keycode = Keycode(0x30);
    pub const BACKSLASH: Keycode = Keycode(0x31);
    pub const SEMICOLON: Keycode = Keycode(0x33);
    pub const APOSTROPHE: Keycode = Keycode(0x34);
    pub const GRAVE: Keycode = Keycode(0x35);
    pub const COMMA: Keycode = Keycode(0x36);
    pub const PERIOD: Keycode = Keycode(0x37);
    pub const SLASH: Keycode = Keycode(0x38);

    // Standard navigation-cluster and system usage IDs.
    pub const PRINT_SCREEN: Keycode = Keycode(0x46);
    pub const SCROLL_LOCK: Keycode = Keycode(0x47);
    pub const PAUSE: Keycode = Keycode(0x48);
    pub const INSERT: Keycode = Keycode(0x49);
    pub const HOME: Keycode = Keycode(0x4A);
    pub const PAGE_UP: Keycode = Keycode(0x4B);
    pub const DELETE: Keycode = Keycode(0x4C);
    pub const END: Keycode = Keycode(0x4D);
    pub const PAGE_DOWN: Keycode = Keycode(0x4E);

    // Standard numeric-keypad cluster usage IDs.
    pub const NUM_LOCK: Keycode = Keycode(0x53);
    pub const KEYPAD_SLASH: Keycode = Keycode(0x54);
    pub const KEYPAD_ASTERISK: Keycode = Keycode(0x55);
    pub const KEYPAD_MINUS: Keycode = Keycode(0x56);
    pub const KEYPAD_PLUS: Keycode = Keycode(0x57);
    pub const KEYPAD_ENTER: Keycode = Keycode(0x58);
    pub const KEYPAD_1: Keycode = Keycode(0x59);
    pub const KEYPAD_2: Keycode = Keycode(0x5A);
    pub const KEYPAD_3: Keycode = Keycode(0x5B);
    pub const KEYPAD_4: Keycode = Keycode(0x5C);
    pub const KEYPAD_5: Keycode = Keycode(0x5D);
    pub const KEYPAD_6: Keycode = Keycode(0x5E);
    pub const KEYPAD_7: Keycode = Keycode(0x5F);
    pub const KEYPAD_8: Keycode = Keycode(0x60);
    pub const KEYPAD_9: Keycode = Keycode(0x61);
    pub const KEYPAD_0: Keycode = Keycode(0x62);
    pub const KEYPAD_PERIOD: Keycode = Keycode(0x63);

    /// "Menu"/"Application" key, and right Control's companion found on
    /// the far right of a full-size layout.
    pub const APPLICATION: Keycode = Keycode(0x65);

    /// `true` for the usage IDs that are modifier keys (left/right ctrl,
    /// shift, alt, GUI — 0xE0..=0xE7) rather than regular key-array
    /// entries. Modifier presses are folded into the report's modifier
    /// bitmask instead of occupying one of the six key-array slots.
    pub const fn is_modifier(self) -> bool {
        self.0 >= 0xE0 && self.0 <= 0xE7
    }

    /// For a modifier usage ID, the single bit it sets in the report's
    /// modifier byte (`docs/HARDWARE-SOFTWARE-MAP.md` §3.1, report ID 1:
    /// "modifier + 1 reserved + 6 keycodes", matching the standard HID
    /// boot keyboard report shape). Returns `0` for non-modifier codes.
    pub const fn modifier_bit(self) -> u8 {
        if self.is_modifier() {
            1 << (self.0 - 0xE0)
        } else {
            0
        }
    }

    pub const LEFT_CTRL: Keycode = Keycode(0xE0);
    pub const LEFT_SHIFT: Keycode = Keycode(0xE1);
    pub const LEFT_ALT: Keycode = Keycode(0xE2);
    pub const LEFT_GUI: Keycode = Keycode(0xE3);
    pub const RIGHT_CTRL: Keycode = Keycode(0xE4);
    pub const RIGHT_SHIFT: Keycode = Keycode(0xE5);
    pub const RIGHT_ALT: Keycode = Keycode(0xE6);
    pub const RIGHT_GUI: Keycode = Keycode(0xE7);
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn modifier_classification_matches_usage_range() {
        assert!(Keycode::LEFT_CTRL.is_modifier());
        assert!(Keycode::RIGHT_GUI.is_modifier());
        assert!(!Keycode::A.is_modifier());
        assert!(!Keycode::NONE.is_modifier());
    }

    #[test]
    fn modifier_bits_are_distinct_powers_of_two() {
        let mods = [
            Keycode::LEFT_CTRL,
            Keycode::LEFT_SHIFT,
            Keycode::LEFT_ALT,
            Keycode::LEFT_GUI,
            Keycode::RIGHT_CTRL,
            Keycode::RIGHT_SHIFT,
            Keycode::RIGHT_ALT,
            Keycode::RIGHT_GUI,
        ];
        let mut seen = 0u8;
        for m in mods {
            let bit = m.modifier_bit();
            assert_ne!(bit, 0);
            assert_eq!(seen & bit, 0, "modifier bits must not overlap");
            seen |= bit;
        }
        assert_eq!(seen, 0xFF);
    }

    #[test]
    fn non_modifier_has_zero_modifier_bit() {
        assert_eq!(Keycode::A.modifier_bit(), 0);
    }

    #[test]
    fn every_named_non_modifier_keycode_is_distinct() {
        // Catches a copy-paste typo in the punctuation/nav-cluster/
        // keypad usage IDs added alongside the full-size layout
        // fixture -- every named constant below must be a genuinely
        // distinct usage ID, none accidentally reused.
        let codes = [
            Keycode::A, Keycode::B, Keycode::C, Keycode::D, Keycode::E, Keycode::F, Keycode::G,
            Keycode::H, Keycode::I, Keycode::J, Keycode::K, Keycode::L, Keycode::M, Keycode::N,
            Keycode::O, Keycode::P, Keycode::Q, Keycode::R, Keycode::S, Keycode::T, Keycode::U,
            Keycode::V, Keycode::W, Keycode::X, Keycode::Y, Keycode::Z, Keycode::NUM_1,
            Keycode::NUM_2, Keycode::NUM_3, Keycode::NUM_4, Keycode::NUM_5, Keycode::NUM_6,
            Keycode::NUM_7, Keycode::NUM_8, Keycode::NUM_9, Keycode::NUM_0, Keycode::ENTER,
            Keycode::ESCAPE, Keycode::BACKSPACE, Keycode::TAB, Keycode::SPACE, Keycode::MINUS,
            Keycode::EQUAL, Keycode::LEFT_BRACKET, Keycode::RIGHT_BRACKET, Keycode::BACKSLASH,
            Keycode::SEMICOLON, Keycode::APOSTROPHE, Keycode::GRAVE, Keycode::COMMA,
            Keycode::PERIOD, Keycode::SLASH, Keycode::CAPS_LOCK, Keycode::F1, Keycode::F2,
            Keycode::F3, Keycode::F4, Keycode::F5, Keycode::F6, Keycode::F7, Keycode::F8,
            Keycode::F9, Keycode::F10, Keycode::F11, Keycode::F12, Keycode::PRINT_SCREEN,
            Keycode::SCROLL_LOCK, Keycode::PAUSE, Keycode::INSERT, Keycode::HOME,
            Keycode::PAGE_UP, Keycode::DELETE, Keycode::END, Keycode::PAGE_DOWN,
            Keycode::RIGHT_ARROW, Keycode::LEFT_ARROW, Keycode::DOWN_ARROW, Keycode::UP_ARROW,
            Keycode::NUM_LOCK, Keycode::KEYPAD_SLASH, Keycode::KEYPAD_ASTERISK,
            Keycode::KEYPAD_MINUS, Keycode::KEYPAD_PLUS, Keycode::KEYPAD_ENTER,
            Keycode::KEYPAD_1, Keycode::KEYPAD_2, Keycode::KEYPAD_3, Keycode::KEYPAD_4,
            Keycode::KEYPAD_5, Keycode::KEYPAD_6, Keycode::KEYPAD_7, Keycode::KEYPAD_8,
            Keycode::KEYPAD_9, Keycode::KEYPAD_0, Keycode::KEYPAD_PERIOD, Keycode::APPLICATION,
        ];
        for (i, a) in codes.iter().enumerate() {
            for b in &codes[i + 1..] {
                assert_ne!(a, b, "two named keycodes share usage ID 0x{:02x}", a.0);
            }
        }
    }
}
