use kb_core::{
    ActuationConfig, Binding, BootKeyboardReport, HidSink, KeyLut, Keycode, Keymap, Matrix,
    ScanSource, KEYBOARD_FRAME_LEN,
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
    attempts: Vec<[u8; KEYBOARD_FRAME_LEN]>,
    busy: bool,
}

impl HidSink for AcceptedReports {
    fn submit(&mut self, frame: &[u8; KEYBOARD_FRAME_LEN]) -> bool {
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
    assert_eq!(held.keys[0], Keycode::B.0);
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
    assert_eq!(released.keys[0], Keycode::A.0);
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
        Ok((BootKeyboardReport::EMPTY, false))
    );
    sink.busy = false;
    assert_eq!(
        matrix.scan_and_submit(&mut source, &mut sink),
        Err(IncompleteFrame)
    );
    assert_eq!(sink.attempts.len(), 2);
    assert_eq!(
        matrix.scan_and_submit(&mut source, &mut sink),
        Ok((BootKeyboardReport::EMPTY, true))
    );
    assert_eq!(sink.attempts.len(), 3);
    assert_eq!(sink.attempts[1], sink.attempts[2]);
}
