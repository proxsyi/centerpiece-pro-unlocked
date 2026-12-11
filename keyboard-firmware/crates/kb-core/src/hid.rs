//! Mock USB HID report framing.
//!
//! Wraps a keyboard report's body with the leading Report ID byte the
//! USB HID transport layer prepends when a device's report descriptor
//! declares multiple Report IDs -- which this device does
//! (`crate::descriptor`: six declared report IDs). `KEYBOARD_REPORT_ID`
//! is the one live-confirmed, publicly documented number this module
//! uses; everything else here (the `HidSink` trait, change-detection,
//! the mock sinks) is original and has no real USB peripheral/endpoint
//! code behind it yet -- see `BUILD-LOG.md` module 4 and `kb-mcu`'s
//! `main.rs` for what's still a placeholder versus board-connected.
//!
//! **Two keyboard framing functions exist on purpose.**
//! [`frame_boot_keyboard_report`] frames the generic, extremely common
//! USB HID boot-protocol shape ([`crate::BootKeyboardReport`]) -- this
//! was an unverified assumption about report ID 1, made before the
//! device's own descriptor had been decoded byte-by-byte.
//! [`frame_nkro_keyboard_report`] frames the shape [`crate::descriptor`]
//! later proved report ID 1 *actually* is: a 104-bit keyboard-usage
//! bitmap (true N-key rollover), not a 6-key array. See `BUILD-LOG.md`
//! module 10 for the full story and `BUILD-LOG.md`'s dependency-order
//! list for migrating `pipeline::Matrix` to use the correct one.
//!
//! `KEYBOARD_FRAME_LEN`/`frame_boot_keyboard_report` are **not** deleted
//! by this correction -- the boot-protocol shape is still a real,
//! generically useful one (and still what `pipeline::Matrix` emits as of
//! this module), just not a match for this device's real report ID 1.

use crate::nkro::NkroKeyboardReport;
use crate::report::BootKeyboardReport;

/// Report ID for the boot-protocol keyboard input report, live-confirmed
/// against the device's own HID report descriptor.
pub const KEYBOARD_REPORT_ID: u8 = 1;

/// Report ID byte + 8-byte boot keyboard report body = 9 bytes total.
pub const KEYBOARD_FRAME_LEN: usize = 9;

/// Frame a [`BootKeyboardReport`] as the exact bytes a real USB HID
/// interrupt-IN transfer would carry: `[report_id, modifier, reserved,
/// key0..key5]`.
pub fn frame_boot_keyboard_report(report: &BootKeyboardReport) -> [u8; KEYBOARD_FRAME_LEN] {
    let body = report.as_bytes();
    let mut frame = [0u8; KEYBOARD_FRAME_LEN];
    frame[0] = KEYBOARD_REPORT_ID;
    frame[1..].copy_from_slice(&body);
    frame
}

/// Report ID byte + 15-byte NKRO body (1 modifier + 1 reserved + 13-byte
/// bitmap) = 16 bytes total -- the verified real shape of report ID 1,
/// decoded from the device's own descriptor (`crate::descriptor`).
pub const NKRO_FRAME_LEN: usize = 16;

/// Frame an [`NkroKeyboardReport`] as the exact bytes a real USB HID
/// interrupt-IN transfer would carry for report ID 1 on this device:
/// `[report_id, modifier, reserved, bitmap[0..13]]`.
pub fn frame_nkro_keyboard_report(report: &NkroKeyboardReport) -> [u8; NKRO_FRAME_LEN] {
    let body = report.as_bytes();
    let mut frame = [0u8; NKRO_FRAME_LEN];
    frame[0] = KEYBOARD_REPORT_ID;
    frame[1..].copy_from_slice(&body);
    frame
}

/// Anything that can accept a complete, already-framed HID report. The
/// real implementation (not yet written -- device bring-up is deferred)
/// will submit `frame` to a USB HID interrupt-IN endpoint. Host tests and
/// `kb-mcu`'s current placeholder `main()` use the mock sinks below
/// instead.
pub trait HidSink {
    /// Submit one complete frame. Returns `true` if accepted. A mock sink
    /// in a host test can always return `true`; a real one might return
    /// `false` on e.g. a full endpoint buffer -- callers should not
    /// assume delivery without checking the return value.
    fn submit(&mut self, frame: &[u8; KEYBOARD_FRAME_LEN]) -> bool;
}

/// Discards every frame. Used by `kb-mcu`'s current `main()`, which has
/// no real USB endpoint to submit to yet, so that calling the framing +
/// submission code path can still be exercised (and verified present in
/// the cross-build, per the `black_box` lesson in `BUILD-LOG.md` module
/// 2) without implying any real hardware I/O happens.
#[derive(Debug, Default, Clone, Copy)]
pub struct NullSink;

impl HidSink for NullSink {
    fn submit(&mut self, _frame: &[u8; KEYBOARD_FRAME_LEN]) -> bool {
        true
    }
}

/// Fixed-capacity, no-alloc recording sink: keeps the most recent `CAP`
/// frames submitted to it (oldest dropped once full). Useful for a
/// future on-device debug ring buffer as well as host tests that don't
/// want to pull in `std::vec::Vec` just to assert on submitted frames.
pub struct FixedHidSink<const CAP: usize> {
    frames: [[u8; KEYBOARD_FRAME_LEN]; CAP],
    len: usize,
    next: usize,
}

impl<const CAP: usize> FixedHidSink<CAP> {
    pub const fn new() -> Self {
        Self {
            frames: [[0u8; KEYBOARD_FRAME_LEN]; CAP],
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

    /// The most recently submitted frame, if any.
    pub fn last(&self) -> Option<&[u8; KEYBOARD_FRAME_LEN]> {
        if self.len == 0 {
            return None;
        }
        let idx = (self.next + CAP - 1) % CAP;
        Some(&self.frames[idx])
    }

    /// All recorded frames, oldest first. For `len < CAP` this is simply
    /// the first `len` slots; once full, it's the ring reordered from
    /// `next` (the oldest surviving slot).
    pub fn iter(&self) -> impl Iterator<Item = &[u8; KEYBOARD_FRAME_LEN]> {
        let start = if self.len < CAP { 0 } else { self.next };
        (0..self.len).map(move |i| &self.frames[(start + i) % CAP])
    }
}

impl<const CAP: usize> Default for FixedHidSink<CAP> {
    fn default() -> Self {
        Self::new()
    }
}

impl<const CAP: usize> HidSink for FixedHidSink<CAP> {
    fn submit(&mut self, frame: &[u8; KEYBOARD_FRAME_LEN]) -> bool {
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

/// Anything that can accept a complete, already-framed NKRO keyboard
/// report (report ID 1's verified real shape). Mirrors [`HidSink`]
/// exactly, just fixed to [`NKRO_FRAME_LEN`] instead of
/// [`KEYBOARD_FRAME_LEN`] -- this is the trait `pipeline::Matrix`
/// actually submits its keyboard report through as of `BUILD-LOG.md`
/// module 12; `HidSink` stays as the separate, correctly-implemented
/// generic boot-protocol trait it always was.
pub trait NkroSink {
    /// Submit one complete frame. Returns `true` if accepted -- see
    /// [`HidSink::submit`]'s doc comment; the same caller contract
    /// applies here.
    fn submit(&mut self, frame: &[u8; NKRO_FRAME_LEN]) -> bool;
}

/// Discards every frame. The NKRO counterpart to [`NullSink`].
#[derive(Debug, Default, Clone, Copy)]
pub struct NullNkroSink;

impl NkroSink for NullNkroSink {
    fn submit(&mut self, _frame: &[u8; NKRO_FRAME_LEN]) -> bool {
        true
    }
}

/// Fixed-capacity, no-alloc recording sink for NKRO frames. The NKRO
/// counterpart to [`FixedHidSink`] -- same ring-buffer-on-overflow
/// semantics, just sized for [`NKRO_FRAME_LEN`]-byte frames.
pub struct FixedNkroSink<const CAP: usize> {
    frames: [[u8; NKRO_FRAME_LEN]; CAP],
    len: usize,
    next: usize,
}

impl<const CAP: usize> FixedNkroSink<CAP> {
    pub const fn new() -> Self {
        Self {
            frames: [[0u8; NKRO_FRAME_LEN]; CAP],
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

    /// The most recently submitted frame, if any.
    pub fn last(&self) -> Option<&[u8; NKRO_FRAME_LEN]> {
        if self.len == 0 {
            return None;
        }
        let idx = (self.next + CAP - 1) % CAP;
        Some(&self.frames[idx])
    }

    /// All recorded frames, oldest first.
    pub fn iter(&self) -> impl Iterator<Item = &[u8; NKRO_FRAME_LEN]> {
        let start = if self.len < CAP { 0 } else { self.next };
        (0..self.len).map(move |i| &self.frames[(start + i) % CAP])
    }
}

impl<const CAP: usize> Default for FixedNkroSink<CAP> {
    fn default() -> Self {
        Self::new()
    }
}

impl<const CAP: usize> NkroSink for FixedNkroSink<CAP> {
    fn submit(&mut self, frame: &[u8; NKRO_FRAME_LEN]) -> bool {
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
    use crate::keycode::Keycode;

    #[test]
    fn frame_layout_prepends_report_id_to_exact_report_bytes() {
        let report = BootKeyboardReport::build([Keycode::LEFT_SHIFT, Keycode::A]);
        let frame = frame_boot_keyboard_report(&report);
        assert_eq!(frame[0], KEYBOARD_REPORT_ID);
        assert_eq!(&frame[1..], &report.as_bytes());
        assert_eq!(frame.len(), KEYBOARD_FRAME_LEN);
    }

    #[test]
    fn empty_report_frames_to_report_id_followed_by_all_zero() {
        let frame = frame_boot_keyboard_report(&BootKeyboardReport::EMPTY);
        assert_eq!(frame, [KEYBOARD_REPORT_ID, 0, 0, 0, 0, 0, 0, 0, 0]);
    }

    #[test]
    fn null_sink_always_accepts() {
        let mut sink = NullSink;
        let frame = [0u8; KEYBOARD_FRAME_LEN];
        assert!(sink.submit(&frame));
        assert!(sink.submit(&frame));
    }

    #[test]
    fn fixed_sink_records_submitted_frames_in_order() {
        let mut sink: FixedHidSink<4> = FixedHidSink::new();
        assert!(sink.is_empty());

        let mut frame = [0u8; KEYBOARD_FRAME_LEN];
        for i in 0..3u8 {
            frame[1] = i; // vary the modifier byte so frames are distinct
            sink.submit(&frame);
        }

        assert_eq!(sink.len(), 3);
        let modifiers: [u8; 3] = core::array::from_fn(|i| {
            sink.iter().nth(i).map(|f| f[1]).unwrap()
        });
        assert_eq!(modifiers, [0, 1, 2]);
        assert_eq!(sink.last().unwrap()[1], 2);
    }

    #[test]
    fn fixed_sink_drops_oldest_once_full() {
        let mut sink: FixedHidSink<2> = FixedHidSink::new();
        let mut frame = [0u8; KEYBOARD_FRAME_LEN];
        for i in 0..4u8 {
            frame[1] = i;
            sink.submit(&frame);
        }
        assert_eq!(sink.len(), 2);
        let modifiers: [u8; 2] = core::array::from_fn(|i| {
            sink.iter().nth(i).map(|f| f[1]).unwrap()
        });
        // Only the last 2 of [0,1,2,3] survive: [2, 3].
        assert_eq!(modifiers, [2, 3]);
        assert_eq!(sink.last().unwrap()[1], 3);
    }

    #[test]
    fn zero_capacity_sink_rejects_every_submission() {
        let mut sink: FixedHidSink<0> = FixedHidSink::new();
        let frame = [0u8; KEYBOARD_FRAME_LEN];
        assert!(!sink.submit(&frame));
        assert_eq!(sink.len(), 0);
    }

    #[test]
    fn nkro_frame_layout_prepends_report_id_to_exact_report_bytes() {
        use crate::nkro::NkroKeyboardReport;
        let report = NkroKeyboardReport::build([Keycode::LEFT_SHIFT, Keycode::A]);
        let frame = frame_nkro_keyboard_report(&report);
        assert_eq!(frame[0], KEYBOARD_REPORT_ID);
        assert_eq!(&frame[1..], &report.as_bytes());
        assert_eq!(frame.len(), NKRO_FRAME_LEN);
    }

    #[test]
    fn nkro_null_sink_always_accepts() {
        let mut sink = NullNkroSink;
        let frame = [0u8; NKRO_FRAME_LEN];
        assert!(sink.submit(&frame));
        assert!(sink.submit(&frame));
    }

    #[test]
    fn nkro_fixed_sink_drops_oldest_once_full() {
        let mut sink: FixedNkroSink<2> = FixedNkroSink::new();
        let mut frame = [0u8; NKRO_FRAME_LEN];
        for i in 0..4u8 {
            frame[1] = i;
            sink.submit(&frame);
        }
        assert_eq!(sink.len(), 2);
        let modifiers: [u8; 2] = core::array::from_fn(|i| {
            sink.iter().nth(i).map(|f| f[1]).unwrap()
        });
        assert_eq!(modifiers, [2, 3]);
        assert_eq!(sink.last().unwrap()[1], 3);
    }

    #[test]
    fn nkro_zero_capacity_sink_rejects_every_submission() {
        let mut sink: FixedNkroSink<0> = FixedNkroSink::new();
        let frame = [0u8; NKRO_FRAME_LEN];
        assert!(!sink.submit(&frame));
        assert_eq!(sink.len(), 0);
    }
}
