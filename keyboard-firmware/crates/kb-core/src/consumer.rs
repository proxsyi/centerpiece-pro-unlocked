//! Consumer-control (media key) input-report encoding for the keyboard
//! MCU.
//!
//! The stock USB descriptor exposes report ID 2 with six 16-bit usage
//! slots (`docs/HARDWARE-SOFTWARE-MAP.md` §3.1). This module defines the
//! frame shape, a small set of commonly-used Consumer Page (0x0C) usage
//! IDs from the public USB HID Usage Tables specification, and how a set
//! of currently-pressed consumer usages becomes one report -- it performs
//! no USB I/O and selects no media bindings on its own (`keymap::Binding::
//! Consumer` does that; see `pipeline.rs`).
//!
//! Report-building policy: unlike the Keyboard/Keypad page, the Consumer
//! page's usage tables define no standard "phantom state"/rollover
//! signal for an array that overflows its slots. This module's original
//! (undocumented-upstream) policy is therefore to keep the first 6
//! distinct pressed usages encountered and silently drop the rest, rather
//! than inventing a non-standard error signal -- see
//! `more_than_six_distinct_consumer_usages_drops_the_overflow_silently`.

pub const CONSUMER_REPORT_ID: u8 = 2;
pub const CONSUMER_USAGE_SLOTS: usize = 6;
pub const CONSUMER_FRAME_LEN: usize = 1 + CONSUMER_USAGE_SLOTS * 2;

/// A handful of commonly-used Consumer Page (0x0C) usage IDs, from the
/// public USB HID Usage Tables specification -- not vendor-specific
/// values. Not an exhaustive list of the page; just the media-control
/// usages this firmware's keymap can bind a key to today.
pub mod usage {
    pub const SCAN_NEXT_TRACK: u16 = 0x00B5;
    pub const SCAN_PREVIOUS_TRACK: u16 = 0x00B6;
    pub const STOP: u16 = 0x00B7;
    pub const PLAY_PAUSE: u16 = 0x00CD;
    pub const MUTE: u16 = 0x00E2;
    pub const VOLUME_INCREMENT: u16 = 0x00E9;
    pub const VOLUME_DECREMENT: u16 = 0x00EA;
}

/// Values are already selected by the input layer; zero is an unused slot.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConsumerReport(pub [u16; CONSUMER_USAGE_SLOTS]);

impl ConsumerReport {
    pub const EMPTY: Self = Self([0; CONSUMER_USAGE_SLOTS]);

    /// Build a report from the set of currently-pressed consumer usage
    /// IDs. De-duplicates repeats (the same usage bound to more than one
    /// physical key), fills slots in encounter order, and silently drops
    /// anything past the 6th distinct usage -- see the module doc comment
    /// for why this intentionally does *not* mirror the keyboard page's
    /// `ERROR_ROLL_OVER` signal.
    pub fn build<I: IntoIterator<Item = u16>>(pressed: I) -> Self {
        let mut usages = [0u16; CONSUMER_USAGE_SLOTS];
        let mut count = 0usize;
        for usage in pressed {
            if usage == 0 {
                continue; // 0 is "no event"; never a real usage to report
            }
            if usages[..count].contains(&usage) {
                continue;
            }
            if count < usages.len() {
                usages[count] = usage;
                count += 1;
            }
        }
        Self(usages)
    }

    pub fn frame(self) -> [u8; CONSUMER_FRAME_LEN] {
        let mut bytes = [0; CONSUMER_FRAME_LEN];
        bytes[0] = CONSUMER_REPORT_ID;
        for (slot, usage) in bytes[1..].chunks_exact_mut(2).zip(self.0) {
            slot.copy_from_slice(&usage.to_le_bytes());
        }
        bytes
    }
}

/// Anything that can accept a complete, already-framed consumer-control
/// HID report. Mirrors `crate::hid::HidSink`'s shape for the keyboard
/// report, kept as its own trait because the frame length differs (13
/// bytes here vs. 9 for the boot keyboard report) and the two endpoints
/// are logically independent even when a real USB stack happens to
/// multiplex them over the same physical interface.
pub trait ConsumerSink {
    fn submit(&mut self, frame: &[u8; CONSUMER_FRAME_LEN]) -> bool;
}

/// Discards every frame -- what `kb-mcu`'s current placeholder `main()`
/// uses, since no real USB endpoint exists yet.
#[derive(Debug, Default, Clone, Copy)]
pub struct NullConsumerSink;

impl ConsumerSink for NullConsumerSink {
    fn submit(&mut self, _frame: &[u8; CONSUMER_FRAME_LEN]) -> bool {
        true
    }
}

/// Fixed-capacity, no-alloc recording sink for host tests (and a possible
/// future on-device debug log), mirroring `crate::hid::FixedHidSink`.
pub struct FixedConsumerSink<const CAP: usize> {
    frames: [[u8; CONSUMER_FRAME_LEN]; CAP],
    len: usize,
    next: usize,
}

impl<const CAP: usize> FixedConsumerSink<CAP> {
    pub const fn new() -> Self {
        Self {
            frames: [[0u8; CONSUMER_FRAME_LEN]; CAP],
            len: 0,
            next: 0,
        }
    }

    pub const fn len(&self) -> usize {
        self.len
    }

    pub const fn is_empty(&self) -> bool {
        self.len == 0
    }

    pub fn last(&self) -> Option<&[u8; CONSUMER_FRAME_LEN]> {
        if self.len == 0 {
            return None;
        }
        let idx = (self.next + CAP - 1) % CAP;
        Some(&self.frames[idx])
    }

    pub fn iter(&self) -> impl Iterator<Item = &[u8; CONSUMER_FRAME_LEN]> {
        let start = if self.len < CAP { 0 } else { self.next };
        (0..self.len).map(move |i| &self.frames[(start + i) % CAP])
    }
}

impl<const CAP: usize> Default for FixedConsumerSink<CAP> {
    fn default() -> Self {
        Self::new()
    }
}

impl<const CAP: usize> ConsumerSink for FixedConsumerSink<CAP> {
    fn submit(&mut self, frame: &[u8; CONSUMER_FRAME_LEN]) -> bool {
        if CAP == 0 {
            return false;
        }
        self.frames[self.next] = *frame;
        self.next = (self.next + 1) % CAP;
        if self.len < CAP {
            self.len += 1;
        }
        true
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn encodes_all_six_full_width_values_in_slot_order() {
        let frame = ConsumerReport([0x0001, 0, 0x0100, 0x1234, 0xabcd, 0x00ff]).frame();
        assert_eq!(
            frame,
            [2, 1, 0, 0, 0, 0, 1, 0x34, 0x12, 0xcd, 0xab, 0xff, 0]
        );
    }

    #[test]
    fn release_frame_keeps_consumer_report_id_and_clears_every_slot() {
        assert_eq!(
            ConsumerReport::EMPTY.frame(),
            [2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
        );
    }

    #[test]
    fn build_fills_slots_in_encounter_order_and_ignores_zero() {
        let report = ConsumerReport::build([0, usage::PLAY_PAUSE, usage::VOLUME_INCREMENT]);
        assert_eq!(
            report,
            ConsumerReport([usage::PLAY_PAUSE, usage::VOLUME_INCREMENT, 0, 0, 0, 0])
        );
    }

    #[test]
    fn build_deduplicates_a_usage_bound_to_more_than_one_key() {
        let report = ConsumerReport::build([usage::MUTE, usage::MUTE, usage::STOP]);
        assert_eq!(report, ConsumerReport([usage::MUTE, usage::STOP, 0, 0, 0, 0]));
    }

    #[test]
    fn more_than_six_distinct_consumer_usages_drops_the_overflow_silently() {
        // Seven distinct usages; the Consumer page has no standard
        // rollover signal, so the 7th (and only the 7th) must simply not
        // appear -- not an all-slots error pattern like the keyboard
        // page's ERROR_ROLL_OVER.
        let report = ConsumerReport::build([
            0x0001, 0x0002, 0x0003, 0x0004, 0x0005, 0x0006, 0x0007,
        ]);
        assert_eq!(
            report,
            ConsumerReport([0x0001, 0x0002, 0x0003, 0x0004, 0x0005, 0x0006])
        );
    }

    #[test]
    fn null_consumer_sink_always_accepts() {
        let mut sink = NullConsumerSink;
        let frame = [0u8; CONSUMER_FRAME_LEN];
        assert!(sink.submit(&frame));
    }

    #[test]
    fn fixed_consumer_sink_records_and_evicts_like_the_keyboard_sink() {
        let mut sink: FixedConsumerSink<2> = FixedConsumerSink::new();
        assert!(sink.is_empty());
        for i in 0..3u8 {
            let mut frame = [0u8; CONSUMER_FRAME_LEN];
            frame[1] = i;
            sink.submit(&frame);
        }
        assert_eq!(sink.len(), 2);
        let firsts: [u8; 2] = core::array::from_fn(|i| sink.iter().nth(i).map(|f| f[1]).unwrap());
        assert_eq!(firsts, [1, 2]);
    }

    #[test]
    fn zero_capacity_consumer_sink_rejects_every_submission() {
        let mut sink: FixedConsumerSink<0> = FixedConsumerSink::new();
        assert!(!sink.submit(&[0u8; CONSUMER_FRAME_LEN]));
    }
}
