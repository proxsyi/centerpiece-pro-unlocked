//! Host simulation test for mock USB HID framing: drives
//! [`kb_core::Matrix::step_and_submit`] across a multi-tick typing
//! sequence and asserts the *exact sequence of frames submitted* to a
//! mock [`kb_core::NkroSink`] -- not just the per-tick reports (covered
//! separately in `simulation.rs`). This is the "mock USB HID framing"
//! deliverable: no real USB peripheral/endpoint code exists yet (see
//! `BUILD-LOG.md` module 4), and the keyboard report shape it frames is
//! [`kb_core::NkroKeyboardReport`], the verified real shape of report
//! ID 1 (`BUILD-LOG.md` modules 10/12) -- not the boot-protocol array
//! this test originally assumed.

use kb_core::hid::{frame_nkro_keyboard_report, FixedNkroSink};
use kb_core::{ActuationConfig, KeyLut, Keycode, Keymap, Matrix, NkroKeyboardReport};

fn flat_lut() -> KeyLut<2> {
    KeyLut::new([0, 4095], [0, 4095]).unwrap()
}

#[test]
fn simulated_typing_sequence_submits_exactly_one_frame_per_report_change() {
    let cfg = ActuationConfig {
        actuation_point: 1200,
        release_point: 900,
        rapid_trigger: false,
        rt_sensitivity: 0,
    };
    let mut matrix = Matrix::<2, 2, 1>::new(
        [flat_lut(), flat_lut()],
        [cfg, cfg],
        Keymap::flat([Keycode::LEFT_SHIFT, Keycode::A]),
    );
    let mut sink: FixedNkroSink<16> = FixedNkroSink::new();

    // Same scenario shape as simulation.rs's two-key test (shift+A,
    // ramping press/hold/release), but here we care about exactly when a
    // USB frame goes out, not just what step() returns each tick.
    let ticks: &[(u16, u16)] = &[
        (0, 0),       // tick0: both released (matches initial state -- no frame)
        (0, 400),     // tick1: A below actuation -- no change, no frame
        (300, 1200),  // tick2: A actuates -- change, frame 1
        (300, 1200),  // tick3: held at the same depth -- no change, no frame
        (1400, 1200), // tick4: shift actuates too -- change, frame 2
        (1400, 1200), // tick5: held -- no change, no frame
        (1400, 850),  // tick6: A releases, shift still held -- change, frame 3
        (0, 850),     // tick7: shift releases too, A still below actuation -- change, frame 4
        (0, 0),       // tick8: fully released already -- no change, no frame
    ];

    let mut submitted_this_tick = [false; 9];
    for (i, &(shift_sample, a_sample)) in ticks.iter().enumerate() {
        let (_, submitted) = matrix.step_and_submit(&[shift_sample, a_sample], &mut sink);
        submitted_this_tick[i] = submitted;
    }

    assert_eq!(
        submitted_this_tick,
        [false, false, true, false, true, false, true, true, false],
        "a frame must be submitted exactly on the ticks where the report actually changed"
    );
    assert_eq!(sink.len(), 4, "four distinct report changes -> four submitted frames");

    // Reconstruct what each submitted frame's bytes should be and check
    // the sink actually recorded them in order, byte for byte -- not
    // just "four somethings were submitted."
    let shift_bit = Keycode::LEFT_SHIFT.modifier_bit();
    let expected_frames: [[u8; 16]; 4] = [
        // frame 1 (tick2): A actuated, shift not yet.
        frame_nkro_keyboard_report(&NkroKeyboardReport::build([Keycode::A])),
        // frame 2 (tick4): shift actuated too, A still held.
        frame_nkro_keyboard_report(&{
            let mut r = NkroKeyboardReport::build([Keycode::A]);
            r.modifier = shift_bit;
            r
        }),
        // frame 3 (tick6): A released, shift alone.
        frame_nkro_keyboard_report(&{
            let mut r = NkroKeyboardReport::EMPTY;
            r.modifier = shift_bit;
            r
        }),
        // frame 4 (tick7): shift released too -- fully empty again.
        frame_nkro_keyboard_report(&NkroKeyboardReport::EMPTY),
    ];

    for (recorded, expected) in sink.iter().zip(expected_frames.iter()) {
        assert_eq!(recorded, expected);
    }

    // Every frame's leading byte is the live-confirmed keyboard Report ID.
    for frame in sink.iter() {
        assert_eq!(frame[0], kb_core::KEYBOARD_REPORT_ID);
    }
}

#[test]
fn null_sink_accepts_every_frame_but_change_detection_still_applies() {
    use kb_core::hid::NullNkroSink;

    let cfg = ActuationConfig {
        actuation_point: 1200,
        release_point: 900,
        rapid_trigger: false,
        rt_sensitivity: 0,
    };
    let mut matrix = Matrix::<1, 2, 1>::new([flat_lut()], [cfg], Keymap::flat([Keycode::A]));
    let mut sink = NullNkroSink;

    let (_, submitted0) = matrix.step_and_submit(&[0], &mut sink);
    assert!(!submitted0);
    let (_, submitted1) = matrix.step_and_submit(&[1500], &mut sink);
    assert!(submitted1);
    let (_, submitted2) = matrix.step_and_submit(&[1500], &mut sink);
    assert!(!submitted2, "held at the same depth -- no second submission even though NullNkroSink would accept it");
}

#[test]
fn retries_release_after_busy_sink_without_resending_accepted_report() {
    struct BusySink {
        busy: bool,
        accepted: Option<[u8; kb_core::hid::NKRO_FRAME_LEN]>,
        attempts: usize,
    }

    impl kb_core::hid::NkroSink for BusySink {
        fn submit(&mut self, frame: &[u8; kb_core::hid::NKRO_FRAME_LEN]) -> bool {
            self.attempts += 1;
            if self.busy {
                return false;
            }
            self.accepted = Some(*frame);
            true
        }
    }

    let config = ActuationConfig {
        actuation_point: 1200,
        release_point: 900,
        rapid_trigger: false,
        rt_sensitivity: 0,
    };
    let mut matrix = Matrix::<1, 2, 1>::new([flat_lut()], [config], Keymap::flat([Keycode::A]));
    let mut sink = BusySink {
        busy: false,
        accepted: None,
        attempts: 0,
    };

    // Keycode::A (0x04) lands in bitmap byte 0, bit 4 -> frame index
    // 3 (report_id, modifier, reserved, then the 13-byte bitmap).
    assert!(matrix.step_and_submit(&[2000], &mut sink).1);
    assert_eq!(sink.accepted.unwrap()[3], 1 << (Keycode::A.0 % 8));
    sink.busy = true;
    for _ in 0..2 {
        assert!(!matrix.step_and_submit(&[0], &mut sink).1);
        assert_eq!(sink.accepted.unwrap()[3], 1 << (Keycode::A.0 % 8));
    }
    sink.busy = false;
    assert!(matrix.step_and_submit(&[0], &mut sink).1);
    assert_eq!(
        sink.accepted,
        Some(frame_nkro_keyboard_report(&NkroKeyboardReport::EMPTY))
    );
    assert!(!matrix.step_and_submit(&[0], &mut sink).1);
    assert_eq!(sink.attempts, 4);
}
