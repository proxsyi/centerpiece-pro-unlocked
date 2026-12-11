//! The verified NKRO (N-key rollover) keyboard report shape for report
//! ID 1, decoded byte-by-byte from the device's own live HID report
//! descriptor (see `crate::descriptor` and `BUILD-LOG.md` module 10).
//!
//! Report ID 1 is **not** the standard 6-key boot-protocol array
//! `crate::report::BootKeyboardReport` implements -- it is 1 modifier
//! byte (usages `0xE0..=0xE7`) + 1 reserved byte + a 104-bit array item
//! (`Report Size` 1, `Report Count` 104, `Usage Minimum` 0, `Usage
//! Maximum` 103): one bit per keyboard-page usage ID `0..=103`, true
//! N-key rollover. This module is the corrected report type for that
//! verified shape; `BootKeyboardReport` remains a correctly-implemented
//! *generic* boot-protocol type, just not what this device's report ID
//! 1 actually is.
//!
//! A keycode outside `0..=103` (e.g. any Consumer/vendor-page usage,
//! which never belongs in this report anyway, or the rarer extended
//! keyboard-page usages like Keypad Equal Sign and beyond) simply cannot
//! be represented in this bitmap -- there is no rollover/error signal
//! for it the way the boot array has `ERROR_ROLL_OVER`, because a
//! bitmap has no concept of "too many pressed to fit." `build` silently
//! drops any such keycode rather than inventing a signal the real
//! descriptor doesn't declare.

use crate::keycode::Keycode;

/// Highest keyboard-page usage ID this report's bitmap can represent
/// (inclusive), per the live descriptor's `Usage Maximum` for this item.
pub const MAX_REPRESENTABLE_USAGE: u8 = 103;
/// Number of bitmap bytes: 104 bits / 8.
pub const BITMAP_LEN: usize = 13;

/// The verified 15-byte report ID 1 body: `[modifier, reserved,
/// bitmap[0..13]]`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct NkroKeyboardReport {
    pub modifier: u8,
    reserved: u8,
    bitmap: [u8; BITMAP_LEN],
}

impl NkroKeyboardReport {
    pub const EMPTY: Self = Self {
        modifier: 0,
        reserved: 0,
        bitmap: [0; BITMAP_LEN],
    };

    pub const fn as_bytes(&self) -> [u8; 2 + BITMAP_LEN] {
        let mut out = [0u8; 2 + BITMAP_LEN];
        out[0] = self.modifier;
        out[1] = self.reserved;
        let mut i = 0;
        while i < BITMAP_LEN {
            out[2 + i] = self.bitmap[i];
            i += 1;
        }
        out
    }

    /// Whether `code`'s bit is currently set. Always `false` for a
    /// modifier code (those live in `modifier`, not the bitmap) and for
    /// any code `> MAX_REPRESENTABLE_USAGE`.
    pub const fn is_pressed(&self, code: Keycode) -> bool {
        if code.0 > MAX_REPRESENTABLE_USAGE {
            return false;
        }
        let byte = (code.0 / 8) as usize;
        let bit = code.0 % 8;
        (self.bitmap[byte] >> bit) & 1 != 0
    }

    /// Build a report from the set of currently-pressed keycodes.
    /// Modifier keycodes set their bit in `modifier` (same scheme as
    /// `BootKeyboardReport`); `Keycode::NONE` ("no event") and repeats
    /// are no-ops; every other non-modifier keycode `<=
    /// MAX_REPRESENTABLE_USAGE` sets its bit in the bitmap. Anything
    /// else (a code `> MAX_REPRESENTABLE_USAGE`) is silently dropped --
    /// see the module doc comment for why no error signal exists for
    /// that case in this report shape.
    pub fn build<I: IntoIterator<Item = Keycode>>(pressed: I) -> Self {
        let mut report = Self::EMPTY;
        for code in pressed {
            if code.is_modifier() {
                report.modifier |= code.modifier_bit();
                continue;
            }
            if code == Keycode::NONE {
                continue; // usage 0 is "no event"; never a real bit to set
            }
            if code.0 > MAX_REPRESENTABLE_USAGE {
                continue;
            }
            let byte = (code.0 / 8) as usize;
            let bit = code.0 % 8;
            report.bitmap[byte] |= 1 << bit;
        }
        report
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn empty_report_is_all_zero() {
        assert_eq!(NkroKeyboardReport::EMPTY.as_bytes(), [0u8; 15]);
    }

    #[test]
    fn single_non_modifier_key_sets_exactly_one_bitmap_bit() {
        let report = NkroKeyboardReport::build([Keycode::A]); // 0x04
        assert!(report.is_pressed(Keycode::A));
        assert!(!report.is_pressed(Keycode::B));
        assert_eq!(report.modifier, 0);
        // Keycode::A.0 == 4, so bit 4 of byte 0 is set, nothing else.
        assert_eq!(report.as_bytes(), {
            let mut b = [0u8; 15];
            b[2] = 0b0001_0000; // bit 4
            b
        });
    }

    #[test]
    fn modifier_key_sets_the_modifier_byte_not_a_bitmap_bit() {
        let report = NkroKeyboardReport::build([Keycode::LEFT_SHIFT]);
        assert_eq!(report.modifier, Keycode::LEFT_SHIFT.modifier_bit());
        assert!(!report.is_pressed(Keycode::LEFT_SHIFT), "modifiers are never bitmap bits");
        assert_eq!(&report.as_bytes()[2..], &[0u8; 13]);
    }

    #[test]
    fn many_simultaneous_keys_all_set_independently_true_nkro() {
        // Seven simultaneous non-modifier keys -- more than a 6-key
        // boot array could ever hold without rolling over -- must all
        // read back as pressed, no rollover concept exists here.
        let codes = [
            Keycode::A,
            Keycode::B,
            Keycode::C,
            Keycode::D,
            Keycode::E,
            Keycode::F,
            Keycode::G,
        ];
        let report = NkroKeyboardReport::build(codes);
        for code in codes {
            assert!(report.is_pressed(code), "{code:?} must be pressed");
        }
        assert!(!report.is_pressed(Keycode::H));
    }

    #[test]
    fn modifier_and_bitmap_keys_combine_independently() {
        let report = NkroKeyboardReport::build([Keycode::LEFT_CTRL, Keycode::LEFT_SHIFT, Keycode::A]);
        assert_eq!(
            report.modifier,
            Keycode::LEFT_CTRL.modifier_bit() | Keycode::LEFT_SHIFT.modifier_bit()
        );
        assert!(report.is_pressed(Keycode::A));
    }

    #[test]
    fn code_above_max_representable_usage_is_silently_dropped_not_erroring() {
        let out_of_range = Keycode(MAX_REPRESENTABLE_USAGE + 1);
        let report = NkroKeyboardReport::build([Keycode::A, out_of_range]);
        assert!(report.is_pressed(Keycode::A), "the representable key must still land");
        assert!(!report.is_pressed(out_of_range), "always false for an out-of-range query");
        // And it must not have corrupted any other bit either.
        assert_eq!(report, NkroKeyboardReport::build([Keycode::A]));
    }

    #[test]
    fn none_keycode_is_a_no_op() {
        let report = NkroKeyboardReport::build([Keycode::NONE, Keycode::A, Keycode::NONE]);
        assert_eq!(report, NkroKeyboardReport::build([Keycode::A]));
    }

    #[test]
    fn none_keycode_alone_never_sets_bitmap_bit_zero() {
        // Caught bug: Keycode::NONE.0 == 0, which is a representable
        // bitmap index (byte 0, bit 0) unless explicitly excluded --
        // the first draft of `build` set that bit for every NONE
        // passed through, which is wrong: usage 0 is "no event" and
        // must never read as pressed.
        let report = NkroKeyboardReport::build([Keycode::NONE]);
        assert_eq!(report, NkroKeyboardReport::EMPTY);
    }

    #[test]
    fn repeating_the_same_key_does_not_change_the_result() {
        let once = NkroKeyboardReport::build([Keycode::A]);
        let twice = NkroKeyboardReport::build([Keycode::A, Keycode::A]);
        assert_eq!(once, twice);
    }

    #[test]
    fn highest_representable_usage_sets_the_last_bitmap_bit() {
        let code = Keycode(MAX_REPRESENTABLE_USAGE);
        let report = NkroKeyboardReport::build([code]);
        assert!(report.is_pressed(code));
        // usage 103 = byte 12 (103/8=12), bit 7 (103%8=7) -> the very
        // last bit of the 13-byte bitmap.
        assert_eq!(report.as_bytes()[2 + 12], 0b1000_0000);
    }
}
