//! Host simulation test for keyboard + consumer-control report wiring:
//! drives [`kb_core::Matrix::step_and_submit_all`] across a multi-tick
//! sequence mixing a regular keyboard key and a media key on the same
//! matrix, asserting each endpoint's submitted frame sequence
//! independently. This is the "recreate verified keyboard and media
//! controls... wired to key bindings" milestone-3 deliverable -- still no
//! real USB peripheral code (see `BUILD-LOG.md`), but the full
//! scan -> bindings -> two independent report streams path is exercised
//! end to end exactly as `kb-mcu` calls it.

use kb_core::consumer::{usage, ConsumerReport, FixedConsumerSink};
use kb_core::hid::FixedNkroSink;
use kb_core::{ActuationConfig, Binding, KeyLut, Keycode, Keymap, Matrix, NkroKeyboardReport};

fn flat_lut() -> KeyLut<2> {
    KeyLut::new([0, 4095], [0, 4095]).unwrap()
}

#[test]
fn simulated_mixed_keyboard_and_media_sequence_drives_both_endpoints_independently() {
    let cfg = ActuationConfig {
        actuation_point: 1200,
        release_point: 900,
        rapid_trigger: false,
        rt_sensitivity: 0,
    };
    // Key 0: A. Key 1: volume up. Key 2: play/pause.
    let keymap = Keymap::<3, 1>::new([[
        Binding::Key(Keycode::A),
        Binding::Consumer(usage::VOLUME_INCREMENT),
        Binding::Consumer(usage::PLAY_PAUSE),
    ]]);
    let mut matrix = Matrix::<3, 2, 1>::new(
        [flat_lut(), flat_lut(), flat_lut()],
        [cfg, cfg, cfg],
        keymap,
    );
    let mut kbd_sink: FixedNkroSink<16> = FixedNkroSink::new();
    let mut consumer_sink: FixedConsumerSink<16> = FixedConsumerSink::new();

    // Samples per tick: (A key, volume-up key, play/pause key).
    let ticks: &[(u16, u16, u16)] = &[
        (0, 0, 0),       // tick0: nothing
        (1300, 0, 0),    // tick1: A presses -- keyboard only
        (1300, 1300, 0), // tick2: volume up presses too -- consumer only
        (1300, 1300, 1300), // tick3: play/pause presses too -- consumer only (both media keys now held)
        (0, 1300, 1300), // tick4: A releases -- keyboard only
        (0, 0, 1300),    // tick5: volume up releases -- consumer only
        (0, 0, 0),       // tick6: play/pause releases -- consumer only
    ];

    let mut kbd_submitted = [false; 7];
    let mut consumer_submitted = [false; 7];
    for (i, &(a, vol, play)) in ticks.iter().enumerate() {
        let outcome = matrix.step_and_submit_all(&[a, vol, play], &mut kbd_sink, &mut consumer_sink);
        kbd_submitted[i] = outcome.keyboard_submitted;
        consumer_submitted[i] = outcome.consumer_submitted;
    }

    assert_eq!(
        kbd_submitted,
        [false, true, false, false, true, false, false],
        "the keyboard endpoint must only see A's own press/release edges"
    );
    assert_eq!(
        consumer_submitted,
        [false, false, true, true, false, true, true],
        "the consumer endpoint must only see the media keys' press/release edges"
    );

    // Keyboard sink saw exactly A pressed, then released.
    assert_eq!(kbd_sink.len(), 2);
    assert!(NkroKeyboardReport::build([Keycode::A])
        .as_bytes()
        .iter()
        .zip(&kbd_sink.iter().next().unwrap()[1..])
        .all(|(a, b)| a == b));
    assert_eq!(
        kbd_sink.last().unwrap(),
        &{
            let mut f = [0u8; 16];
            f[0] = kb_core::KEYBOARD_REPORT_ID;
            f
        }
    );

    // Consumer sink saw: volume-up alone, then +play/pause, then
    // play/pause alone (volume-up released), then empty.
    assert_eq!(consumer_sink.len(), 4);
    let frames: [[u8; 13]; 4] = core::array::from_fn(|i| *consumer_sink.iter().nth(i).unwrap());
    assert_eq!(
        frames[0],
        ConsumerReport([usage::VOLUME_INCREMENT, 0, 0, 0, 0, 0]).frame()
    );
    assert_eq!(
        frames[1],
        ConsumerReport([usage::VOLUME_INCREMENT, usage::PLAY_PAUSE, 0, 0, 0, 0]).frame()
    );
    assert_eq!(
        frames[2],
        ConsumerReport([usage::PLAY_PAUSE, 0, 0, 0, 0, 0]).frame()
    );
    assert_eq!(frames[3], ConsumerReport::EMPTY.frame());
}
