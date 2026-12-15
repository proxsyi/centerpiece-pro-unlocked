//! Evidence-backed ADC acquisition boundary: the `ScanSource` seam
//! between real (or simulated) analog-to-digital conversion hardware
//! and `kb-core`'s calibration/actuation/layer pipeline.
//!
//! This module is deliberately board-neutral and fully host-testable:
//! the actual register-level trigger/poll/read sequence is abstracted
//! behind [`AdcChannelReader`], a trait `kb-mcu` implements with real
//! MMIO. Everything here is pure logic over that trait.
//!
//! **Why this exists, and what it explicitly does *not* claim:**
//! Round 296/297 (see `research/source-captures/keyboard-candidate-
//! sctimer-pinmux-package-pin-identification-round296-2026-12-14.md`)
//! confirmed four physical MCU pins wired to `SCT0_OUTn` *PWM output*
//! channels. They did **not** identify which physical pins feed the
//! LPADC's *input* channels, nor which logical key index corresponds
//! to which ADC channel number. Guessing either would mean reporting
//! fabricated key presses on real hardware. [`ChannelAssignment`]
//! makes that gap a first-class, type-level fact instead of an
//! implicit assumption: every key index starts [`ChannelAssignment::
//! Unconfirmed`], and [`AdcScanSource::read_frame`] fails closed --
//! returning [`ScanError::UnconfirmedChannel`] for the *whole* frame,
//! never a partial one -- the instant it finds even one unconfirmed
//! slot, before touching [`AdcChannelReader`] at all. A real channel
//! assignment can only ever come from an explicit, reviewed
//! [`ChannelAssignment::Confirmed`] value a caller constructs --
//! there is no code path that invents one.

use crate::scan::ScanSource;

/// Whether a given key index's physical ADC channel has been
/// confirmed by real evidence (schematic, continuity trace, or
/// equivalent), or is still an open question.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ChannelAssignment {
    /// No confirmed hardware fact ties this key index to any LPADC
    /// channel yet. [`AdcScanSource`] never calls
    /// [`AdcChannelReader`] for a slot in this state.
    Unconfirmed,
    /// This key index reads LPADC hardware channel `0`.
    Confirmed(u8),
}

/// Why an [`AdcScanSource`] frame acquisition failed.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ScanError<E> {
    /// `key_index` has no [`ChannelAssignment::Confirmed`] value.
    /// The whole frame is rejected -- no partial/mixed frame is ever
    /// produced, matching [`ScanSource`]'s documented contract.
    UnconfirmedChannel { key_index: usize },
    /// The underlying [`AdcChannelReader`] reported an error for
    /// `key_index`'s hardware channel (conversion timeout, LPADC
    /// fault flag, etc.).
    ReaderError { key_index: usize, error: E },
}

/// The one real-I/O seam this module needs: trigger a single-channel
/// LPADC conversion and return its result. `kb-mcu` is the only crate
/// that implements this with actual MMIO; every type in this module
/// is generic over it so the acquisition/error-handling logic itself
/// stays host-testable with a mock.
pub trait AdcChannelReader {
    type Error;

    /// Triggers a conversion on hardware channel `channel` and
    /// returns its raw result. Must not return `Ok` from a stale or
    /// partially-settled conversion.
    fn read_channel(&mut self, channel: u8) -> Result<u16, Self::Error>;
}

/// A [`ScanSource`] backed by [`AdcChannelReader`], gated per key
/// index by [`ChannelAssignment`]. See the module doc for the
/// fail-closed contract this exists to enforce.
pub struct AdcScanSource<R: AdcChannelReader, const N: usize> {
    reader: R,
    assignments: [ChannelAssignment; N],
}

impl<R: AdcChannelReader, const N: usize> AdcScanSource<R, N> {
    pub const fn new(reader: R, assignments: [ChannelAssignment; N]) -> Self {
        Self {
            reader,
            assignments,
        }
    }

    /// Replaces one key index's assignment. Returns the previous
    /// value. This is the *only* way a slot ever becomes
    /// [`ChannelAssignment::Confirmed`] -- there is no inference,
    /// default, or fallback path that produces one.
    pub fn set_assignment(&mut self, key_index: usize, assignment: ChannelAssignment) -> ChannelAssignment {
        core::mem::replace(&mut self.assignments[key_index], assignment)
    }

    pub fn assignment(&self, key_index: usize) -> ChannelAssignment {
        self.assignments[key_index]
    }
}

impl<R: AdcChannelReader, const N: usize> ScanSource<N> for AdcScanSource<R, N> {
    type Error = ScanError<R::Error>;

    fn read_frame(&mut self) -> Result<[u16; N], Self::Error> {
        // Fail closed *before* touching the reader at all: if any key
        // index is unconfirmed, reject the whole frame first. This
        // guarantees no hardware trigger ever fires for a key whose
        // channel isn't confirmed, even transiently.
        for (key_index, assignment) in self.assignments.iter().enumerate() {
            if matches!(assignment, ChannelAssignment::Unconfirmed) {
                return Err(ScanError::UnconfirmedChannel { key_index });
            }
        }

        let mut samples = [0u16; N];
        for (key_index, assignment) in self.assignments.iter().enumerate() {
            let ChannelAssignment::Confirmed(channel) = assignment else {
                unreachable!("checked above: every assignment is Confirmed at this point");
            };
            samples[key_index] = self
                .reader
                .read_channel(*channel)
                .map_err(|error| ScanError::ReaderError { key_index, error })?;
        }
        Ok(samples)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[derive(Debug, Clone, Copy, PartialEq, Eq)]
    struct ReaderFault;

    /// A reader that returns a fixed, deterministic value per channel
    /// number, or a scripted fault for one specific channel -- enough
    /// to exercise both the happy path and error propagation without
    /// any real hardware.
    struct FixedReader {
        fault_on_channel: Option<u8>,
        calls: std::vec::Vec<u8>,
    }

    impl FixedReader {
        fn new() -> Self {
            Self {
                fault_on_channel: None,
                calls: std::vec::Vec::new(),
            }
        }

        fn faulting(channel: u8) -> Self {
            Self {
                fault_on_channel: Some(channel),
                calls: std::vec::Vec::new(),
            }
        }
    }

    impl AdcChannelReader for FixedReader {
        type Error = ReaderFault;

        fn read_channel(&mut self, channel: u8) -> Result<u16, Self::Error> {
            self.calls.push(channel);
            if self.fault_on_channel == Some(channel) {
                return Err(ReaderFault);
            }
            // Deterministic, channel-derived value so a test can tell
            // which channel produced which sample.
            Ok(u16::from(channel) * 100)
        }
    }

    #[test]
    fn all_unconfirmed_fails_closed_without_touching_the_reader() {
        let mut source: AdcScanSource<FixedReader, 3> =
            AdcScanSource::new(FixedReader::new(), [ChannelAssignment::Unconfirmed; 3]);
        let result = source.read_frame();
        assert_eq!(result, Err(ScanError::UnconfirmedChannel { key_index: 0 }));
        assert!(
            source.reader.calls.is_empty(),
            "must not trigger any real conversion while unconfirmed"
        );
    }

    #[test]
    fn one_unconfirmed_slot_rejects_the_whole_frame_not_a_partial_one() {
        // Keys 0 and 2 confirmed, key 1 still unconfirmed -- the
        // frame must still fail closed as a whole, with no mixed
        // real-sample/placeholder result.
        let mut source: AdcScanSource<FixedReader, 3> = AdcScanSource::new(
            FixedReader::new(),
            [
                ChannelAssignment::Confirmed(5),
                ChannelAssignment::Unconfirmed,
                ChannelAssignment::Confirmed(7),
            ],
        );
        assert_eq!(
            source.read_frame(),
            Err(ScanError::UnconfirmedChannel { key_index: 1 })
        );
        assert!(source.reader.calls.is_empty());
    }

    #[test]
    fn fully_confirmed_assignment_reads_every_channel_in_key_index_order() {
        let mut source: AdcScanSource<FixedReader, 3> = AdcScanSource::new(
            FixedReader::new(),
            [
                ChannelAssignment::Confirmed(2),
                ChannelAssignment::Confirmed(5),
                ChannelAssignment::Confirmed(1),
            ],
        );
        let frame = source.read_frame().unwrap();
        assert_eq!(frame, [200, 500, 100]);
        assert_eq!(source.reader.calls, std::vec![2, 5, 1]);
    }

    #[test]
    fn reader_error_on_one_channel_propagates_with_its_key_index() {
        let mut source: AdcScanSource<FixedReader, 2> = AdcScanSource::new(
            FixedReader::faulting(9),
            [
                ChannelAssignment::Confirmed(3),
                ChannelAssignment::Confirmed(9),
            ],
        );
        assert_eq!(
            source.read_frame(),
            Err(ScanError::ReaderError {
                key_index: 1,
                error: ReaderFault
            })
        );
    }

    #[test]
    fn set_assignment_returns_the_previous_value_and_takes_effect_next_call() {
        let mut source: AdcScanSource<FixedReader, 1> =
            AdcScanSource::new(FixedReader::new(), [ChannelAssignment::Unconfirmed; 1]);
        assert_eq!(source.read_frame(), Err(ScanError::UnconfirmedChannel { key_index: 0 }));

        let previous = source.set_assignment(0, ChannelAssignment::Confirmed(4));
        assert_eq!(previous, ChannelAssignment::Unconfirmed);
        assert_eq!(source.assignment(0), ChannelAssignment::Confirmed(4));
        assert_eq!(source.read_frame(), Ok([400]));
    }

    #[test]
    fn integrates_through_the_full_matrix_pipeline_with_the_fail_closed_boundary() {
        // Demonstrates the acquisition boundary feeding the real
        // calibration/actuation/layer/report pipeline end to end:
        // an unconfirmed channel must block key/layer state from
        // advancing at all (not just "empty report"), exactly like
        // any other scan failure `Matrix::scan_and_submit*` already
        // handles.
        use crate::hid::FixedNkroSink;
        use crate::keycode::Keycode;
        use crate::keymap::Keymap;
        use crate::lut::KeyLut;
        use crate::{ActuationConfig, Matrix};

        let lut = KeyLut::new([0, 4000], [0, 4000]).unwrap();
        let cfg = ActuationConfig {
            actuation_point: 2000,
            release_point: 1500,
            rapid_trigger: false,
            rt_sensitivity: 0,
        };
        let keymap = Keymap::flat([Keycode::A]);
        let mut matrix = Matrix::<1, 2, 1>::new([lut], [cfg], keymap);
        let mut sink: FixedNkroSink<4> = FixedNkroSink::new();

        let mut source: AdcScanSource<FixedReader, 1> =
            AdcScanSource::new(FixedReader::new(), [ChannelAssignment::Unconfirmed; 1]);
        assert!(matrix.scan_and_submit(&mut source, &mut sink).is_err());
        assert!(sink.is_empty(), "a fail-closed scan must never reach the HID sink");

        source.set_assignment(0, ChannelAssignment::Confirmed(0)); // 0 * 100 = 0, below actuation
        let (report, _) = matrix.scan_and_submit(&mut source, &mut sink).unwrap();
        assert_eq!(report, crate::NkroKeyboardReport::EMPTY);
    }
}
