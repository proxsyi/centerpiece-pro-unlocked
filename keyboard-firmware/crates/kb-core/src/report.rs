//! Standard USB HID boot-protocol keyboard report.
//!
//! Shape live-confirmed against the device's own HID report descriptor
//! (`docs/HARDWARE-SOFTWARE-MAP.md` §3.1, report ID 1: "modifier + 1
//! reserved + 6 keycodes") and matching the public USB HID boot keyboard
//! report format used by effectively every USB keyboard. 8 bytes total:
//! `[modifier, reserved(0), key0..key5]`.

use crate::keycode::Keycode;

/// The 8-byte boot-protocol keyboard report.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct BootKeyboardReport {
    pub modifier: u8,
    reserved: u8,
    pub keys: [u8; 6],
}

impl BootKeyboardReport {
    pub const EMPTY: BootKeyboardReport = BootKeyboardReport {
        modifier: 0,
        reserved: 0,
        keys: [0; 6],
    };

    pub const fn as_bytes(&self) -> [u8; 8] {
        [
            self.modifier,
            self.reserved,
            self.keys[0],
            self.keys[1],
            self.keys[2],
            self.keys[3],
            self.keys[4],
            self.keys[5],
        ]
    }

    /// Build a report from the set of currently-pressed keycodes.
    ///
    /// Modifier keycodes are folded into [`BootKeyboardReport::modifier`]
    /// and never occupy a key-array slot. Non-modifier keycodes fill the
    /// 6-key array in the order they're encountered, de-duplicated in case
    /// the same keycode is bound to more than one physical key.
    ///
    /// If more than 6 distinct non-modifier keys are pressed simultaneously
    /// (the boot protocol's key array is fixed at 6 slots), per the USB HID
    /// Usage Tables specification the correct boot-protocol behavior is to
    /// report *every* key-array slot as `ERROR_ROLL_OVER` (`0x01`) rather
    /// than silently drop or truncate the overflow -- that is the
    /// documented "phantom state" signal telling the host the report
    /// cannot represent what's actually pressed. This never happens on the
    /// iterator's first 6 entries alone; it is driven by whether a 7th
    /// distinct non-modifier keycode shows up at all.
    pub fn build<I: IntoIterator<Item = Keycode>>(pressed: I) -> Self {
        let mut modifier = 0u8;
        let mut keys = [0u8; 6];
        let mut count = 0usize;
        let mut overflowed = false;

        for code in pressed {
            if code.is_modifier() {
                modifier |= code.modifier_bit();
                continue;
            }
            if code == Keycode::NONE {
                continue;
            }
            if keys[..count].contains(&code.0) {
                continue; // de-dup an already-recorded key
            }
            if count < keys.len() {
                keys[count] = code.0;
                count += 1;
            } else {
                overflowed = true;
            }
        }

        if overflowed {
            keys = [Keycode::ERROR_ROLL_OVER.0; 6];
        }

        BootKeyboardReport {
            modifier,
            reserved: 0,
            keys,
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn empty_report_is_all_zero() {
        assert_eq!(BootKeyboardReport::EMPTY.as_bytes(), [0u8; 8]);
    }

    #[test]
    fn single_key_occupies_first_slot() {
        let report = BootKeyboardReport::build([Keycode::A]);
        assert_eq!(report.as_bytes(), [0, 0, Keycode::A.0, 0, 0, 0, 0, 0]);
    }

    #[test]
    fn modifier_sets_byte_and_does_not_consume_a_key_slot() {
        let report = BootKeyboardReport::build([Keycode::LEFT_SHIFT, Keycode::A]);
        assert_eq!(report.modifier, Keycode::LEFT_SHIFT.modifier_bit());
        assert_eq!(report.keys, [Keycode::A.0, 0, 0, 0, 0, 0]);
    }

    #[test]
    fn multiple_modifiers_combine_via_bitwise_or() {
        let report =
            BootKeyboardReport::build([Keycode::LEFT_SHIFT, Keycode::LEFT_CTRL, Keycode::C]);
        assert_eq!(
            report.modifier,
            Keycode::LEFT_SHIFT.modifier_bit() | Keycode::LEFT_CTRL.modifier_bit()
        );
    }

    #[test]
    fn six_simultaneous_keys_all_fit() {
        let codes = [
            Keycode::A,
            Keycode::B,
            Keycode::C,
            Keycode::D,
            Keycode::E,
            Keycode::F,
        ];
        let report = BootKeyboardReport::build(codes);
        assert_eq!(
            report.keys,
            [
                Keycode::A.0,
                Keycode::B.0,
                Keycode::C.0,
                Keycode::D.0,
                Keycode::E.0,
                Keycode::F.0,
            ]
        );
    }

    #[test]
    fn seventh_simultaneous_key_triggers_rollover_signal() {
        let codes = [
            Keycode::A,
            Keycode::B,
            Keycode::C,
            Keycode::D,
            Keycode::E,
            Keycode::F,
            Keycode::G,
        ];
        let report = BootKeyboardReport::build(codes);
        assert_eq!(report.keys, [Keycode::ERROR_ROLL_OVER.0; 6]);
    }

    #[test]
    fn duplicate_keycode_is_not_double_counted_toward_rollover() {
        // The same physical binding reported twice (e.g. two keys bound to
        // the same code) must not spuriously trigger rollover.
        let codes = [
            Keycode::A,
            Keycode::A,
            Keycode::B,
            Keycode::C,
            Keycode::D,
            Keycode::E,
            Keycode::F,
        ];
        let report = BootKeyboardReport::build(codes);
        assert_ne!(report.keys, [Keycode::ERROR_ROLL_OVER.0; 6]);
        assert_eq!(
            report.keys,
            [
                Keycode::A.0,
                Keycode::B.0,
                Keycode::C.0,
                Keycode::D.0,
                Keycode::E.0,
                Keycode::F.0,
            ]
        );
    }

    #[test]
    fn none_keycode_is_ignored() {
        let report = BootKeyboardReport::build([Keycode::NONE, Keycode::A, Keycode::NONE]);
        assert_eq!(report.keys[0], Keycode::A.0);
        assert_eq!(report.keys[1], 0);
    }
}
