//! Ties [`crate::KeyLut`] + [`crate::actuation`] + [`crate::keymap`] +
//! [`crate::nkro`] together into one fixed-size, no-alloc "scan one
//! matrix tick" step: raw ADC samples in, an NKRO keyboard report out.
//! This is the "key-actuation-to-report slice" itself; `kb-mcu` calls
//! [`Matrix::step`] once per scan tick and submits the resulting report
//! bytes to the USB HID endpoint (not yet implemented -- device bring-up
//! is explicitly out of scope until the hardware is available).
//!
//! The keyboard report type is [`crate::NkroKeyboardReport`], the shape
//! `crate::descriptor` verified report ID 1 actually is (104-bit
//! keyboard-usage bitmap, true N-key rollover) -- not
//! [`crate::BootKeyboardReport`], the generic 6-key boot-protocol shape
//! this module originally (and incorrectly, per `BUILD-LOG.md` module
//! 10) assumed before the device's own descriptor had been decoded
//! byte-by-byte. See `BUILD-LOG.md` module 12 for the migration.

use crate::actuation::{ActuationConfig, KeyEvent, KeyState};
use crate::consumer::{ConsumerReport, ConsumerSink};
use crate::hid::{frame_nkro_keyboard_report, NkroSink};
use crate::keymap::{Binding, Keymap};
use crate::lut::KeyLut;
use crate::nkro::NkroKeyboardReport;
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
    /// The most recent report accepted by the keyboard sink, or empty
    /// before any report is accepted. A busy endpoint must not advance it.
    last_accepted_report: NkroKeyboardReport,
    /// Same idea as `last_accepted_report`, for the consumer-control
    /// report (`step_and_submit_all`/`scan_and_submit_all` only).
    last_accepted_consumer: ConsumerReport,
}

/// Result of a single scan tick that produces and attempts to submit
/// *both* the keyboard and consumer-control reports, from
/// [`Matrix::step_and_submit_all`]/[`Matrix::scan_and_submit_all`].
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct StepOutcome {
    pub keyboard: NkroKeyboardReport,
    pub keyboard_submitted: bool,
    pub consumer: ConsumerReport,
    pub consumer_submitted: bool,
}

/// A read-only per-key snapshot of one scan tick's analog-response
/// pipeline, from [`Matrix::step_and_submit_all_with_diagnostics`].
/// Every field is a value `step`/`step_and_submit_all` already
/// compute internally (the raw sample handed in, the calibrated
/// travel distance [`crate::lut::KeyLut`] produced from it, the
/// resulting press state, this tick's press/release edge if any, and
/// whether this key's [`ActuationConfig`] has rapid trigger enabled)
/// -- this type only exposes them for diagnosis, it does not add any
/// new calibration/actuation semantics or change what a tick does.
/// Intended for a host-side calibration/diagnostic workflow (e.g.
/// `kb-sim`'s `calibrate` subcommand), not the embedded scan-tick hot
/// path, which keeps using the existing non-diagnostic methods.
#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub struct KeyDiagnostic {
    /// The raw ADC-scale sample this tick was given for this key.
    pub raw_sample: u16,
    /// This key's [`crate::lut::KeyLut`]-calibrated travel distance
    /// for `raw_sample`.
    pub distance: u16,
    /// Whether this key is pressed *after* this tick's update.
    pub pressed: bool,
    /// `Some(event)` exactly when this tick's sample flipped this
    /// key's press state (mirrors [`KeyState::update`]'s return).
    pub event: Option<KeyEvent>,
    /// This key's configured rapid-trigger mode (from
    /// [`ActuationConfig::rapid_trigger`]) at the time of this tick --
    /// included so a diagnostic trace can confirm which actuation
    /// mode actually produced a given `event`/`pressed` transition.
    pub rapid_trigger: bool,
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
            last_accepted_report: NkroKeyboardReport::EMPTY,
            last_accepted_consumer: ConsumerReport::EMPTY,
        }
    }

    /// Replace a key's binding on one layer. Returns `false` if either
    /// coordinate is outside the fixed matrix/keymap dimensions. A
    /// successful remap is reflected by the next report generated, even
    /// for a key that is already held. Layer-action activation remains
    /// tied to key press/release edges: changing a layer-action binding
    /// during a hold does not synthesize a new layer transition; the
    /// replacement action is evaluated on a subsequent press. This core
    /// API does not define a companion-device wire protocol or establish
    /// vendor-format parity.
    pub fn set_binding(&mut self, layer: usize, key_index: usize, binding: Binding) -> bool {
        self.keymap.set_binding(layer, key_index, binding)
    }

    /// Replace one key's actuation config. Returns `false` (no change)
    /// for an out-of-range `key_index` or a config that fails
    /// [`ActuationConfig::is_valid`] -- an invalid config is rejected
    /// outright rather than stored and left to misbehave on the next
    /// sample. A key that is currently held keeps evaluating against
    /// its *old* config for the remainder of the current press/release
    /// cycle's already-tracked extremum; the new config only changes
    /// future press/release decisions, exactly like `set_binding`'s
    /// "next report reflects it" contract -- this does not retroactively
    /// reinterpret debounce state already in flight.
    pub fn set_actuation(&mut self, key_index: usize, config: ActuationConfig) -> bool {
        if !config.is_valid() {
            return false;
        }
        match self.configs.get_mut(key_index) {
            Some(slot) => {
                *slot = config;
                true
            }
            None => false,
        }
    }

    /// Atomically replace *every* key's actuation config and *every*
    /// layer's bindings at once (a profile load/reload) -- the one
    /// operation `set_actuation`/`set_binding` cannot express one key
    /// or binding at a time without a caller-visible partially-applied
    /// state if a later call in a loop were rejected. Validates every
    /// config in `configs` *before* changing anything; returns `false`
    /// (no change at all, not even to the valid entries) if any single
    /// one fails [`ActuationConfig::is_valid`]. Debounce state (`states`)
    /// and live layer-activation state are deliberately left untouched --
    /// a profile switch changes what a key does and how it actuates,
    /// not whether it is currently physically pressed.
    pub fn apply_settings(&mut self, configs: &[ActuationConfig; N], layers: &[[Binding; N]; L]) -> bool {
        if configs.iter().any(|cfg| !cfg.is_valid()) {
            return false;
        }
        self.configs = *configs;
        self.keymap.replace_bindings(*layers);
        true
    }

    /// Borrow the actuation settings and configured bindings for profile
    /// persistence without copying the fixed-size arrays. The returned data
    /// excludes transient key states, held-layer tracking, and active-layer
    /// state; callers remain responsible for supplying values accepted by the
    /// persistence schema.
    pub fn persistent_settings(&self) -> (&[ActuationConfig; N], &[[Binding; N]; L]) {
        (&self.configs, self.keymap.bindings())
    }

    /// Borrow the current per-key calibration curves. Distinct from
    /// [`Matrix::persistent_settings`] (actuation configs + bindings):
    /// a per-key [`KeyLut`] models a physical sensor's response and is
    /// a per-hardware-sensor concern, not a per-logical-profile one,
    /// so it is deliberately not folded into that method or its
    /// persistence schema. Read-only, for host-side export (e.g.
    /// `kb-sim`'s calibration file format).
    pub fn calibration(&self) -> &[KeyLut<C>; N] {
        &self.luts
    }

    /// Atomically replace every key's calibration curve at once --
    /// the calibration counterpart to [`Matrix::apply_settings`].
    /// Each [`KeyLut`] is already guaranteed internally valid by
    /// [`KeyLut::new`] (strictly increasing samples, non-decreasing
    /// distances), so unlike `apply_settings` there is no additional
    /// validity check left to perform here; this exists so "replace
    /// every curve at once" is a single atomic assignment rather than
    /// `N` separate single-key setters that could leave a
    /// caller-visible partially-applied state if a caller were
    /// interrupted mid-loop. Debounce state (`states`) is left
    /// untouched, exactly like `apply_settings` leaves it untouched
    /// for a profile switch -- a calibration change alters how a raw
    /// sample maps to travel distance, not whether a key is currently
    /// physically pressed.
    pub fn apply_calibration(&mut self, luts: [KeyLut<C>; N]) {
        self.luts = luts;
    }

    /// Advance calibration/actuation/layer state for one scan tick.
    /// Shared by every `step*`/`scan*` method below so the actuation
    /// state machine only ever advances once per tick no matter which
    /// public entry point is called.
    fn advance(&mut self, raw_samples: &[u16; N]) {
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
    }

    /// The NKRO keyboard report for the current (already-advanced) key
    /// state: every pressed key whose resolved binding is `Binding::Key`.
    fn keyboard_report(&self) -> NkroKeyboardReport {
        let keymap = &self.keymap;
        let states = &self.states;
        NkroKeyboardReport::build((0..N).filter(|&i| states[i].is_pressed()).filter_map(|i| {
            match keymap.resolve(i) {
                Binding::Key(code) => Some(code),
                _ => None,
            }
        }))
    }

    /// The consumer-control report for the current (already-advanced) key
    /// state: every pressed key whose resolved binding is `Binding::
    /// Consumer`. See `crate::consumer`'s module doc for the overflow
    /// policy when more than 6 are pressed at once.
    fn consumer_report(&self) -> ConsumerReport {
        let keymap = &self.keymap;
        let states = &self.states;
        ConsumerReport::build((0..N).filter(|&i| states[i].is_pressed()).filter_map(|i| {
            match keymap.resolve(i) {
                Binding::Consumer(usage) => Some(usage),
                _ => None,
            }
        }))
    }

    /// Feed one raw ADC sample per key and produce the resulting NKRO
    /// keyboard report for this tick. Pure function of (previous
    /// debounce and layer state, this tick's samples) -- no I/O, so it
    /// is identical whether called from a host test loop or the real
    /// scan-timer ISR. Does not look at or build a consumer report; use
    /// `step_and_submit_all` for both at once.
    pub fn step(&mut self, raw_samples: &[u16; N]) -> NkroKeyboardReport {
        self.advance(raw_samples);
        self.keyboard_report()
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
        sink: &mut impl NkroSink,
    ) -> Result<(NkroKeyboardReport, bool), S::Error> {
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
        sink: &mut impl NkroSink,
    ) -> (NkroKeyboardReport, bool) {
        let report = self.step(raw_samples);
        let submitted = report != self.last_accepted_report
            && sink.submit(&frame_nkro_keyboard_report(&report));
        if submitted {
            self.last_accepted_report = report;
        }
        (report, submitted)
    }

    /// Like [`Matrix::step_and_submit`], but advances the matrix once and
    /// builds + submits *both* the keyboard report and the
    /// consumer-control report from that single tick's key state --
    /// wiring `Binding::Key` and `Binding::Consumer` bindings to their
    /// respective HID endpoints together. Each report has its own
    /// independent change-detection and busy-sink retry behavior, exactly
    /// like `step_and_submit`'s for the keyboard report alone.
    pub fn step_and_submit_all(
        &mut self,
        raw_samples: &[u16; N],
        keyboard_sink: &mut impl NkroSink,
        consumer_sink: &mut impl ConsumerSink,
    ) -> StepOutcome {
        self.advance(raw_samples);

        let keyboard = self.keyboard_report();
        let keyboard_submitted = keyboard != self.last_accepted_report
            && keyboard_sink.submit(&frame_nkro_keyboard_report(&keyboard));
        if keyboard_submitted {
            self.last_accepted_report = keyboard;
        }

        let consumer = self.consumer_report();
        let consumer_submitted = consumer != self.last_accepted_consumer
            && consumer_sink.submit(&consumer.frame());
        if consumer_submitted {
            self.last_accepted_consumer = consumer;
        }

        StepOutcome {
            keyboard,
            keyboard_submitted,
            consumer,
            consumer_submitted,
        }
    }

    /// Like [`Matrix::step_and_submit_all`], but also returns a
    /// per-key [`KeyDiagnostic`] snapshot from the same tick. This is
    /// an additive diagnostic sibling, not a modification of
    /// `step_and_submit_all`/`advance` -- it duplicates their small
    /// per-key loop body so that method's existing behavior (used by
    /// the real embedded scan-tick path) is completely untouched; a
    /// dedicated regression test below cross-checks that this method
    /// produces byte-identical [`StepOutcome`]s to
    /// `step_and_submit_all` for the same input sequence, so the
    /// duplication cannot silently drift from the real pipeline.
    pub fn step_and_submit_all_with_diagnostics(
        &mut self,
        raw_samples: &[u16; N],
        keyboard_sink: &mut impl NkroSink,
        consumer_sink: &mut impl ConsumerSink,
    ) -> ([KeyDiagnostic; N], StepOutcome) {
        let mut diagnostics = [KeyDiagnostic::default(); N];
        // Mirrors `advance`'s loop body exactly, plus diagnostic
        // capture; see the method doc for why this is a deliberate,
        // tested duplication rather than a shared helper.
        #[allow(clippy::needless_range_loop)]
        for i in 0..N {
            let distance = self.luts[i].distance_for_sample(raw_samples[i]);
            let event = self.states[i].update(distance, &self.configs[i]);
            if let Some(event) = event {
                self.apply_layer_action(i, event);
            }
            diagnostics[i] = KeyDiagnostic {
                raw_sample: raw_samples[i],
                distance,
                pressed: self.states[i].is_pressed(),
                event,
                rapid_trigger: self.configs[i].rapid_trigger,
            };
        }

        let keyboard = self.keyboard_report();
        let keyboard_submitted = keyboard != self.last_accepted_report
            && keyboard_sink.submit(&frame_nkro_keyboard_report(&keyboard));
        if keyboard_submitted {
            self.last_accepted_report = keyboard;
        }

        let consumer = self.consumer_report();
        let consumer_submitted = consumer != self.last_accepted_consumer
            && consumer_sink.submit(&consumer.frame());
        if consumer_submitted {
            self.last_accepted_consumer = consumer;
        }

        (
            diagnostics,
            StepOutcome {
                keyboard,
                keyboard_submitted,
                consumer,
                consumer_submitted,
            },
        )
    }

    /// [`Matrix::step_and_submit_all`], but acquiring the sample frame
    /// from a [`ScanSource`] first -- a failed acquisition leaves key,
    /// layer and both sinks' state untouched, exactly like
    /// `scan_and_submit`.
    pub fn scan_and_submit_all<S: ScanSource<N>>(
        &mut self,
        source: &mut S,
        keyboard_sink: &mut impl NkroSink,
        consumer_sink: &mut impl ConsumerSink,
    ) -> Result<StepOutcome, S::Error> {
        let samples = source.read_frame()?;
        Ok(self.step_and_submit_all(&samples, keyboard_sink, consumer_sink))
    }

    /// Unconditionally (re)submits the keyboard and consumer reports
    /// for the *current*, already-advanced key state -- does not call
    /// [`Matrix::advance`] and does not require either report to
    /// differ from what was last accepted, unlike every `step*`/
    /// `scan*` method above.
    ///
    /// This exists for exactly one case ordinary change-detected
    /// submission cannot handle: a transport reconnect (USB
    /// re-enumeration after a bus reset, a newly Configured HID
    /// interface, ...). The *host's* view of the keyboard was reset
    /// by the reconnect even when this firmware's own key state was
    /// not -- so if a key was already held before the reconnect, the
    /// held key's report is unchanged from `last_accepted_report`
    /// and an ordinary `step_and_submit*` call would correctly, but
    /// unhelpfully, conclude there is nothing new to send. See
    /// `kb_core::device::Device::resync` for the transport-level
    /// policy that decides *when* to call this.
    pub fn resubmit_current(
        &mut self,
        keyboard_sink: &mut impl NkroSink,
        consumer_sink: &mut impl ConsumerSink,
    ) -> StepOutcome {
        let keyboard = self.keyboard_report();
        let keyboard_submitted = keyboard_sink.submit(&frame_nkro_keyboard_report(&keyboard));
        if keyboard_submitted {
            self.last_accepted_report = keyboard;
        }

        let consumer = self.consumer_report();
        let consumer_submitted = consumer_sink.submit(&consumer.frame());
        if consumer_submitted {
            self.last_accepted_consumer = consumer;
        }

        StepOutcome {
            keyboard,
            keyboard_submitted,
            consumer,
            consumer_submitted,
        }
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
    fn remapping_a_held_key_changes_its_next_report() {
        let keymap = Keymap::flat([Keycode::A]);
        let mut matrix = Matrix::<1, 2, 1>::new([flat_lut()], [normal_cfg()], keymap);

        assert!(matrix.step(&[2500]).is_pressed(Keycode::A));
        assert!(matrix.set_binding(0, 0, Binding::Key(Keycode::B)));

        let report = matrix.step(&[2500]);
        assert!(report.is_pressed(Keycode::B));
        assert!(!report.is_pressed(Keycode::A));
    }

    #[test]
    fn remapping_rejects_out_of_range_coordinates_without_changing_bindings() {
        let keymap = Keymap::flat([Keycode::A]);
        let mut matrix = Matrix::<1, 2, 1>::new([flat_lut()], [normal_cfg()], keymap);

        assert!(!matrix.set_binding(1, 0, Binding::Key(Keycode::B)));
        assert!(!matrix.set_binding(0, 1, Binding::Key(Keycode::B)));
        let report = matrix.step(&[2500]);
        assert!(report.is_pressed(Keycode::A));
        assert!(!report.is_pressed(Keycode::B));
    }

    #[test]
    fn remapped_persistent_settings_roundtrip_through_profile_bank() {
        let keymap = Keymap::<1, 1>::new([[Binding::Key(Keycode::A)]]);
        let mut matrix = Matrix::<1, 2, 1>::new([flat_lut()], [normal_cfg()], keymap);
        assert!(matrix.set_binding(0, 0, Binding::Key(Keycode::B)));

        let (configs, layers) = matrix.persistent_settings();
        let mut profiles: crate::profiles::ProfileBank<32, 1, 1, 2> =
            crate::profiles::ProfileBank::new_blank();
        profiles.save_selected(configs, layers);

        assert_eq!(profiles.load_selected(), Some((*configs, *layers)));
    }

    #[test]
    fn calibration_accessor_returns_exactly_what_the_matrix_was_built_with() {
        let keymap = Keymap::flat([Keycode::A]);
        let matrix = Matrix::<1, 2, 1>::new([flat_lut()], [normal_cfg()], keymap);
        assert_eq!(matrix.calibration()[0].samples(), flat_lut().samples());
        assert_eq!(matrix.calibration()[0].distances(), flat_lut().distances());
    }

    #[test]
    fn apply_calibration_changes_which_raw_sample_actuates_a_key_through_the_real_lut() {
        // Proves calibration flows through the real `KeyLut`/`Matrix`
        // path, not a shadow calculation: the same raw sample (2500)
        // must press under a curve where 2500 maps to a high travel
        // distance, and must NOT press under a different, equally
        // valid curve where 2500 maps to a low travel distance --
        // the only thing that changed is `apply_calibration`.
        let keymap = Keymap::flat([Keycode::A]);
        let mut matrix = Matrix::<1, 3, 1>::new(
            [KeyLut::new([0, 2000, 4000], [0, 2000, 4000]).unwrap()],
            [normal_cfg()],
            keymap,
        );
        // Under the identity-like curve, raw 2500 -> distance ~2500,
        // which is >= normal_cfg's actuation_point (2000): pressed.
        assert!(matrix.step(&[2500]).is_pressed(Keycode::A));
        // Release before re-pressing under a different curve, so the
        // next edge is a fresh press decision, not a held-state carry-over.
        matrix.step(&[0]);

        // A curve stretched so raw 2500 only maps to distance ~1187
        // (well below the 2000 actuation point): must not press.
        matrix.apply_calibration([KeyLut::new([0, 2000, 10000], [0, 1000, 4000]).unwrap()]);
        assert!(!matrix.step(&[2500]).is_pressed(Keycode::A), "the new curve must change the actuation outcome");

        // The same new curve pushed deep enough (raw 9000 -> distance
        // ~3625) must press -- confirming the curve is genuinely live,
        // not just suppressing presses outright.
        assert!(matrix.step(&[9000]).is_pressed(Keycode::A));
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
        assert_eq!(report, NkroKeyboardReport::EMPTY);

        let report = matrix.step(&[2500, 0]);
        assert!(report.is_pressed(Keycode::A));
        assert!(!report.is_pressed(Keycode::B));

        let report = matrix.step(&[2500, 2500]);
        assert!(report.is_pressed(Keycode::A));
        assert!(report.is_pressed(Keycode::B));

        let report = matrix.step(&[1000, 2500]);
        assert!(!report.is_pressed(Keycode::A));
        assert!(report.is_pressed(Keycode::B));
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
        assert!(report.is_pressed(Keycode::A));
        assert!(!report.is_pressed(Keycode::B));

        // Hold key 0 (activates layer 1) while key 1 is still held: now B.
        let report = matrix.step(&[2500, 2500]);
        assert!(report.is_pressed(Keycode::B));
        assert!(!report.is_pressed(Keycode::A));

        // Release key 0: layer 1 deactivates, key 1 (still held) goes
        // back to reporting A.
        let report = matrix.step(&[1000, 2500]);
        assert!(report.is_pressed(Keycode::A));
        assert!(!report.is_pressed(Keycode::B));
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
        assert!(report.is_pressed(Keycode::B));
        assert!(!report.is_pressed(Keycode::A));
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
        assert_eq!(report, NkroKeyboardReport::EMPTY);
    }

    #[test]
    fn step_and_submit_only_submits_frames_on_change() {
        use crate::hid::{frame_nkro_keyboard_report, FixedNkroSink};

        let keymap = Keymap::flat([Keycode::A]);
        let mut matrix = Matrix::<1, 2, 1>::new([flat_lut()], [normal_cfg()], keymap);
        let mut sink: FixedNkroSink<8> = FixedNkroSink::new();

        let (report0, submitted0) = matrix.step_and_submit(&[0], &mut sink);
        assert_eq!(report0, NkroKeyboardReport::EMPTY);
        assert!(!submitted0, "no change from the implicit initial EMPTY state -- no submission");
        assert!(sink.is_empty());

        let (report1, submitted1) = matrix.step_and_submit(&[2500], &mut sink);
        assert!(report1.is_pressed(Keycode::A));
        assert!(submitted1, "A actuating is a real change -- must submit");
        assert_eq!(sink.len(), 1);
        assert_eq!(sink.last().unwrap(), &frame_nkro_keyboard_report(&report1));

        // Holding at the same depth produces the same report tick after
        // tick; none of those repeats should generate a new submission.
        for _ in 0..5 {
            let (_, submitted) = matrix.step_and_submit(&[2500], &mut sink);
            assert!(!submitted, "unchanged report must not resubmit");
        }
        assert_eq!(sink.len(), 1, "still only the one submission from the actual edge");

        let (report2, submitted2) = matrix.step_and_submit(&[0], &mut sink);
        assert_eq!(report2, NkroKeyboardReport::EMPTY);
        assert!(submitted2, "release is a real change -- must submit");
        assert_eq!(sink.len(), 2);
        assert_eq!(sink.last().unwrap(), &frame_nkro_keyboard_report(&NkroKeyboardReport::EMPTY));
    }

    #[test]
    fn step_and_submit_all_wires_consumer_bindings_independently_of_keyboard_bindings() {
        use crate::consumer::{usage, ConsumerReport, FixedConsumerSink};
        use crate::hid::FixedNkroSink;

        // Key 0: a regular keyboard key (A). Key 1: a media key (volume
        // up). Pressing one must not perturb the other's report/sink.
        let keymap = Keymap::<2, 1>::new([[
            Binding::Key(Keycode::A),
            Binding::Consumer(usage::VOLUME_INCREMENT),
        ]]);
        let mut matrix =
            Matrix::<2, 2, 1>::new([flat_lut(), flat_lut()], [normal_cfg(), normal_cfg()], keymap);
        let mut kbd_sink: FixedNkroSink<8> = FixedNkroSink::new();
        let mut consumer_sink: FixedConsumerSink<8> = FixedConsumerSink::new();

        let outcome = matrix.step_and_submit_all(&[0, 0], &mut kbd_sink, &mut consumer_sink);
        assert_eq!(outcome.keyboard, NkroKeyboardReport::EMPTY);
        assert!(!outcome.keyboard_submitted);
        assert_eq!(outcome.consumer, ConsumerReport::EMPTY);
        assert!(!outcome.consumer_submitted);

        // Press only the media key: consumer report/sink changes, the
        // keyboard report/sink must not.
        let outcome = matrix.step_and_submit_all(&[0, 2500], &mut kbd_sink, &mut consumer_sink);
        assert_eq!(outcome.keyboard, NkroKeyboardReport::EMPTY);
        assert!(!outcome.keyboard_submitted, "media key must not emit a keyboard report");
        assert_eq!(
            outcome.consumer,
            ConsumerReport([usage::VOLUME_INCREMENT, 0, 0, 0, 0, 0])
        );
        assert!(outcome.consumer_submitted);
        assert_eq!(consumer_sink.len(), 1);
        assert_eq!(kbd_sink.len(), 0);

        // Also press the keyboard key: keyboard report/sink changes, the
        // (unchanged) consumer report must not resubmit.
        let outcome = matrix.step_and_submit_all(&[2500, 2500], &mut kbd_sink, &mut consumer_sink);
        assert!(outcome.keyboard.is_pressed(Keycode::A));
        assert!(outcome.keyboard_submitted);
        assert!(!outcome.consumer_submitted, "unchanged consumer report must not resubmit");
        assert_eq!(kbd_sink.len(), 1);
        assert_eq!(consumer_sink.len(), 1, "still just the one earlier consumer submission");

        // Release the media key only: consumer report goes back to EMPTY
        // and resubmits; keyboard key (still held) is unaffected.
        let outcome = matrix.step_and_submit_all(&[2500, 1000], &mut kbd_sink, &mut consumer_sink);
        assert!(outcome.keyboard.is_pressed(Keycode::A));
        assert!(!outcome.keyboard_submitted);
        assert_eq!(outcome.consumer, ConsumerReport::EMPTY);
        assert!(outcome.consumer_submitted);
        assert_eq!(consumer_sink.len(), 2);
        assert_eq!(consumer_sink.last().unwrap(), &ConsumerReport::EMPTY.frame());
    }

    #[test]
    fn resubmit_current_forces_a_frame_through_even_when_unchanged() {
        use crate::hid::{frame_nkro_keyboard_report, FixedNkroSink};
        use crate::consumer::FixedConsumerSink;

        let keymap = Keymap::flat([Keycode::A]);
        let mut matrix = Matrix::<1, 2, 1>::new([flat_lut()], [normal_cfg()], keymap);
        let mut kbd_sink: FixedNkroSink<4> = FixedNkroSink::new();
        let mut consumer_sink: FixedConsumerSink<4> = FixedConsumerSink::new();

        // Hold A: an ordinary submission happens once, on the edge.
        let (report, submitted) = matrix.step_and_submit(&[2500], &mut kbd_sink);
        assert!(submitted);
        assert_eq!(kbd_sink.len(), 1);

        // A second ordinary tick at the same depth produces no new
        // submission -- nothing changed.
        let (unchanged, submitted) = matrix.step_and_submit(&[2500], &mut kbd_sink);
        assert_eq!(unchanged, report);
        assert!(!submitted);
        assert_eq!(kbd_sink.len(), 1);

        // `resubmit_current` must push a frame through regardless --
        // simulating a reconnect where the host's own state was reset
        // even though nothing changed on the firmware side.
        let outcome = matrix.resubmit_current(&mut kbd_sink, &mut consumer_sink);
        assert_eq!(outcome.keyboard, report);
        assert!(outcome.keyboard_submitted, "must submit even though unchanged");
        assert_eq!(kbd_sink.len(), 2);
        assert_eq!(kbd_sink.last().unwrap(), &frame_nkro_keyboard_report(&report));
        // Consumer side: still EMPTY, but the forced resubmission must
        // still go through (an idle media-report channel also needs
        // resync, not just a held key).
        assert!(outcome.consumer_submitted);
        assert_eq!(consumer_sink.len(), 1);
    }

    #[test]
    fn many_simultaneous_keys_beyond_a_6_slot_array_all_report_at_once() {
        // Proves the migration actually gained true NKRO behavior, not
        // just a type rename: 7 simultaneous non-modifier keys -- more
        // than a 6-key boot array could ever represent -- must all read
        // back pressed from a single Matrix tick.
        let keys = [
            Keycode::A,
            Keycode::B,
            Keycode::C,
            Keycode::D,
            Keycode::E,
            Keycode::F,
            Keycode::G,
        ];
        let keymap = Keymap::flat(keys);
        let mut matrix = Matrix::<7, 2, 1>::new(
            core::array::from_fn(|_| flat_lut()),
            core::array::from_fn(|_| normal_cfg()),
            keymap,
        );
        let report = matrix.step(&[2500; 7]);
        for code in keys {
            assert!(report.is_pressed(code), "{code:?} must be pressed");
        }
    }

    #[test]
    fn diagnostics_variant_matches_the_ordinary_step_and_submit_all_outcome() {
        // Cross-check regression: the diagnostic sibling must never
        // drift from the real `step_and_submit_all`/`advance` path it
        // duplicates. Runs the identical sample sequence through two
        // independently constructed, identically configured matrices
        // and asserts every `StepOutcome` matches exactly, tick for
        // tick.
        use crate::consumer::{usage, FixedConsumerSink};
        use crate::hid::FixedNkroSink;

        let keymap = || {
            Keymap::<2, 1>::new([[Binding::Key(Keycode::A), Binding::Consumer(usage::VOLUME_INCREMENT)]])
        };
        let mut plain = Matrix::<2, 2, 1>::new([flat_lut(), flat_lut()], [normal_cfg(), normal_cfg()], keymap());
        let mut diag = Matrix::<2, 2, 1>::new([flat_lut(), flat_lut()], [normal_cfg(), normal_cfg()], keymap());

        let mut plain_kbd: FixedNkroSink<8> = FixedNkroSink::new();
        let mut plain_cons: FixedConsumerSink<8> = FixedConsumerSink::new();
        let mut diag_kbd: FixedNkroSink<8> = FixedNkroSink::new();
        let mut diag_cons: FixedConsumerSink<8> = FixedConsumerSink::new();

        let sequence: [[u16; 2]; 5] = [[0, 0], [2500, 0], [2500, 2500], [2500, 1000], [0, 0]];
        for samples in sequence {
            let plain_outcome = plain.step_and_submit_all(&samples, &mut plain_kbd, &mut plain_cons);
            let (diagnostics, diag_outcome) =
                diag.step_and_submit_all_with_diagnostics(&samples, &mut diag_kbd, &mut diag_cons);
            assert_eq!(diag_outcome, plain_outcome, "diagnostics variant must reproduce the same StepOutcome");

            // Every diagnostic field must match what the plain path's
            // own internals would say, cross-checked independently
            // rather than just trusting the struct literal above.
            for (i, d) in diagnostics.iter().enumerate() {
                assert_eq!(d.raw_sample, samples[i]);
                assert_eq!(d.distance, flat_lut().distance_for_sample(samples[i]));
                assert_eq!(d.pressed, plain.states[i].is_pressed());
                assert!(!d.rapid_trigger, "normal_cfg has rapid_trigger disabled");
            }
        }
        assert_eq!(plain_kbd.len(), diag_kbd.len());
        assert_eq!(plain_cons.len(), diag_cons.len());
    }

    #[test]
    fn diagnostics_confirm_rapid_trigger_releases_on_reversal_not_a_fixed_threshold() {
        // Proves the diagnostic surface genuinely reflects the core's
        // already-implemented rapid-trigger reversal logic
        // (`actuation.rs`), not a re-derivation of it: a rapid-trigger
        // key must report `Released` on a reversal that never drops
        // anywhere near its (unused in RT mode) release point, while
        // an otherwise-identical normal-mode key subjected to the same
        // sample trace must not release at all yet.
        use crate::hid::NullNkroSink;
        use crate::consumer::NullConsumerSink;

        let rt_cfg = ActuationConfig {
            actuation_point: 500,
            release_point: 0,
            rapid_trigger: true,
            rt_sensitivity: 300,
        };
        // A normal-mode key with the *same* actuation point as the RT
        // key, so both press on the same tick below, but a release
        // point (400) nowhere near the 1199 reversal sample -- this
        // isolates "RT releases early via reversal" from "a lower
        // release point would have released anyway."
        let normal_with_low_actuation = ActuationConfig {
            actuation_point: 500,
            release_point: 400,
            rapid_trigger: false,
            rt_sensitivity: 0,
        };
        let keymap = Keymap::<2, 1>::new([[Binding::Key(Keycode::A), Binding::Key(Keycode::B)]]);
        let mut matrix = Matrix::<2, 2, 1>::new(
            [flat_lut(), flat_lut()],
            [rt_cfg, normal_with_low_actuation],
            keymap,
        );
        let mut kbd = NullNkroSink;
        let mut cons = NullConsumerSink;

        // Establish a released baseline, then press past the RT floor.
        let (_, _) = matrix.step_and_submit_all_with_diagnostics(&[0, 0], &mut kbd, &mut cons);
        let (d, _) = matrix.step_and_submit_all_with_diagnostics(&[1000, 1000], &mut kbd, &mut cons);
        assert_eq!(d[0].event, Some(KeyEvent::Pressed));
        assert_eq!(d[1].event, Some(KeyEvent::Pressed));

        // Push deeper to set a new local max for both, then reverse by
        // less than the RT sensitivity but nowhere near either key's
        // actual release point -- the RT key must release; the
        // normal-mode key (comparing against a fixed release point)
        // must not.
        let (_, _) = matrix.step_and_submit_all_with_diagnostics(&[1500, 1500], &mut kbd, &mut cons);
        let (d, _) = matrix.step_and_submit_all_with_diagnostics(&[1199, 1199], &mut kbd, &mut cons);
        assert_eq!(d[0].event, Some(KeyEvent::Released), "rapid-trigger key must release on reversal alone");
        assert!(!d[0].pressed);
        assert!(d[0].rapid_trigger);
        assert_eq!(d[1].event, None, "normal-mode key must not release until its fixed release point");
        assert!(d[1].pressed);
        assert!(!d[1].rapid_trigger);
    }
}
