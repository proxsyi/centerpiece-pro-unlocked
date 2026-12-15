//! Integrates [`crate::usb_control::ControlEndpoint`] (the
//! board-independent EP0 enumeration/control state machine) with
//! [`crate::pipeline::Matrix`] (the scan-to-report pipeline) into one
//! deterministic device model.
//!
//! The one piece of real, non-trivial transport policy this module
//! adds -- not present in either piece alone, and not duplicate toy
//! logic of what `pipeline.rs`/`usb_control.rs` already do -- is:
//!
//! 1. **HID reports only ever reach a sink while the device is
//!    [`DeviceState::Configured`]**. A real USB host does not expect
//!    (and a real HID interface should not send) interrupt-IN
//!    transfers before the control transfer sequence finishes. While
//!    *not* configured, [`Device::scan_tick`] still advances
//!    calibration/actuation/layer state every tick (exactly like real
//!    hardware keeps scanning regardless of USB enumeration state) --
//!    it just withholds transport delivery.
//! 2. **A reconnect forces one resynchronization report**, bypassing
//!    the ordinary change-detection in [`crate::pipeline::Matrix::
//!    step_and_submit_all`]. If a key was already held before a
//!    [`ControlEndpoint`] transitions into `Configured` (first
//!    enumeration, or re-enumeration after [`Device::reset`]), the
//!    *host's* view of the keyboard was just reset even though this
//!    firmware's own key state was not -- so the unchanged held-key
//!    report must still be sent once, not silently withheld because
//!    nothing "changed" from this firmware's perspective. See
//!    [`Device::resync`] and [`crate::pipeline::Matrix::
//!    resubmit_current`].
//!
//! Holds no register access and performs no I/O of its own -- every
//! actual transfer still goes through the caller-supplied
//! [`crate::hid::NkroSink`]/[`crate::consumer::ConsumerSink`], exactly
//! like `pipeline::Matrix` already requires.

use crate::consumer::ConsumerSink;
use crate::hid::NkroSink;
use crate::pipeline::{Matrix, StepOutcome};
use crate::scan::ScanSource;
use crate::usb_control::{standard_request, ControlEndpoint, ControlResult, DeviceState, SetupPacket};

/// Ties one [`ControlEndpoint`] to one [`Matrix`] under the transport
/// policy this module's doc comment describes.
pub struct Device<'a, const N: usize, const C: usize, const L: usize> {
    control: ControlEndpoint<'a>,
    matrix: Matrix<N, C, L>,
    /// Set the instant `control` transitions into `Configured` from
    /// anything else; cleared once [`Device::resync`] successfully
    /// delivers the keyboard half of a forced resubmission. See
    /// [`Device::resync`]'s doc comment for why only the keyboard
    /// half gates this.
    needs_resync: bool,
}

impl<'a, const N: usize, const C: usize, const L: usize> Device<'a, N, C, L> {
    pub const fn new(control: ControlEndpoint<'a>, matrix: Matrix<N, C, L>) -> Self {
        Self {
            control,
            matrix,
            needs_resync: false,
        }
    }

    pub const fn control_state(&self) -> DeviceState {
        self.control.state()
    }

    pub const fn is_configured(&self) -> bool {
        matches!(self.control.state(), DeviceState::Configured(_))
    }

    pub const fn needs_resync(&self) -> bool {
        self.needs_resync
    }

    /// Borrow the matrix for remapping/profile APIs that have nothing
    /// to do with the USB transport (`set_binding`,
    /// `persistent_settings`, ...) -- `Device` does not duplicate
    /// those; it only adds transport policy around scanning/
    /// submission.
    pub fn matrix(&mut self) -> &mut Matrix<N, C, L> {
        &mut self.matrix
    }

    /// Processes one SETUP packet via the wrapped [`ControlEndpoint`],
    /// and arms [`Device::needs_resync`] if this request is the one
    /// that completes enumeration (a `SET_CONFIGURATION` to a nonzero
    /// value that succeeds while not already configured). Determined
    /// from `setup`/`result`/the prior state alone, never by
    /// re-querying `self.control` after the call -- `result` already
    /// holds an exclusive borrow of it for this call's lifetime.
    pub fn handle_setup(&mut self, setup: SetupPacket) -> ControlResult<'_> {
        let was_configured = self.is_configured();
        let result = self.control.handle_setup(setup);
        if !was_configured
            && setup.b_request == standard_request::SET_CONFIGURATION
            && setup.w_value != 0
            && result == ControlResult::StatusOnly
        {
            self.needs_resync = true;
        }
        result
    }

    /// Models a USB bus reset: delegates to [`ControlEndpoint::
    /// reset`] (so the device must fully re-enumerate) and drops any
    /// pending resync -- a disconnected device has no host to
    /// resync with. Key/layer/calibration state in the wrapped
    /// [`Matrix`] is deliberately left untouched: a bus reset is a
    /// transport-level event, not a power-on reset of the keyboard's
    /// own settings.
    pub fn reset(&mut self) {
        self.control.reset();
        self.needs_resync = false;
    }

    /// If a resync is pending and the device is currently configured,
    /// forces one unconditional resubmission of the current keyboard
    /// and consumer reports (see [`crate::pipeline::Matrix::
    /// resubmit_current`]) and returns its outcome. Otherwise returns
    /// `None` without touching either sink.
    ///
    /// Clears [`Device::needs_resync`] only once the *keyboard* report
    /// is actually accepted -- a busy keyboard sink must cause this to
    /// be retried on a later call, exactly like `Matrix`'s own
    /// ordinary busy-sink retry contract (`pipeline.rs`'s module doc).
    /// The consumer report is still attempted every call regardless
    /// (its own acceptance is visible in the returned
    /// [`StepOutcome::consumer_submitted`]); gating the pending flag
    /// on the keyboard half alone is a deliberate simplification, not
    /// an oversight -- a device with only a media key held and an
    /// otherwise-busy consumer sink is not covered by this flag and
    /// will not be force-retried purely on that account. This is a
    /// tested, disclosed limitation of this harness, not a hardware
    /// fact in question.
    pub fn resync(
        &mut self,
        keyboard_sink: &mut impl NkroSink,
        consumer_sink: &mut impl ConsumerSink,
    ) -> Option<StepOutcome> {
        if !self.needs_resync || !self.is_configured() {
            return None;
        }
        let outcome = self.matrix.resubmit_current(keyboard_sink, consumer_sink);
        if outcome.keyboard_submitted {
            self.needs_resync = false;
        }
        Some(outcome)
    }

    /// Acquires one frame from `source` and advances calibration/
    /// actuation/layer state exactly once, regardless of USB
    /// enumeration state. Delivery to `keyboard_sink`/`consumer_sink`
    /// only happens while [`Device::is_configured`]:
    ///
    /// - Not configured: advances, returns `Ok(None)`. Neither sink is
    ///   touched.
    /// - Configured, with a resync pending: advances, then forces one
    ///   resync submission via [`Device::resync`] instead of ordinary
    ///   change-detected submission for this tick (so a reconnect
    ///   never racily double-submits the same edge).
    /// - Configured, no resync pending: ordinary
    ///   [`crate::pipeline::Matrix::step_and_submit_all`] behavior.
    ///
    /// A failed acquisition (`source.read_frame()` returns `Err`)
    /// leaves everything untouched and propagates the error, exactly
    /// like every `Matrix::scan*` method already guarantees.
    pub fn scan_tick<S: ScanSource<N>>(
        &mut self,
        source: &mut S,
        keyboard_sink: &mut impl NkroSink,
        consumer_sink: &mut impl ConsumerSink,
    ) -> Result<Option<StepOutcome>, S::Error> {
        let samples = source.read_frame()?;

        if !self.is_configured() {
            self.matrix.step(&samples);
            return Ok(None);
        }

        if self.needs_resync {
            self.matrix.step(&samples);
            return Ok(self.resync(keyboard_sink, consumer_sink));
        }

        Ok(Some(
            self.matrix
                .step_and_submit_all(&samples, keyboard_sink, consumer_sink),
        ))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::actuation::ActuationConfig;
    use crate::consumer::FixedConsumerSink;
    use crate::hid::FixedNkroSink;
    use crate::keycode::Keycode;
    use crate::keymap::{Binding, Keymap};
    use crate::lut::KeyLut;

    const DEVICE_DESCRIPTOR: [u8; 18] = [
        0x12, 0x01, 0x00, 0x02, 0xEF, 0x02, 0x01, 0x40, 0x1D, 0x36, 0x00, 0x02, 0x05, 0x03, 0x01,
        0x02, 0x03, 0x01,
    ];
    const CONFIGURATION_DESCRIPTOR: [u8; 9] = [9, 0x02, 9, 0, 1, 1, 0, 0x80, 50];
    const HID_REPORT_DESCRIPTOR: [u8; 4] = [0x05, 0x01, 0x09, 0x06];

    fn setup(bm: u8, req: u8, value: u16, index: u16, len: u16) -> SetupPacket {
        SetupPacket {
            bm_request_type: bm,
            b_request: req,
            w_value: value,
            w_index: index,
            w_length: len,
        }
    }

    /// A trivial [`ScanSource`] that always returns the same fixed
    /// sample array -- enough to drive a steady-state "key held at
    /// depth X" fixture without needing a scripted sequence.
    #[derive(Clone, Copy)]
    struct FixedSamples<const N: usize>([u16; N]);

    #[derive(Debug, Clone, Copy, PartialEq, Eq)]
    struct Never;

    impl<const N: usize> ScanSource<N> for FixedSamples<N> {
        type Error = Never;

        fn read_frame(&mut self) -> Result<[u16; N], Self::Error> {
            Ok(self.0)
        }
    }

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

    fn one_key_device() -> Device<'static, 1, 2, 1> {
        let control = ControlEndpoint::new(
            &DEVICE_DESCRIPTOR,
            &CONFIGURATION_DESCRIPTOR,
            &HID_REPORT_DESCRIPTOR,
        );
        let matrix = Matrix::<1, 2, 1>::new([flat_lut()], [normal_cfg()], Keymap::flat([Keycode::A]));
        Device::new(control, matrix)
    }

    fn enumerate(device: &mut Device<'static, 1, 2, 1>, address: u16) {
        assert_eq!(
            device.handle_setup(setup(0x00, 0x05, address, 0, 0)),
            ControlResult::StatusOnly
        );
        assert_eq!(
            device.handle_setup(setup(0x00, 0x09, 1, 0, 0)),
            ControlResult::StatusOnly
        );
        assert!(device.is_configured());
    }

    #[test]
    fn starts_unconfigured_and_withholds_delivery_even_as_keys_advance() {
        let mut device = one_key_device();
        let mut kbd: FixedNkroSink<4> = FixedNkroSink::new();
        let mut consumer: FixedConsumerSink<4> = FixedConsumerSink::new();

        assert!(!device.is_configured());
        let mut source = FixedSamples([2500]);
        let outcome = device.scan_tick(&mut source, &mut kbd, &mut consumer).unwrap();
        assert!(outcome.is_none(), "unconfigured ticks must not report a transport outcome");
        assert!(kbd.is_empty());
        assert!(consumer.is_empty());
    }

    #[test]
    fn enumeration_then_first_tick_forces_a_resync_of_the_already_held_key() {
        let mut device = one_key_device();
        let mut kbd: FixedNkroSink<4> = FixedNkroSink::new();
        let mut consumer: FixedConsumerSink<4> = FixedConsumerSink::new();
        let mut source = FixedSamples([2500]);

        // Key A is already held while the device is still unconfigured.
        device.scan_tick(&mut source, &mut kbd, &mut consumer).unwrap();
        assert!(kbd.is_empty());

        enumerate(&mut device, 9);
        assert!(device.needs_resync());

        // Same held depth as before -- an ordinary change-detected
        // submission would see nothing new. The resync must still
        // force exactly one frame through.
        let outcome = device
            .scan_tick(&mut source, &mut kbd, &mut consumer)
            .unwrap()
            .expect("configured tick must produce an outcome");
        assert!(outcome.keyboard.is_pressed(Keycode::A));
        assert!(outcome.keyboard_submitted, "resync must force delivery of the held key");
        assert_eq!(kbd.len(), 1);
        assert!(!device.needs_resync(), "resync is consumed once delivered");

        // A further tick at the same depth: ordinary change detection
        // now applies again, correctly sending nothing new.
        let outcome = device
            .scan_tick(&mut source, &mut kbd, &mut consumer)
            .unwrap()
            .unwrap();
        assert!(!outcome.keyboard_submitted);
        assert_eq!(kbd.len(), 1);
    }

    #[test]
    fn a_busy_sink_at_the_resync_moment_keeps_resync_pending_for_the_next_tick() {
        struct Toggle {
            busy: bool,
            accepted: std::vec::Vec<[u8; crate::hid::NKRO_FRAME_LEN]>,
        }
        impl NkroSink for Toggle {
            fn submit(&mut self, frame: &[u8; crate::hid::NKRO_FRAME_LEN]) -> bool {
                if self.busy {
                    return false;
                }
                self.accepted.push(*frame);
                true
            }
        }

        let mut device = one_key_device();
        let mut kbd = Toggle { busy: true, accepted: std::vec::Vec::new() };
        let mut consumer: FixedConsumerSink<4> = FixedConsumerSink::new();
        let mut source = FixedSamples([2500]);

        device.scan_tick(&mut source, &mut kbd, &mut consumer).unwrap();
        enumerate(&mut device, 5);

        let outcome = device
            .scan_tick(&mut source, &mut kbd, &mut consumer)
            .unwrap()
            .unwrap();
        assert!(!outcome.keyboard_submitted, "busy sink must reject the resync attempt");
        assert!(device.needs_resync(), "a rejected resync must stay pending");
        assert!(kbd.accepted.is_empty());

        kbd.busy = false;
        let outcome = device
            .scan_tick(&mut source, &mut kbd, &mut consumer)
            .unwrap()
            .unwrap();
        assert!(outcome.keyboard_submitted, "the retried resync must now succeed");
        assert!(!device.needs_resync());
        assert_eq!(kbd.accepted.len(), 1);
    }

    #[test]
    fn bus_reset_drops_configuration_and_requires_full_re_enumeration() {
        let mut device = one_key_device();
        let mut kbd: FixedNkroSink<4> = FixedNkroSink::new();
        let mut consumer: FixedConsumerSink<4> = FixedConsumerSink::new();
        let mut source = FixedSamples([0]);

        enumerate(&mut device, 7);
        // Consume the initial resync so the state is "settled".
        device.scan_tick(&mut source, &mut kbd, &mut consumer).unwrap();
        assert!(!device.needs_resync());

        device.reset();
        assert!(!device.is_configured());
        assert!(!device.needs_resync(), "a disconnected device has no pending resync");

        let outcome = device.scan_tick(&mut source, &mut kbd, &mut consumer).unwrap();
        assert!(outcome.is_none(), "no transport delivery until re-enumerated");

        enumerate(&mut device, 11);
        assert!(device.needs_resync(), "re-enumeration after a reset arms a fresh resync");
    }

    #[test]
    fn layer_hold_and_media_keys_deliver_correctly_once_configured() {
        // Layer 0 (base): key 0 is a layer-hold action, key 1 is the
        // keyboard key B. Layer 1 (while key 0 is held): key 0 stays
        // Transparent (a layer-action key never itself appears in a
        // report), key 1 is shadowed to a media (Consumer) binding
        // instead of B -- exercising a layer-hold key, a keyboard
        // key, and a Consumer key together in one harness tick.
        let keymap = Keymap::<2, 2>::new([
            [Binding::LayerHold(1), Binding::Key(Keycode::B)],
            [
                Binding::Transparent,
                Binding::Consumer(crate::consumer::usage::VOLUME_INCREMENT),
            ],
        ]);
        let control = ControlEndpoint::new(
            &DEVICE_DESCRIPTOR,
            &CONFIGURATION_DESCRIPTOR,
            &HID_REPORT_DESCRIPTOR,
        );
        let matrix = Matrix::<2, 2, 2>::new([flat_lut(), flat_lut()], [normal_cfg(), normal_cfg()], keymap);
        let mut device = Device::new(control, matrix);
        let mut kbd: FixedNkroSink<8> = FixedNkroSink::new();
        let mut consumer: FixedConsumerSink<8> = FixedConsumerSink::new();

        assert_eq!(
            device.handle_setup(setup(0x00, 0x05, 3, 0, 0)),
            ControlResult::StatusOnly
        );
        assert_eq!(
            device.handle_setup(setup(0x00, 0x09, 1, 0, 0)),
            ControlResult::StatusOnly
        );
        assert!(device.is_configured());

        let mut source = FixedSamples([0, 0]);
        device.scan_tick(&mut source, &mut kbd, &mut consumer).unwrap(); // consume initial resync (both empty)
        assert_eq!(kbd.len(), 1);
        assert_eq!(consumer.len(), 1);

        // Press only key 1 (base layer, layer 1 inactive): reports B.
        let mut source = FixedSamples([0, 2500]);
        let outcome = device.scan_tick(&mut source, &mut kbd, &mut consumer).unwrap().unwrap();
        assert!(outcome.keyboard.is_pressed(Keycode::B));
        assert!(outcome.keyboard_submitted);
        assert_eq!(outcome.consumer, crate::consumer::ConsumerReport::EMPTY);
        assert!(!outcome.consumer_submitted);

        // Hold key 0 too (LayerHold(1)): layer 1 activates, shadowing
        // key 1's binding from B to the media usage -- the keyboard
        // report must drop back to EMPTY (B is no longer resolved)
        // while the consumer report picks up the media usage, in the
        // same tick.
        let mut source = FixedSamples([2500, 2500]);
        let outcome = device.scan_tick(&mut source, &mut kbd, &mut consumer).unwrap().unwrap();
        assert_eq!(outcome.keyboard, crate::NkroKeyboardReport::EMPTY);
        assert!(outcome.keyboard_submitted, "B dropping out of the report is itself a change");
        assert_eq!(
            outcome.consumer,
            crate::consumer::ConsumerReport([crate::consumer::usage::VOLUME_INCREMENT, 0, 0, 0, 0, 0])
        );
        assert!(outcome.consumer_submitted);

        // Release key 0: layer 1 deactivates, key 1 (still held)
        // reports B again.
        let mut source = FixedSamples([1000, 2500]);
        let outcome = device.scan_tick(&mut source, &mut kbd, &mut consumer).unwrap().unwrap();
        assert!(outcome.keyboard.is_pressed(Keycode::B));
        assert!(outcome.keyboard_submitted);
        assert_eq!(outcome.consumer, crate::consumer::ConsumerReport::EMPTY);
        assert!(outcome.consumer_submitted);
    }
}
