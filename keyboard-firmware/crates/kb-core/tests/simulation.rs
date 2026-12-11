//! Host simulation test: drives the full key-actuation-to-report pipeline
//! across a sequence of synthetic ADC samples standing in for a plausible
//! key press/release/rapid-trigger sequence, and asserts the resulting
//! report stream matches hand-computed expectations tick by tick. This is
//! the "host simulation tests" deliverable for the key-actuation-to-report
//! slice: no hardware, no vendor data, just this crate's public API driven
//! the same way `kb-mcu`'s scan-tick ISR will drive it. The report type
//! is [`kb_core::NkroKeyboardReport`], the verified real shape of report
//! ID 1 (`BUILD-LOG.md` modules 10/12).

use kb_core::{ActuationConfig, Binding, KeyLut, Keycode, Keymap, Matrix, NkroKeyboardReport};

fn flat_lut() -> KeyLut<2> {
    // Identity curve (sample == distance) keeps the arithmetic in this
    // test easy to hand-verify; `lut.rs`'s own unit tests cover
    // interpolation and clamping separately.
    KeyLut::new([0, 4095], [0, 4095]).unwrap()
}

#[test]
fn simulated_two_key_press_release_sequence_matches_expected_reports() {
    let normal = ActuationConfig {
        actuation_point: 1200,
        release_point: 900,
        rapid_trigger: false,
        rt_sensitivity: 0,
    };

    let mut matrix = Matrix::<2, 2, 1>::new(
        [flat_lut(), flat_lut()],
        [normal, normal],
        Keymap::flat([Keycode::LEFT_SHIFT, Keycode::A]),
    );

    // Simulated raw ADC samples per tick: (shift_key, a_key). A realistic
    // finger press ramps up over several ticks rather than jumping
    // instantly, then eases back off.
    let ticks: &[(u16, u16)] = &[
        (0, 0),       // both released
        (0, 400),     // A starting to travel, still shallow
        (0, 900),     // A at the release point boundary (not yet actuated)
        (300, 1200),  // A actuates; shift just starting to move
        (1400, 1300), // shift actuates too; A stays held
        (1400, 1250), // both still held, A eases up slightly but not released
        (1400, 850),  // A releases (<= release point); shift still held
        (600, 0),     // shift drops below its release point too
        (0, 0),       // fully released
    ];

    let mut reports = [NkroKeyboardReport::EMPTY; 9];
    for (i, &(shift_sample, a_sample)) in ticks.iter().enumerate() {
        reports[i] = matrix.step(&[shift_sample, a_sample]);
    }

    let shift_bit = Keycode::LEFT_SHIFT.modifier_bit();

    assert_eq!(reports[0], NkroKeyboardReport::EMPTY, "tick 0: nothing pressed");
    assert_eq!(reports[1], NkroKeyboardReport::EMPTY, "tick 1: below actuation");
    assert_eq!(reports[2], NkroKeyboardReport::EMPTY, "tick 2: still below actuation");

    assert_eq!(reports[3].modifier, 0, "tick 3: shift not yet actuated");
    assert!(reports[3].is_pressed(Keycode::A), "tick 3: A actuated");

    assert_eq!(reports[4].modifier, shift_bit, "tick 4: shift now actuated");
    assert!(reports[4].is_pressed(Keycode::A), "tick 4: A still held");

    assert_eq!(reports[5].modifier, shift_bit, "tick 5: shift still held");
    assert!(reports[5].is_pressed(Keycode::A), "tick 5: A still above release point");

    assert_eq!(reports[6].modifier, shift_bit, "tick 6: shift still held");
    assert!(!reports[6].is_pressed(Keycode::A), "tick 6: A released");

    assert_eq!(reports[7], NkroKeyboardReport::EMPTY, "tick 7: shift released too");
    assert_eq!(reports[8], NkroKeyboardReport::EMPTY, "tick 8: fully released");
}

#[test]
fn simulated_rapid_trigger_key_fires_multiple_times_without_full_release() {
    // A single rapid-trigger key, bouncing partway up and back down twice
    // without ever returning to fully released -- the scenario rapid
    // trigger exists to serve (fast repeated taps/double-presses).
    let rt = ActuationConfig {
        actuation_point: 300,
        release_point: 0,
        rapid_trigger: true,
        rt_sensitivity: 250,
    };

    let mut matrix = Matrix::<1, 2, 1>::new([flat_lut()], [rt], Keymap::flat([Keycode::SPACE]));

    let ticks: &[u16] = &[0, 300, 600, 900, 700, 500, 800, 1100, 850, 1150];
    let mut pressed_history = [false; 10];
    for (i, &sample) in ticks.iter().enumerate() {
        let report = matrix.step(&[sample]);
        pressed_history[i] = report.is_pressed(Keycode::SPACE);
    }

    // Expected, hand-traced against actuation.rs's own state machine.
    // Note the state machine folds the current sample into the running
    // extremum *before* computing the reversal delta, so a sample that
    // extends the local min/max (rather than reversing from it) always
    // yields delta == 0 that tick -- only a genuine reversal crosses the
    // sensitivity threshold.
    // tick0 (0): released, local min 0, delta 0 -> no press
    // tick1 (300): delta from min(0)=300 >= 250 and >=actuation(300) -> PRESS, local max 300
    // tick2 (600): held, new local max 600, delta 0 -> held
    // tick3 (900): held, new local max 900, delta 0 -> held
    // tick4 (700): delta from max(900)=200 < 250 -> still held
    // tick5 (500): delta from max(900)=400 >= 250 -> RELEASE, local min 500
    // tick6 (800): delta from min(500)=300 >= 250 and >=actuation -> PRESS, local max 800
    // tick7 (1100): held, new local max 1100, delta 0 -> held
    // tick8 (850): delta from max(1100)=250 >= 250 -> RELEASE, local min 850
    // tick9 (1150): delta from min(850)=300 >= 250 and >=actuation -> PRESS
    let expected = [
        false, true, true, true, true, false, true, true, false, true,
    ];
    assert_eq!(pressed_history, expected);

    // The key point rapid trigger exists for: it pressed again at tick6
    // and tick9 having never returned anywhere near the fully-released
    // sample (0) in between.
    let press_count = (1..expected.len())
        .filter(|&i| expected[i] && !expected[i - 1])
        .count();
    assert_eq!(press_count, 3, "expected three distinct press edges");
}

#[test]
fn simulated_fn_layer_hold_sequence_matches_expected_reports_per_tick() {
    // A realistic three-key layout: key 0 is a momentary "Fn" layer-hold
    // key, key 1 emits `A` on the base layer and `F1` on the Fn layer,
    // key 2 always emits `B` (Transparent on the Fn layer, so it falls
    // through to the base layer's binding even while Fn is held).
    let keymap = Keymap::<3, 2>::new([
        [
            Binding::LayerHold(1),
            Binding::Key(Keycode::A),
            Binding::Key(Keycode::B),
        ],
        [Binding::NoOp, Binding::Key(Keycode::F1), Binding::Transparent],
    ]);

    let cfg = ActuationConfig {
        actuation_point: 1200,
        release_point: 900,
        rapid_trigger: false,
        rt_sensitivity: 0,
    };
    let mut matrix =
        Matrix::<3, 2, 2>::new([flat_lut(), flat_lut(), flat_lut()], [cfg, cfg, cfg], keymap);

    // Samples per tick: (fn_key, a_f1_key, b_key).
    let ticks: &[(u16, u16, u16)] = &[
        (0, 0, 0),       // tick0: nothing pressed
        (0, 1300, 0),    // tick1: key1 actuates on base layer -> A
        (0, 0, 0),       // tick2: key1 released -> empty again
        (1300, 0, 0),    // tick3: Fn held, nothing else -> empty (Fn itself emits nothing)
        (1300, 1300, 0), // tick4: key1 actuates under Fn -> F1, not A
        (1300, 1300, 1300), // tick5: key2 also pressed -> B falls through Transparent, alongside F1
        (1300, 0, 1300), // tick6: key1 released, Fn+key2 held -> just B
        (0, 0, 1300),    // tick7: Fn released too, key2 still held -> still B (unaffected by layer)
        (0, 0, 0),       // tick8: everything released
    ];

    let mut reports = [NkroKeyboardReport::EMPTY; 9];
    for (i, &(fn_sample, a_f1_sample, b_sample)) in ticks.iter().enumerate() {
        reports[i] = matrix.step(&[fn_sample, a_f1_sample, b_sample]);
    }

    assert_eq!(reports[0], NkroKeyboardReport::EMPTY, "tick0: nothing pressed");
    assert!(reports[1].is_pressed(Keycode::A), "tick1: base layer A");
    assert_eq!(reports[2], NkroKeyboardReport::EMPTY, "tick2: released");
    assert_eq!(reports[3], NkroKeyboardReport::EMPTY, "tick3: only Fn held, no keycode");
    assert!(
        reports[4].is_pressed(Keycode::F1),
        "tick4: Fn layer shadows key1 to F1"
    );
    assert!(!reports[4].is_pressed(Keycode::A), "tick4: must not also report A");

    assert!(reports[5].is_pressed(Keycode::F1), "tick5: F1 still held");
    assert!(
        reports[5].is_pressed(Keycode::B),
        "tick5: key2's Transparent binding falls through to base layer's B even under Fn"
    );

    assert!(!reports[6].is_pressed(Keycode::F1), "tick6: key1 released");
    assert!(reports[6].is_pressed(Keycode::B), "tick6: B still held");

    assert!(
        reports[7].is_pressed(Keycode::B),
        "tick7: releasing Fn must not affect key2's independent B binding"
    );

    assert_eq!(reports[8], NkroKeyboardReport::EMPTY, "tick8: fully released");
}
