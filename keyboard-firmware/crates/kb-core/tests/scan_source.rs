use kb_core::consumer::{usage, ConsumerReport, FixedConsumerSink};
use kb_core::hid::{frame_nkro_keyboard_report, FixedNkroSink, NKRO_FRAME_LEN};
use kb_core::{
    ActuationConfig, Binding, KeyLut, Keycode, Keymap, Matrix, NkroKeyboardReport, NkroSink,
    ScanSource,
};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
struct IncompleteFrame;

struct ScriptedScan(std::vec::IntoIter<Result<[u16; 2], IncompleteFrame>>);

impl ScanSource<2> for ScriptedScan {
    type Error = IncompleteFrame;

    fn read_frame(&mut self) -> Result<[u16; 2], Self::Error> {
        self.0.next().unwrap()
    }
}

#[derive(Default)]
struct AcceptedReports {
    attempts: Vec<[u8; NKRO_FRAME_LEN]>,
    busy: bool,
}

impl NkroSink for AcceptedReports {
    fn submit(&mut self, frame: &[u8; NKRO_FRAME_LEN]) -> bool {
        self.attempts.push(*frame);
        !self.busy
    }
}

fn matrix() -> Matrix<2, 2, 2> {
    Matrix::new(
        [KeyLut::new([0, 4000], [0, 4000]).unwrap(); 2],
        [ActuationConfig {
            actuation_point: 2000,
            release_point: 1500,
            rapid_trigger: false,
            rt_sensitivity: 0,
        }; 2],
        Keymap::new([
            [Binding::LayerHold(1), Binding::Key(Keycode::A)],
            [Binding::NoOp, Binding::Key(Keycode::B)],
        ]),
    )
}

#[test]
fn failed_scan_does_not_release_a_held_layer_or_send_an_empty_report() {
    let mut matrix = matrix();
    let mut source = ScriptedScan(
        vec![
            Ok([2500, 2500]),
            Err(IncompleteFrame),
            Ok([2500, 2500]),
            Ok([0, 2500]),
        ]
        .into_iter(),
    );
    let mut sink = AcceptedReports::default();

    let (held, submitted) = matrix.scan_and_submit(&mut source, &mut sink).unwrap();
    assert!(held.is_pressed(Keycode::B));
    assert!(submitted);
    assert_eq!(
        matrix.scan_and_submit(&mut source, &mut sink),
        Err(IncompleteFrame)
    );
    assert_eq!(sink.attempts.len(), 1);
    assert_eq!(
        matrix.scan_and_submit(&mut source, &mut sink),
        Ok((held, false))
    );

    let (released, submitted) = matrix.scan_and_submit(&mut source, &mut sink).unwrap();
    assert!(released.is_pressed(Keycode::A));
    assert!(submitted);
    assert_eq!(sink.attempts.len(), 2);
}

#[test]
fn rejected_release_retries_after_failed_acquisition_only_on_next_valid_scan() {
    let mut matrix = matrix();
    let mut source =
        ScriptedScan(vec![Ok([0, 2500]), Ok([0, 0]), Err(IncompleteFrame), Ok([0, 0])].into_iter());
    let mut sink = AcceptedReports::default();

    assert!(matrix.scan_and_submit(&mut source, &mut sink).unwrap().1);
    sink.busy = true;
    assert_eq!(
        matrix.scan_and_submit(&mut source, &mut sink),
        Ok((NkroKeyboardReport::EMPTY, false))
    );
    sink.busy = false;
    assert_eq!(
        matrix.scan_and_submit(&mut source, &mut sink),
        Err(IncompleteFrame)
    );
    assert_eq!(sink.attempts.len(), 2);
    assert_eq!(
        matrix.scan_and_submit(&mut source, &mut sink),
        Ok((NkroKeyboardReport::EMPTY, true))
    );
    assert_eq!(sink.attempts.len(), 3);
    assert_eq!(sink.attempts[1], sink.attempts[2]);
}

#[test]
fn complete_scan_path_submits_both_reports_and_ignores_incomplete_frames() {
    let lut = KeyLut::new([0, 4000], [0, 4000]).unwrap();
    let config = ActuationConfig {
        actuation_point: 2000,
        release_point: 1500,
        rapid_trigger: false,
        rt_sensitivity: 0,
    };
    let keymap = Keymap::<2, 1>::new([[
        Binding::Key(Keycode::A),
        Binding::Consumer(usage::VOLUME_INCREMENT),
    ]]);
    let mut matrix = Matrix::<2, 2, 1>::new([lut; 2], [config; 2], keymap);
    let mut source = ScriptedScan(
        vec![
            Ok([2500, 0]),
            Ok([2500, 2500]),
            Err(IncompleteFrame),
            Ok([0, 2500]),
            Ok([0, 0]),
        ]
        .into_iter(),
    );
    let mut keyboard_sink: FixedNkroSink<16> = FixedNkroSink::new();
    let mut consumer_sink: FixedConsumerSink<16> = FixedConsumerSink::new();

    let first = matrix
        .scan_and_submit_all(&mut source, &mut keyboard_sink, &mut consumer_sink)
        .unwrap();
    assert_eq!(first.keyboard, NkroKeyboardReport::build([Keycode::A]));
    assert!(first.keyboard_submitted);
    assert_eq!(first.consumer, ConsumerReport::EMPTY);
    assert!(!first.consumer_submitted);

    let second = matrix
        .scan_and_submit_all(&mut source, &mut keyboard_sink, &mut consumer_sink)
        .unwrap();
    assert_eq!(second.keyboard, first.keyboard);
    assert!(!second.keyboard_submitted);
    assert_eq!(
        second.consumer,
        ConsumerReport([usage::VOLUME_INCREMENT, 0, 0, 0, 0, 0])
    );
    assert!(second.consumer_submitted);

    assert_eq!(
        matrix.scan_and_submit_all(&mut source, &mut keyboard_sink, &mut consumer_sink),
        Err(IncompleteFrame)
    );
    assert_eq!(keyboard_sink.len(), 1);
    assert_eq!(consumer_sink.len(), 1);

    let fourth = matrix
        .scan_and_submit_all(&mut source, &mut keyboard_sink, &mut consumer_sink)
        .unwrap();
    assert_eq!(fourth.keyboard, NkroKeyboardReport::EMPTY);
    assert!(fourth.keyboard_submitted);
    assert_eq!(fourth.consumer, second.consumer);
    assert!(!fourth.consumer_submitted);

    let fifth = matrix
        .scan_and_submit_all(&mut source, &mut keyboard_sink, &mut consumer_sink)
        .unwrap();
    assert_eq!(fifth.keyboard, NkroKeyboardReport::EMPTY);
    assert!(!fifth.keyboard_submitted);
    assert_eq!(fifth.consumer, ConsumerReport::EMPTY);
    assert!(fifth.consumer_submitted);

    assert_eq!(keyboard_sink.len(), 2);
    assert_eq!(consumer_sink.len(), 2);
    let keyboard_frames: Vec<_> = keyboard_sink.iter().copied().collect();
    assert_eq!(
        keyboard_frames,
        [
            frame_nkro_keyboard_report(&NkroKeyboardReport::build([Keycode::A])),
            frame_nkro_keyboard_report(&NkroKeyboardReport::EMPTY),
        ]
    );
    let consumer_frames: Vec<_> = consumer_sink.iter().copied().collect();
    assert_eq!(
        consumer_frames,
        [
            ConsumerReport([usage::VOLUME_INCREMENT, 0, 0, 0, 0, 0]).frame(),
            ConsumerReport::EMPTY.frame(),
        ]
    );
}
