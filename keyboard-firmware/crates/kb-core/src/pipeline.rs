//! Ties [`crate::KeyLut`] + [`crate::actuation`] + [`crate::keymap`] +
//! [`crate::report`] together into one fixed-size, no-alloc "scan one
//! matrix tick" step: raw ADC samples in, a boot keyboard report out.
//! This is the "key-actuation-to-report slice" itself; `kb-mcu` calls
//! [`Matrix::step`] once per scan tick and submits the resulting report
//! bytes to the USB HID endpoint (not yet implemented -- device bring-up
//! is explicitly out of scope until the hardware is available).

use crate::actuation::{ActuationConfig, KeyEvent, KeyState};
use crate::hid::{frame_boot_keyboard_report, HidSink};
use crate::keymap::{Binding, Keymap};
use crate::lut::KeyLut;
use crate::report::BootKeyboardReport;
use crate::scan::ScanSource;

/// A fixed `N`-key matrix: one calibration curve, one actuation config,
/// one debounce state, and one [`Keymap`] (`L` layers) per physical key
/// index. `C` is the number of calibration points each key's [`KeyLut`]
/// holds.
pub struct Matrix<const N: usize, const C: usize, const L: usize> {
    luts: [KeyLut<C>; N],
    configs: [ActuationConfig; N],
    states: [KeyState; N],
    keymap: Keymap<N, L>,
    /// For each key currently holding a layer active via `Binding::
    /// LayerHold`, the layer it activated -- so release deactivates
    /// exactly what that specific press activated, independent of
    /// whatever else changes layer state while it's held.
    held_layer: [Option<u8>; N],
    /// The most recent report accepted by the sink, or empty before
    /// any report is accepted. A busy endpoint must not advance it.
    last_accepted_report: BootKeyboardReport,
}

impl<const N: usize, const C: usize, const L: usize> Matrix<N, C, L> {
    pub fn new(
        luts: [KeyLut<C>; N],
        configs: [ActuationConfig; N],
        keymap: Keymap<N, L>,
    ) -> Self {
        Self {
            luts,
            configs,
            states: [KeyState::new(); N],
            keymap,
            held_layer: [None; N],
            last_accepted_report: BootKeyboardReport::EMPTY,
        }
    }

    /// Feed one raw ADC sample per key and produce the resulting boot
    /// keyboard report for this tick. Pure function of (previous
    /// debounce and layer state, this tick's samples) -- no I/O, so it
    /// is identical whether called from a host test loop or the real
    /// scan-timer ISR.
    pub fn step(&mut self, raw_samples: &[u16; N]) -> BootKeyboardReport {
        // Indexes several parallel fixed-size arrays (luts/states/
        // configs/held_layer) together; an iterator/zip would need all
        // of them chained at once for marginal benefit, so a plain range
        // loop reads clearer here.
        #[allow(clippy::needless_range_loop)]
        for i in 0..N {
            let distance = self.luts[i].distance_for_sample(raw_samples[i]);
            if let Some(event) = self.states[i].update(distance, &self.configs[i]) {
                self.apply_layer_action(i, event);
            }
        }

        let keymap = &self.keymap;
        let states = &self.states;
        BootKeyboardReport::build((0..N).filter(|&i| states[i].is_pressed()).filter_map(|i| {
            match keymap.resolve(i) {
                Binding::Key(code) => Some(code),
                _ => None,
            }
        }))
    }

    /// On a press/release edge, apply this key's layer-action binding (if
    /// any) to the keymap's live layer state. Non-layer bindings
    /// (`Key`/`Transparent`/`NoOp`) do nothing here; they're only read,
    /// not acted on, during `step`'s report-building pass.
    fn apply_layer_action(&mut self, key_index: usize, event: KeyEvent) {
        match event {
            KeyEvent::Pressed => match self.keymap.resolve(key_index) {
                Binding::LayerHold(layer) => {
                    self.keymap.set_layer_active(layer as usize, true);
                    self.held_layer[key_index] = Some(layer);
                }
                Binding::LayerToggle(layer) => {
                    self.keymap.toggle_layer(layer as usize);
                }
                _ => {}
            },
            KeyEvent::Released => {
                if let Some(layer) = self.held_layer[key_index].take() {
                    self.keymap.set_layer_active(layer as usize, false);
                }
            }
        }
    }

    /// Acquire a complete frame before updating actuation or submitting HID.
    /// A failed acquisition leaves key, layer and sink state untouched.
    pub fn scan_and_submit<S: ScanSource<N>>(
        &mut self,
        source: &mut S,
        sink: &mut impl HidSink,
    ) -> Result<(BootKeyboardReport, bool), S::Error> {
        let samples = source.read_frame()?;
        Ok(self.step_and_submit(&samples, sink))
    }

    /// Like [`Matrix::step`], but also frames the resulting report as a
    /// mock USB HID interrupt-IN transfer (`crate::hid`) and submits it
    /// to `sink` when it differs from the last accepted report. A busy
    /// sink leaves that report unchanged so the latest key state can be
    /// retried on the next scan. Returns the current report and whether
    /// the sink accepted a frame on this tick.
    pub fn step_and_submit(
        &mut self,
        raw_samples: &[u16; N],
        sink: &mut impl HidSink,
    ) -> (BootKeyboardReport, bool) {
        let report = self.step(raw_samples);
        let submitted = report != self.last_accepted_report
            && sink.submit(&frame_boot_keyboard_report(&report));
        if submitted {
            self.last_accepted_report = report;
        }
        (report, submitted)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::keycode::Keycode;

    fn flat_lut() -> KeyLut<2> {
        KeyLut::new([0, 4000], [0, 4000]).unwrap()
    }

    fn normal_cfg() -> ActuationConfig {
        ActuationConfig {
            actuation_point: 2000,
            release_point: 1500,
            rapid_trigger: false,
            rt_sensitivity: 0,
        }
    }

    #[test]
    fn two_key_matrix_reports_both_keys_once_both_cross_actuation() {
        let keymap = Keymap::flat([Keycode::A, Keycode::B]);
        let mut matrix = Matrix::<2, 2, 1>::new(
            [flat_lut(), flat_lut()],
            [normal_cfg(), normal_cfg()],
            keymap,
        );

        let report = matrix.step(&[0, 0]);
        assert_eq!(report, BootKeyboardReport::EMPTY);

        let report = matrix.step(&[2500, 0]);
        assert_eq!(report.keys[0], Keycode::A.0);
        assert_eq!(report.keys[1], 0);

        let report = matrix.step(&[2500, 2500]);
        assert!(report.keys.contains(&Keycode::A.0));
        assert!(report.keys.contains(&Keycode::B.0));

        let report = matrix.step(&[1000, 2500]);
        assert!(!report.keys.contains(&Keycode::A.0));
        assert!(report.keys.contains(&Keycode::B.0));
    }

    #[test]
    fn layer_hold_key_shadows_base_binding_only_while_held() {
        // Key 0: LayerHold(1) on the base layer. Key 1: `A` on layer 0,
        // `B` on layer 1 (shadowing A whenever layer 1 is active).
        let keymap = Keymap::<2, 2>::new([
            [Binding::LayerHold(1), Binding::Key(Keycode::A)],
            [Binding::Transparent, Binding::Key(Keycode::B)],
        ]);
        let mut matrix =
            Matrix::<2, 2, 2>::new([flat_lut(), flat_lut()], [normal_cfg(), normal_cfg()], keymap);

        // Key 1 alone, base layer: reports A.
        let report = matrix.step(&[0, 2500]);
        assert!(report.keys.contains(&Keycode::A.0));
        assert!(!report.keys.contains(&Keycode::B.0));

        // Hold key 0 (activates layer 1) while key 1 is still held: now B.
        let report = matrix.step(&[2500, 2500]);
        assert!(report.keys.contains(&Keycode::B.0));
        assert!(!report.keys.contains(&Keycode::A.0));

        // Release key 0: layer 1 deactivates, key 1 (still held) goes
        // back to reporting A.
        let report = matrix.step(&[1000, 2500]);
        assert!(report.keys.contains(&Keycode::A.0));
        assert!(!report.keys.contains(&Keycode::B.0));
    }

    #[test]
    fn layer_toggle_key_stays_active_after_release() {
        let keymap = Keymap::<2, 2>::new([
            [Binding::LayerToggle(1), Binding::Key(Keycode::A)],
            [Binding::Transparent, Binding::Key(Keycode::B)],
        ]);
        let mut matrix =
            Matrix::<2, 2, 2>::new([flat_lut(), flat_lut()], [normal_cfg(), normal_cfg()], keymap);

        // Tap the toggle key (press then release).
        matrix.step(&[2500, 0]);
        matrix.step(&[1000, 0]);

        // Layer 1 should still be active, with key 0 fully released,
        // because LayerToggle (unlike LayerHold) doesn't tie layer state
        // to the key remaining held.
        let report = matrix.step(&[0, 2500]);
        assert!(report.keys.contains(&Keycode::B.0));
        assert!(!report.keys.contains(&Keycode::A.0));
    }

    #[test]
    fn layer_action_keys_never_themselves_appear_in_the_report() {
        // Key 0 is a layer-hold action on both layers it's reachable
        // from (NoOp on layer 1 too, not just "undefined"); key 1 has a
        // binding on layer 1 but is never pressed in this test. This
        // isolates "does a layer-action key itself ever emit a keycode"
        // from "does activating a layer change what a *different* key
        // reports", which is covered separately above.
        let keymap = Keymap::<2, 2>::new([
            [Binding::LayerHold(1), Binding::Transparent],
            [Binding::NoOp, Binding::Key(Keycode::A)],
        ]);
        let mut matrix =
            Matrix::<2, 2, 2>::new([flat_lut(), flat_lut()], [normal_cfg(), normal_cfg()], keymap);
        let report = matrix.step(&[2500, 0]);
        assert_eq!(report, BootKeyboardReport::EMPTY);
    }

    #[test]
    fn step_and_submit_only_submits_frames_on_change() {
        use crate::hid::{frame_boot_keyboard_report, FixedHidSink};

        let keymap = Keymap::flat([Keycode::A]);
        let mut matrix = Matrix::<1, 2, 1>::new([flat_lut()], [normal_cfg()], keymap);
        let mut sink: FixedHidSink<8> = FixedHidSink::new();

        let (report0, submitted0) = matrix.step_and_submit(&[0], &mut sink);
        assert_eq!(report0, BootKeyboardReport::EMPTY);
        assert!(!submitted0, "no change from the implicit initial EMPTY state -- no submission");
        assert!(sink.is_empty());

        let (report1, submitted1) = matrix.step_and_submit(&[2500], &mut sink);
        assert!(report1.keys.contains(&Keycode::A.0));
        assert!(submitted1, "A actuating is a real change -- must submit");
        assert_eq!(sink.len(), 1);
        assert_eq!(sink.last().unwrap(), &frame_boot_keyboard_report(&report1));

        // Holding at the same depth produces the same report tick after
        // tick; none of those repeats should generate a new submission.
        for _ in 0..5 {
            let (_, submitted) = matrix.step_and_submit(&[2500], &mut sink);
            assert!(!submitted, "unchanged report must not resubmit");
        }
        assert_eq!(sink.len(), 1, "still only the one submission from the actual edge");

        let (report2, submitted2) = matrix.step_and_submit(&[0], &mut sink);
        assert_eq!(report2, BootKeyboardReport::EMPTY);
        assert!(submitted2, "release is a real change -- must submit");
        assert_eq!(sink.len(), 2);
        assert_eq!(sink.last().unwrap(), &frame_boot_keyboard_report(&BootKeyboardReport::EMPTY));
    }
}
