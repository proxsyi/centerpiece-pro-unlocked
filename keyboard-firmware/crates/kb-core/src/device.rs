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
//! 2. **A reconnect forces one resynchronization report per HID
//!    report type**, bypassing the ordinary change-detection in
//!    [`crate::pipeline::Matrix::step_and_submit_all`]. If a key was
//!    already held before a [`ControlEndpoint`] transitions into
//!    `Configured` (first enumeration, or re-enumeration after
//!    [`Device::reset`]), the *host's* view of the keyboard was just
//!    reset even though this firmware's own key state was not -- so
//!    the unchanged held-key report must still be sent once, not
//!    silently withheld because nothing "changed" from this
//!    firmware's perspective. See [`Device::resync`] and
//!    [`crate::pipeline::Matrix::resubmit_current`].
//!
//!    The keyboard and consumer (media-key) halves of this forced
//!    resubmission are tracked and retried **independently**
//!    ([`Device::needs_resync_keyboard`]/
//!    [`Device::needs_resync_consumer`]): a reconnect where the
//!    keyboard endpoint happens to accept the forced resend on the
//!    very first attempt while the consumer endpoint is busy at that
//!    exact instant must not drop the pending consumer resync just
//!    because the keyboard half succeeded. Before this, a single
//!    combined flag was cleared the moment the keyboard half alone
//!    got through, which could permanently strand an already-held
//!    media key's report if its one resync attempt landed on a busy
//!    consumer endpoint *and* that media key's value happened to
//!    already equal `last_accepted_consumer` from before the
//!    disconnect -- in that exact case ordinary change-detected
//!    retry (which only re-attempts a value that looks *different*
//!    from what was last accepted) would never fire again either,
//!    since nothing ever looked "changed". Splitting the flag closes
//!    that gap: each report type keeps retrying on every subsequent
//!    configured tick until its own forced resend is actually
//!    accepted, independent of the other's outcome.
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
    /// anything else; cleared independently of
    /// [`Device::needs_resync_consumer`] once a forced resubmission
    /// of the *keyboard* report is actually accepted by the keyboard
    /// sink. See the module doc comment for why these two flags are
    /// tracked separately rather than as one combined flag.
    needs_resync_keyboard: bool,
    /// Same idea as `needs_resync_keyboard`, for the consumer
    /// (media-key) report -- cleared independently once a forced
    /// resubmission of the consumer report is accepted by the
    /// consumer sink.
    needs_resync_consumer: bool,
}

impl<'a, const N: usize, const C: usize, const L: usize> Device<'a, N, C, L> {
    pub const fn new(control: ControlEndpoint<'a>, matrix: Matrix<N, C, L>) -> Self {
        Self {
            control,
            matrix,
            needs_resync_keyboard: false,
            needs_resync_consumer: false,
        }
    }

    pub const fn control_state(&self) -> DeviceState {
        self.control.state()
    }

    pub const fn is_configured(&self) -> bool {
        matches!(self.control.state(), DeviceState::Configured(_))
    }

    /// True if *either* the keyboard or the consumer half of a forced
    /// reconnect resubmission is still pending. Scan-tick dispatch
    /// uses this alone to decide whether to force a resync attempt
    /// this tick rather than ordinary change-detected submission;
    /// [`Device::resync`] independently resolves each half.
    pub const fn needs_resync(&self) -> bool {
        self.needs_resync_keyboard || self.needs_resync_consumer
    }

    /// Whether the keyboard half of a forced reconnect resubmission
    /// is still pending (not yet accepted by the keyboard sink since
    /// the most recent reconnect).
    pub const fn needs_resync_keyboard(&self) -> bool {
        self.needs_resync_keyboard
    }

    /// Whether the consumer (media-key) half of a forced reconnect
    /// resubmission is still pending (not yet accepted by the
    /// consumer sink since the most recent reconnect).
    pub const fn needs_resync_consumer(&self) -> bool {
        self.needs_resync_consumer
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
    /// and arms both [`Device::needs_resync_keyboard`] and
    /// [`Device::needs_resync_consumer`] if this request is the one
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
            self.needs_resync_keyboard = true;
            self.needs_resync_consumer = true;
        }
        result
    }

    /// Models a USB bus reset: delegates to [`ControlEndpoint::
    /// reset`] (so the device must fully re-enumerate) and drops any
    /// pending resync (both halves) -- a disconnected device has no
    /// host to resync with. Key/layer/calibration state in the
    /// wrapped [`Matrix`] is deliberately left untouched: a bus
    /// reset is a transport-level event, not a power-on reset of the
    /// keyboard's own settings.
    pub fn reset(&mut self) {
        self.control.reset();
        self.needs_resync_keyboard = false;
        self.needs_resync_consumer = false;
    }

    /// If either resync half is pending and the device is currently
    /// configured, forces one unconditional resubmission attempt of
    /// both the current keyboard and consumer reports (see
    /// [`crate::pipeline::Matrix::resubmit_current`]) and returns its
    /// outcome. Otherwise returns `None` without touching either
    /// sink.
    ///
    /// Clears [`Device::needs_resync_keyboard`]/
    /// [`Device::needs_resync_consumer`] **independently**, each only
    /// once its own report is actually accepted by its own sink --
    /// a busy keyboard sink must leave the keyboard half pending for
    /// a later retry without affecting the consumer half's outcome,
    /// and symmetrically for a busy consumer sink, exactly like
    /// `Matrix`'s own ordinary busy-sink retry contract
    /// (`pipeline.rs`'s module doc) but applied to each report type
    /// on its own. Both halves are still attempted every call
    /// regardless of which (if either) is actually still pending --
    /// see the module doc comment for why this is the deliberate,
    /// disclosed trade-off (a harmless repeated resend of an
    /// already-delivered report while the other half keeps retrying)
    /// in exchange for not needing a finer-grained, report-type-
    /// selective resubmission API on `Matrix`.
    pub fn resync(
        &mut self,
        keyboard_sink: &mut impl NkroSink,
        consumer_sink: &mut impl ConsumerSink,
    ) -> Option<StepOutcome> {
        if !self.needs_resync() || !self.is_configured() {
            return None;
        }
        let outcome = self.matrix.resubmit_current(keyboard_sink, consumer_sink);
        if outcome.keyboard_submitted {
            self.needs_resync_keyboard = false;
        }
        if outcome.consumer_submitted {
            self.needs_resync_consumer = false;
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
    /// - Configured, with a resync pending (either half): advances,
    ///   then forces one resync submission attempt via
    ///   [`Device::resync`] instead of ordinary change-detected
    ///   submission for this tick (so a reconnect never racily
    ///   double-submits the same edge).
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

        if self.needs_resync() {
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

    /// A toggleable consumer sink, mirroring the keyboard-side
    /// `Toggle` in
    /// `a_busy_sink_at_the_resync_moment_keeps_resync_pending_for_the_next_tick`
    /// above -- simulates endpoint backpressure on the media-key
    /// (consumer-control) endpoint specifically.
    struct ToggleConsumer {
        busy: bool,
        accepted: std::vec::Vec<[u8; crate::consumer::CONSUMER_FRAME_LEN]>,
    }
    impl ConsumerSink for ToggleConsumer {
        fn submit(&mut self, frame: &[u8; crate::consumer::CONSUMER_FRAME_LEN]) -> bool {
            if self.busy {
                return false;
            }
            self.accepted.push(*frame);
            true
        }
    }

    /// The regression this module's per-report-type resync flags exist
    /// to close: a media key is held across a bus reset + reconnect,
    /// and the consumer endpoint happens to be busy at the exact
    /// instant of the forced resync while the keyboard endpoint
    /// (nothing held there -- the keyboard report is EMPTY) accepts
    /// its attempt. The held media report's value now *equals* what
    /// the matrix last accepted before the disconnect, so ordinary
    /// change-detected submission will never re-attempt it -- only
    /// the pending consumer resync flag can. The keyboard half
    /// succeeding must not clear it (the old single-flag behavior
    /// did exactly that, stranding the report permanently).
    #[test]
    fn held_media_key_resync_survives_a_busy_consumer_endpoint_at_the_reconnect_moment() {
        let keymap = Keymap::<1, 1>::new([[
            Binding::Consumer(crate::consumer::usage::VOLUME_INCREMENT),
        ]]);
        let control = ControlEndpoint::new(
            &DEVICE_DESCRIPTOR,
            &CONFIGURATION_DESCRIPTOR,
            &HID_REPORT_DESCRIPTOR,
        );
        let matrix = Matrix::<1, 2, 1>::new([flat_lut()], [normal_cfg()], keymap);
        let mut device = Device::new(control, matrix);
        let mut kbd: FixedNkroSink<16> = FixedNkroSink::new();
        let mut consumer = ToggleConsumer { busy: false, accepted: std::vec::Vec::new() };

        let mut held = FixedSamples([2500]);
        let mut released = FixedSamples([0]);

        // Initial enumeration + consume the power-on resync (both
        // reports EMPTY at this point).
        enumerate(&mut device, 5);
        device.scan_tick(&mut released, &mut kbd, &mut consumer).unwrap();
        assert!(!device.needs_resync());
        assert!(consumer.accepted.len() == 1 && consumer.accepted[0] == crate::consumer::ConsumerReport::EMPTY.frame());
        let kbd_after_initial = kbd.len();

        // Press (hold) the media key and let it be delivered normally:
        // last_accepted_consumer is now VOLUME_INCREMENT.
        let outcome = device.scan_tick(&mut held, &mut kbd, &mut consumer).unwrap().unwrap();
        assert_eq!(
            outcome.consumer,
            crate::consumer::ConsumerReport([crate::consumer::usage::VOLUME_INCREMENT, 0, 0, 0, 0, 0])
        );
        assert!(outcome.consumer_submitted);
        let vol_frame = crate::consumer::ConsumerReport([crate::consumer::usage::VOLUME_INCREMENT, 0, 0, 0, 0, 0]).frame();
        assert_eq!(consumer.accepted.last().unwrap(), &vol_frame);

        // Bus reset while the media key is still held -- the host's
        // view is cleared, the firmware's last-accepted view is not.
        device.reset();
        assert!(!device.needs_resync_keyboard());
        assert!(!device.needs_resync_consumer());
        // Still held through the disconnect.
        device.scan_tick(&mut held, &mut kbd, &mut consumer).unwrap();

        // Reconnect. Both resync halves arm.
        enumerate(&mut device, 11);
        assert!(device.needs_resync_keyboard());
        assert!(device.needs_resync_consumer());
        assert!(device.needs_resync());

        // The consumer endpoint is busy at the resync moment; the
        // keyboard endpoint (EMPTY report) accepts.
        consumer.busy = true;
        let accepted_before = consumer.accepted.len();
        let outcome = device.scan_tick(&mut held, &mut kbd, &mut consumer).unwrap().unwrap();
        assert!(outcome.keyboard_submitted, "keyboard (EMPTY) resync attempt accepts");
        assert!(
            !outcome.consumer_submitted,
            "busy consumer endpoint must reject the forced resync attempt"
        );
        assert_eq!(consumer.accepted.len(), accepted_before, "nothing accepted while busy");
        // THE regression assertions: the keyboard half clearing must
        // NOT clear the consumer half.
        assert!(!device.needs_resync_keyboard(), "keyboard half resolved");
        assert!(
            device.needs_resync_consumer(),
            "consumer half must stay pending despite keyboard success"
        );
        assert!(device.needs_resync());

        // Further busy ticks keep the consumer half pending -- it
        // must not silently give up.
        let outcome = device.scan_tick(&mut held, &mut kbd, &mut consumer).unwrap().unwrap();
        assert!(!outcome.consumer_submitted);
        assert!(device.needs_resync_consumer());

        // Endpoint frees up: the held media report's current state
        // must be delivered now, even though its value is unchanged
        // from last_accepted_consumer (VOLUME_INCREMENT) -- proof is
        // the forced resync retry, not ordinary change detection.
        consumer.busy = false;
        let outcome = device.scan_tick(&mut held, &mut kbd, &mut consumer).unwrap().unwrap();
        assert!(outcome.consumer_submitted, "pending consumer resync must finally get through");
        assert_eq!(consumer.accepted.last().unwrap(), &vol_frame);
        assert!(!device.needs_resync_consumer());
        assert!(!device.needs_resync());

        // Once resolved, ordinary change detection resumes and an
        // unchanged tick sends nothing -- no permanent resync loop.
        let consumer_len = consumer.accepted.len();
        let kbd_len = kbd.len();
        let outcome = device.scan_tick(&mut held, &mut kbd, &mut consumer).unwrap().unwrap();
        assert!(!outcome.consumer_submitted && !outcome.keyboard_submitted);
        assert_eq!(consumer.accepted.len(), consumer_len);
        assert_eq!(kbd.len(), kbd_len);
        let _ = kbd_after_initial;
    }

    /// Symmetric coverage for the keyboard half through a full
    /// reset/reconnect cycle (not just first enumeration): a held
    /// keyboard key resync must stay pending across a busy keyboard
    /// endpoint at the reconnect moment, while the consumer half
    /// (EMPTY) resolves independently, and the still-held key must be
    /// re-delivered from live matrix state once the endpoint frees
    /// up -- even though its value already equals last-accepted.
    #[test]
    fn held_keyboard_key_resync_after_reconnect_keeps_pending_until_keyboard_endpoint_accepts() {
        struct ToggleKeyboard {
            busy: bool,
            accepted: std::vec::Vec<[u8; crate::hid::NKRO_FRAME_LEN]>,
        }
        impl NkroSink for ToggleKeyboard {
            fn submit(&mut self, frame: &[u8; crate::hid::NKRO_FRAME_LEN]) -> bool {
                if self.busy {
                    return false;
                }
                self.accepted.push(*frame);
                true
            }
        }

        let mut device = one_key_device();
        let mut kbd = ToggleKeyboard { busy: false, accepted: std::vec::Vec::new() };
        let mut consumer: FixedConsumerSink<16> = FixedConsumerSink::new();
        let mut held = FixedSamples([2500]);
        let mut released = FixedSamples([0]);

        enumerate(&mut device, 5);
        device.scan_tick(&mut released, &mut kbd, &mut consumer).unwrap(); // consume initial resync
        assert!(!device.needs_resync());

        // Hold key A normally; delivered once.
        let outcome = device.scan_tick(&mut held, &mut kbd, &mut consumer).unwrap().unwrap();
        assert!(outcome.keyboard.is_pressed(Keycode::A) && outcome.keyboard_submitted);
        assert_eq!(kbd.accepted.len(), 2); // initial EMPTY resync + A press

        // Disconnect + reconnect with A still held; keyboard endpoint
        // busy at the reconnect instant.
        device.reset();
        device.scan_tick(&mut held, &mut kbd, &mut consumer).unwrap();
        enumerate(&mut device, 9);
        assert!(device.needs_resync_keyboard() && device.needs_resync_consumer());

        kbd.busy = true;
        let outcome = device.scan_tick(&mut held, &mut kbd, &mut consumer).unwrap().unwrap();
        assert!(!outcome.keyboard_submitted, "busy keyboard endpoint rejects");
        assert!(outcome.consumer_submitted, "consumer (EMPTY) half resolves independently");
        assert!(!device.needs_resync_consumer());
        assert!(device.needs_resync_keyboard(), "keyboard half must stay pending");
        assert!(device.needs_resync());

        // Frees up: still-held A re-delivered from live matrix state,
        // unchanged value included.
        kbd.busy = false;
        let outcome = device.scan_tick(&mut held, &mut kbd, &mut consumer).unwrap().unwrap();
        assert!(outcome.keyboard.is_pressed(Keycode::A));
        assert!(outcome.keyboard_submitted, "forced resync retry must deliver the still-held key");
        assert!(!device.needs_resync());
        assert_eq!(kbd.accepted.len(), 3);

        // And normal change detection resumes afterwards.
        let outcome = device.scan_tick(&mut held, &mut kbd, &mut consumer).unwrap().unwrap();
        assert!(!outcome.keyboard_submitted);
    }
}
